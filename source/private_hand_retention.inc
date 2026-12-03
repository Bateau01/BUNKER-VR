// SPDX-License-Identifier: GPL-3.0-or-later
// Actual HPL/Newton private world. The wall is deliberately moved through the
// same path in live-target and retained-target phases; no hand pose is assigned.
bool verifyPrivateHandRetentionContact(uint64_t epoch,unsigned fit,uint64_t ticket,void* world,void* wall,
                                      const HandIdleInput& original,unsigned cycle) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_HAND_RETENTION_CONTACT_PROBE",flag,4)!=1||flag[0]!=L'1')return true;
    if(!privateWorldActive||physicsDepth||destructionDepth)return false;
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!lease->warmed||lease->epoch!=epoch||lease->world!=reinterpret_cast<uintptr_t>(world)||
       bodyLeases.at(fit%2)!=ticket||!nativeHandWorldReady(epoch,world))return false;
    log("Native private retained contact begin: cycle=%u",cycle);
    const unsigned side=fit%2;const uintptr_t initialBody=lease->body;
    auto* wallRaw=field<void*>(wall,0x2b8);
    auto* wallShape=field<void*>(wall,0x130);
    auto* handShape=field<void*>(reinterpret_cast<void*>(initialBody),0x130);
    const auto module=GetModuleHandleW(L"Newton.dll");
    using Transform=void (*)(const void*,const float*,int);
    const auto getCallback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    if(!wallRaw||!wallShape||!handShape||!getCallback||!setMatrix||!getMass||!getCOM)return false;
    const auto transform=getCallback(wallRaw);
    if(reinterpret_cast<uintptr_t>(transform)!=imageBase+bvr::retail::physics_transform_callback)return false;
    const Matrix wallStart=field<Matrix>(wall,0x48);
    const auto moveWall=[&](const Matrix& pose){
        float native[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[r*4+c]=pose.m[c*4+r];
        setMatrix(wallRaw,native);transform(wallRaw,native,0);
    };
    struct Restore {const decltype(moveWall)& move;Matrix original;~Restore(){move(original);}} restore{moveWall,wallStart};
    float properties[8]{};
    auto* handRaw=field<void*>(reinterpret_cast<void*>(initialBody),0x2b8);
    getMass(handRaw,&properties[0],&properties[1],&properties[2],&properties[3]);getCOM(handRaw,properties+4);
    struct Measurement {unsigned contacts=0;float shift=0,depth=0;};Measurement measured[2];
    unsigned phase=0,step=0;
    const auto fail=[&](const char* why){log("Native private retained contact failed: cycle=%u phase=%u step=%u reason=%s",cycle,phase,step,why);return false;};
    const auto pair=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
    for(phase=0;phase<2;++phase) {
        moveWall(wallStart);
        for(step=0;step<120;++step){
            if(!driveNativeHandBody(ticket,original,HandServoMode::Free)||!setNativeHandBodyContacts(ticket,true))return fail("restore-live");
            worldUpdate(world,1.f/60);
        }
        HandBodyState start;if(!handJoints[side].snapshot(start))return fail("start-snapshot");
        HandIdleInput hold;hold.tracked=true;hold.target=start.pose;
        for(step=0;step<90;++step) {
            Matrix wallPose=wallStart;wallPose.m[3]-=.04f*std::min(step,59u)/59.f;
            moveWall(wallPose);
            if(phase==0) {
                if(!driveNativeHandBody(ticket,hold,HandServoMode::Free)||!setNativeHandBodyContacts(ticket,true))return fail("live-target");
            }else {
                if(!retainNativeHandBody(ticket))return fail("retain-target");
                const int64_t frame=20000000000ll+int64_t(step)*16666667ll;
                sampleNativeHandGrip(ticket,91,frame,true,(step/10)%2?1.f:0.f);
                sampleNativeInventoryGrip(ticket,92,frame,true,(step/8)%2?1.f:0.f);
            }
            worldUpdate(world,1.f/60);
            lease=bodyLeases.find(ticket);
            if(!lease||lease->body!=initialBody||field<void*>(reinterpret_cast<void*>(lease->body),0x130)!=handShape)return fail("body-identity");
            HandBodyState body;if(!handJoints[side].snapshot(body))return fail("body-snapshot");
            if(handJoints[side].hasContact())++measured[phase].contacts;
            measured[phase].shift=std::max(measured[phase].shift,start.pose.m[3]-body.pose.m[3]);
            // Only depth is required here. A zero-depth native hit can lack
            // an escape normal while still establishing zero penetration.
            const auto penetration=queryNativePenetration(pair,world,handShape,body.pose,wallShape,wallPose);
            if(phase==1&&step==0){
                int reason=0;const auto manifold=queryNativeContact(pair,world,handShape,body.pose,wallShape,wallPose,&reason);
                log("Native private retained contact protocol: cycle=%u manifoldValid=%d manifoldHit=%d reason=%d penetrationValid=%d penetrationHit=%d depth=%g",
                    cycle,manifold.valid,manifold.hit,reason,penetration.valid,penetration.hit,penetration.depth);
            }
            if(!penetration.valid||!std::isfinite(penetration.depth))return fail("penetration-query");
            measured[phase].depth=std::max(measured[phase].depth,penetration.depth);
            if(phase) {
                NativeHandTouch touches[128]{};unsigned count=0;uint64_t generation=0;int64_t press=0;
                const auto physicsStep=nativeHandPhysicsStep(ticket);
                if(!nativeHandBodyRetained(ticket)||readNativeHandGripEdge(ticket,physicsStep)||
                   nativeHandGripHolding(ticket,91,20000000000ll+10ll*16666667ll)||
                   readNativeHandTouches(ticket,physicsStep,touches,count)||count||
                   inventoryGripEdges[side].heldIdentity(ticket,GetTickCount64(),generation,press)||generation||press)return fail("input-authority");
            }
        }
    }
    float after[8]{};getMass(handRaw,&after[0],&after[1],&after[2],&after[3]);getCOM(handRaw,after+4);
    const bool propertiesKept=std::memcmp(properties,after,sizeof(properties))==0;
    const bool response=measured[0].contacts>=30&&measured[1].contacts>=30&&measured[0].shift>.015f&&measured[1].shift>.015f&&
        measured[1].depth<=measured[0].depth+.0005f;
    log("Native private retained contact: cycle=%u fit=%u liveContact=%u retainedContact=%u liveShift=%g retainedShift=%g liveDepth=%g retainedDepth=%g properties=%d inputDenied=1 passed=%d",
        cycle,fit,measured[0].contacts,measured[1].contacts,measured[0].shift,measured[1].shift,measured[0].depth,measured[1].depth,propertiesKept,response&&propertiesKept);
    moveWall(wallStart);
    for(step=0;step<120;++step){if(!driveNativeHandBody(ticket,original,HandServoMode::Free))return fail("resume-live");worldUpdate(world,1.f/60);}
    return response&&propertiesKept&&!nativeHandBodyRetained(ticket);
}
