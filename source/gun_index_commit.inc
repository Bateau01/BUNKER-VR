// SPDX-License-Identifier: GPL-3.0-or-later
// Gun-only index replacement. No engine reference survives this call.
bool nativeGunIndexPoseValidated(uint64_t ticket) {
    const unsigned side=bodyLeases.at(0)==ticket?0:1;
    const auto* lease=bodyLeases.find(ticket);
    return lease&&bodyLeases.at(side)==ticket&&lease->warmed&&successfulHandSteps[side]&&
        successfulHandSteps[side]==handPhysicsSteps[side]&&
        nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world));
}
static GunIndexCommit installHandArticulation(const HandBodyLease& lease,unsigned side,unsigned fit,
    const HandBodyState& before,const Matrix (&desired)[19],bool preservePress);
GunIndexCommit stageNativeGunIndex(uint64_t ticket,unsigned kind,bool pressed) {
    // R37 U3 row 8: production (1421: no dry fire articulated and the headset log could not
    // say why). Bounded: on a change of refusing line, at most 48 lines per session.
    auto invalid=[](unsigned line){static unsigned last=0,reports=0;if(last!=line&&reports<48){last=line;++reports;log("Gun index stage 424: line=%u",line);}return GunIndexCommit::Invalid;};
    const unsigned side=bodyLeases.at(0)==ticket?0:1;
    const auto* lease=bodyLeases.find(ticket);
    auto& hold=gameplayHolds[side];
    const bool physicalWeapon=lease&&kind<2&&nativeWeaponGripPresented(lease->epoch,side,ticket,hold.semantic.entityID,kind)&&
        hold.weaponRecovery.phase()==RoundRecoveryPhase::Ready;
    if(!lease||kind>1||bodyLeases.at(side)!=ticket||physicsDepth||destructionDepth||
       grabIntent.busy()||(hold.body&&!physicalWeapon)||handModes[side]!=HandServoMode::Free||
       !nativeHandWorldReady(lease->epoch,reinterpret_cast<void*>(lease->world)))return invalid(__LINE__);
    const unsigned fit=appliedFits[side];
    if(fit>=4||fit%2!=side)return invalid(__LINE__);
    Matrix idle[19],desired[19];
    if(!gunIndexPoseForHand(kind,false,side,idle)||!gunIndexPoseForHand(kind,pressed,side,desired))return invalid(__LINE__);
    if(physicalWeapon&&kind==1){
        const auto& stroke=shotgunTriggerStroke();
        const int current=stroke.index(side,appliedLocal[side]);
        if(current<0)return invalid(__LINE__);
        const int next=pressed?std::min(current+1,stroke.end):std::max(current-1,0);
        std::memcpy(desired,stroke.pose[side][next],sizeof(desired));
    }
    for(unsigned joint=0;joint<19;++joint)
        if(handJointDefinitions[side][joint].finger!=1&&std::memcmp(&idle[joint],&appliedLocal[side][joint],sizeof(Matrix)))
            return invalid(__LINE__);
    if(!lease->warmed)return GunIndexCommit::Waiting;
    if(successfulHandSteps[side]!=handPhysicsSteps[side])return invalid(__LINE__);
    // Recovery deliberately clears the drive timestamp. Check the failed-step
    // fence first so it cannot be mistaken for an ordinary pending warm-up.
    if(!targetTicks[side]||GetTickCount64()-targetTicks[side]>100)return invalid(__LINE__);
    HandBodyState before;
    if(!handJoints[side].snapshot(before)||!rigidMatrix(before.pose)||!finite(before.velocity)||!finite(before.omega))return invalid(__LINE__);
    void* world=reinterpret_cast<void*>(lease->world);
    const auto clearance=queryGunIndexWorld(lease->epoch,world,fit,before.pose,appliedLocal[side],desired);
    if(clearance!=ShapeQuery::Clear)return clearance==ShapeQuery::Hit?GunIndexCommit::Blocked:GunIndexCommit::Invalid;
    const auto result=installHandArticulation(*lease,side,fit,before,desired,physicalWeapon);
    if(physicalWeapon&&result==GunIndexCommit::Staged){
        hold.weaponIndexRevision=lease->revision;
        hold.weaponIndexStep=handPhysicsSteps[side];
    }
    return result;
}
static GunIndexCommit installHandArticulation(const HandBodyLease& current,unsigned side,unsigned fit,
        const HandBodyState& before,const Matrix (&desired)[19],bool preservePress){
    const auto* lease=&current;const auto ticket=lease->id;
    void* world=reinterpret_cast<void*>(lease->world);
    const auto invalid=[](unsigned){return GunIndexCommit::Invalid;};
    if(!std::memcmp(desired,appliedLocal[side],sizeof(desired)))return GunIndexCommit::Ready;
    if(lease->revision==std::numeric_limits<uint64_t>::max())return invalid(__LINE__);
    if(!worldContains(world,0x20,lease->body))return invalid(__LINE__);
    void* wrapper=reinterpret_cast<void*>(lease->body);
    if(field<uintptr_t>(wrapper,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(wrapper,0x128)!=world||
       field<uintptr_t>(reinterpret_cast<void*>(field<uintptr_t>(wrapper,0)),0x88)!=imageBase+bvr::retail::physics_body_set_shape)return invalid(__LINE__);
    void* raw=field<void*>(wrapper,0x2b8);
    if(!raw||bodyData(raw)!=wrapper)return invalid(__LINE__);
    if(handAsleep[side]) {
        // A collision-eligible articulated input is an intentional interaction,
        // even if skeletal curl/controller position did not change. Wake only
        // this hand and require another native step before replacing its pose.
        handIdle[side].reset();targetHistory[side].reset();
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_auto_sleep)(wrapper,false);
        handAsleep[side]=false;
        return GunIndexCommit::Waiting;
    }
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto setMass=procedure<void (*)(const void*,float,float,float,float)>(module,"NewtonBodySetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    const auto setCOM=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetCentreOfMass");
    if(!getMass||!setMass||!getCOM||!setCOM)return GunIndexCommit::Invalid;
    float mass=0,inertia[3]{},center[4]{};
    getMass(raw,&mass,&inertia[0],&inertia[1],&inertia[2]);getCOM(raw,center);
    if(!std::isfinite(mass)||mass<=0)return GunIndexCommit::Invalid;
    for(unsigned axis=0;axis<3;++axis)if(!std::isfinite(center[axis])||!std::isfinite(inertia[axis])||inertia[axis]<=0)return GunIndexCommit::Invalid;
    Vec3 extent;
    void* next=createNativeHandShape(lease->epoch,fit,world,desired,extent);
    if(!next)return GunIndexCommit::Invalid;
    void* rollback=createNativeHandShape(lease->epoch,fit,world,appliedLocal[side],extent);
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    if(!rollback){destroy(world,next);return GunIndexCommit::Invalid;}
    // Native SetShape releases the previous root/children before assigning.
    // The separately owned rollback clone is the only valid way to restore it.
    const auto assign=reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_body_set_shape);
    frontNativeShapeTree(world,field<void*>(wrapper,0x130));assign(wrapper,next);setCOM(raw,center);setMass(raw,mass,inertia[0],inertia[1],inertia[2]);
    HandBodyState after;
    const bool retained=handJoints[side].snapshot(after)&&!std::memcmp(&before,&after,sizeof(before))&&
        field<void*>(wrapper,0x2b8)==raw&&field<void*>(wrapper,0x130)==next&&field<int>(next,0x64)==1;
    if(!retained) {
        frontNativeShapeTree(world,field<void*>(wrapper,0x130));assign(wrapper,rollback);setCOM(raw,center);setMass(raw,mass,inertia[0],inertia[1],inertia[2]);
        bodyLeases.restartWarmup(ticket);successfulHandSteps[side]=0;
        traceTargetClear261(side,__LINE__);targetTicks[side]=0;handJoints[side].park();
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(wrapper,false);
        return GunIndexCommit::Invalid;
    }
    frontNativeShapeTree(world,rollback);destroy(world,rollback);
    discardCandidate(side);discardFingerQueries(side);
    std::memcpy(appliedLocal[side],desired,sizeof(desired));
    if(!bodyLeases.restartWarmup(ticket))return GunIndexCommit::Invalid;
    successfulHandSteps[side]=0;
    if(!++touchRevision)++touchRevision;
    contactVisual[side].reset();
    if(!preservePress){gripEdges[side].reset();inventoryGripEdges[side].reset();}
    return GunIndexCommit::Staged;
}
