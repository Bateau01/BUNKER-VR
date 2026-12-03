// Called on the game owner. No borrowed body or script pointer is retained.
void sampleSupportedShell(uint64_t epoch,unsigned side,bool eligible,const Matrix& mouth,const Matrix& actual){
    if(side>1||physicsDepth||destructionDepth||!scriptExecutionScope()||!rigidMatrix(mouth)||!rigidMatrix(actual))return;
    auto& h=gameplayHolds[side];auto& s=h.shellPush;
    const auto& proxy=shotgunContact157;
    const auto* lease=bodyLeases.find(h.hand);
    if(!h.body||h.epoch!=epoch||h.releasePending||h.inventoryTool!=HandTool::ShotgunRound||!lease)return;
    if(!eligible||!proxy.borrowedCarrier||proxy.retiring||proxy.epoch!=epoch||proxy.side!=side||
       proxy.gun!=s.gun||proxy.round!=h.semantic.entityID||h.world!=reinterpret_cast<uintptr_t>(proxy.world)){
        s.phase=SupportedShell::Phase::Pinch;s.contactStep=0;return;
    }
    if(!lease->warmed||successfulHandSteps[side]!=handPhysicsSteps[side])return;
    const auto inverse=inverseRigid(mouth),relative=multiply(inverse,actual);
    if(s.phase==SupportedShell::Phase::Pinch){
        const auto step=handPhysicsSteps[side];
        if(!s.contactStep||step<s.contactStep||step-s.contactStep>1||!s.support(relative,proxy.gun))return;
        s.fingersReady=false;
        if(privatePhysicalRoundSourceFrame())log("Shotgun shell supported: side=%u step=%llu",side,(unsigned long long)step);
    }
    HandBodyState hand;
    if(!handJoints[side].snapshot(hand)||!rigidMatrix(hand.pose))return;
    // The selected thumb skin vertex touches the rim. Use the accepted hand
    // root on each sample, independently of the tracked controller position.
    Matrix grip,fingers[19];
    if(!shotgunThumbGrip(side,grip,fingers))return;
    const auto rim=SupportedShell::brassRim;
    const auto pad=transform(multiply(inverse,multiply(hand.pose,grip)),{rim.x,side?-rim.y:rim.y,rim.z});
    if(heldLength(subtract(pad,heldPosition(relative)))>.20f){
        s.phase=SupportedShell::Phase::Pinch;s.contactStep=0;return;
    }
    const auto earlier=s.phase;
    s.drive(relative,pad);
    if(earlier!=s.phase&&privatePhysicalRoundSourceFrame())log("Shotgun thumb contact: side=%u pushing=%d",side,s.phase==SupportedShell::Phase::Pushing);
    const auto& ammo=authoredAmmunition::profiles[2];
    Matrix centre=identity();centre.m[3]=ammo.center[0];centre.m[7]=ammo.center[1];centre.m[11]=ammo.center[2];
    s.bodyDemand=multiply(mouth,multiply(s.local,centre));s.stamp=GetTickCount64();
}
void presentSupportedShell(uint64_t epoch,unsigned side,uint64_t ticket){
    if(side>1||physicsDepth||destructionDepth||grabIntent.busy()||handModes[side]!=HandServoMode::Free)return;
    auto& h=gameplayHolds[side];auto& s=h.shellPush;
    const bool supported=s.phase!=SupportedShell::Phase::Pinch;
    if(!supported&&!s.poseRevision)return;
    const auto* lease=bodyLeases.find(ticket);
    if(!lease||!lease->warmed||h.epoch!=epoch||h.hand!=ticket||h.releasePending||!h.body||
       h.inventoryTool!=HandTool::ShotgunRound||bodyLeases.at(side)!=ticket||!liveGameplayOwner(h)||
       successfulHandSteps[side]!=handPhysicsSteps[side]||!targetTicks[side]||
       GetTickCount64()-targetTicks[side]>100)return;
    const unsigned fit=appliedFits[side];void* world=reinterpret_cast<void*>(h.world);
    if(fit>=4||fit%2!=side||!nativeHandWorldReady(epoch,world))return;
    Matrix cartridge,goal[19];
    if(!(supported?shotgunThumbGrip(side,cartridge,goal):reloadGripForHand(1,side,cartridge,goal)))return;
    if(!std::memcmp(appliedLocal[side],goal,sizeof(goal))){
        s.fingersReady=supported;
        if(!supported)s.poseRevision=0;
        return;
    }
    if(s.poseStep==handPhysicsSteps[side])return;
    HandBodyState before;MechanismHandSweep136 sweep;
    if(!handJoints[side].snapshot(before)||!rigidMatrix(before.pose)||!sweep.initialize(fit,appliedLocal[side],goal))return;
    const unsigned span=std::min(4u,sweep.steps());
    auto* guard=pumpPoseGuard136(world,fit,sweep,.5f*span/sweep.steps(),span);
    if(!guard)return;
    const auto clear=queryNativeHandShape(epoch,world,guard,before.pose,side);
    reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,guard);
    if(clear!=ShapeQuery::Clear)return;
    Matrix next[19];HandCollisionPose bounds;
    if(!sweep.sample(float(span)/sweep.steps(),next,bounds))return;
    if(installHandArticulation(*lease,side,fit,before,next,true)==GunIndexCommit::Staged){
        s.poseRevision=lease->revision;s.poseStep=handPhysicsSteps[side];
    }
}
