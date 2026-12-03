// SPDX-License-Identifier: GPL-3.0-or-later
int probeNativeGunIndexInput(uint64_t epoch,unsigned kind,void* world,const Matrix* grip,bool active,bool tracked,float trigger) {
    const auto* state=scriptLifecycle();
    if(!gunIndexInputProbe||!state||state->epoch!=epoch||gunIndexInputDepth)return -1;
    const auto fail=[&](const char* reason){if(gunIndexInput.errors++<8)log("Native gun index input failure: kind=%u reason=%s tick=%u",kind,reason,gunIndexInput.ticks);return -1;};
    if(!active) {
        const auto ticket=gunIndexInput.hand.ticket;
        clearGunIndexInput("requested");flushNativeHandReleases();
        HandBodyState body;Matrix local[19];bool warm=false;
        const bool retired=!ticket||!readNativeHandBody(ticket,body,local,warm);
        log("Native gun index input retired: passed=%d",retired);
        return retired?1:-1;
    }
    if(kind>1||!world||!grip||!rigidMatrix(*grip)||!std::isfinite(trigger)||trigger<0||trigger>1||physicalHands[1].ticket)return fail("arguments-or-renderer-owner");
    if(gunIndexInput.active&&(gunIndexInput.epoch!=epoch||gunIndexInput.kind!=kind||gunIndexInput.hand.world!=world))clearGunIndexInput("identity");
    if(!gunIndexInput.active) {
        gunIndexInput.active=true;gunIndexInput.epoch=epoch;gunIndexInput.kind=kind;
        gunIndexInput.hand.world=world;gunIndexInput.hand.fit=1;
        // Private variant selector cannot change production hand selection.
        wchar_t fitOption[4]{};
        if(GetEnvironmentVariableW(L"BUNKER_VR_GUN_HAND_FIT_PROBE",fitOption,4)==1&&fitOption[0]==L'3')
            gunIndexInput.hand.fit=3;
        log("Native gun index input rig: kind=%u fit=%u",kind,gunIndexInput.hand.fit);
    }
    if(++gunIndexInput.ticks>12000){clearGunIndexInput("timeout");return -1;}
    GunIndexInputScope scope;
    if(gunProductionFrameProbe()){
        gunIndexInput.rendererOrigin=*grip;gunIndexInput.rendererTracked=tracked;
        gunIndexInput.rendererTrigger=trigger;gunIndexInput.rendererInput=gunIndexInput.ticks;
        return physicalHands[1].ticket?1:0; // Actual renderer drives/publishes later, at the player viewport.
    }
    if(!preparePhysicalGunOwner(epoch,kind,tracked))return 0;
    if(!tracked){
        wchar_t option[4]{};
        const bool retention=GetEnvironmentVariableW(L"BUNKER_VR_GUN_RETENTION_PROBE",option,4)==1&&option[0]==L'1';
        const bool wasRetained=physicalHands[1].retained;
        if(retention&&retainPhysicalGunPresentation(epoch,kind)) {
            ++gunIndexInput.retainedFrames;if(!wasRetained)++gunIndexInput.retainedEntries;
            Matrix root;Vec3 point{};bool pressed=false;NativeHandTouch touches[128]{};unsigned count=0;
            const auto ticket=physicalHands[1].ticket;
            if(nativeGunIndexTicket(epoch,kind)||readNativeGunIndexState(epoch,kind,pressed)||
               readNativeToolRoot(epoch,1,kind+1,root)||readNativeHandRoot(epoch,1,root)||
               readNativeHandPoint(epoch,1,-1,point)||
               readNativeHandGripEdge(ticket,nativeHandPhysicsStep(ticket))||
               readNativeHandTouches(ticket,nativeHandPhysicsStep(ticket),touches,count)||count)
                ++gunIndexInput.retainedErrors;
        }else releasePhysical(1);
        return 1;
    }
    wchar_t sourceOption[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_GUN_ROOT_SOURCE_PROBE",sourceOption,4)==1&&sourceOption[0]==L'1'){
        // Actual controller-grip target stays unchanged. Only incidental
        // anatomical/calibrated-palm availability alternates, synthetically.
        const unsigned incidental=(gunIndexInput.ticks/240)%2?1u:4u;
        if(gunIndexInput.rootIncidental&&gunIndexInput.rootIncidental!=incidental)++gunIndexInput.rootChanges;
        gunIndexInput.rootIncidental=incidental;
        const unsigned source=handRootSource(incidental,true,true);
        // The existing private script producer uses UINT64_MAX generation.
        if(physicalHands[1].rootSource.sample(epoch,UINT64_MAX,source)){
            if(physicalHands[1].ticket)++gunIndexInput.rootRetirements;
            releasePhysical(1);
        }
    }
    const bool recovering=physicalHands[1].retained;
    if(!nativeHandWorldReady(epoch,world))return 0;
    Matrix item,root,fingers[19];float curls[5]{};curls[1]=trigger;
    const auto tool=kind==0?HandTool::Revolver:HandTool::Shotgun;
    if(!controllerWeaponPose(kind,*grip,item,root)||!toolHandPose(1,tool,fingers))return fail("pose-profile");
    // Bounded value-only input capture for the free-space recovery regression.
    // Preserve the caller's target before presentation replaces it with physics.
    if(gunIndexInput.ticks<=320)log("Native gun input pose: tick=%u grip=(%g,%g,%g,%g,%g,%g,%g,%g,%g,%g,%g,%g) target=(%g,%g,%g,%g,%g,%g,%g,%g,%g,%g,%g,%g)",
        gunIndexInput.ticks,grip->m[0],grip->m[1],grip->m[2],grip->m[3],grip->m[4],grip->m[5],grip->m[6],grip->m[7],grip->m[8],grip->m[9],grip->m[10],grip->m[11],
        root.m[0],root.m[1],root.m[2],root.m[3],root.m[4],root.m[5],root.m[6],root.m[7],root.m[8],root.m[9],root.m[10],root.m[11]);
    const bool presented=physicalPresentation(1,epoch,0,trigger,curls,nullptr,tool,root,fingers);
    if(presented&&!bindPhysicalGunOwner(epoch,kind))return fail("native-display-owner-bind");
    if(recovering&&presented&&!physicalHands[1].retained)++gunIndexInput.retainedRecovered;
    auto& hand=physicalHands[1];
    if(presented) {
        HandBodyState body;Matrix applied[19];bool warmed=false;
        if(!hand.ticket||!readNativeHandBody(hand.ticket,body,applied,warmed))return fail("presented-body");
        if(warmed&&nativeGunIndexPoseValidated(hand.ticket)) {
            if(std::memcmp(&root,&body.pose,sizeof(root))||std::memcmp(fingers,applied,sizeof(applied)))return fail("accepted-pose-mismatch");
            probeNativeGunSelfRay(epoch,kind,hand.ticket);
        }else if(!hand.visualValid||std::memcmp(&root,&hand.visualRoot,sizeof(root))||
                 std::memcmp(fingers,hand.visualFingers,sizeof(fingers)))return fail("pending-pose-mismatch");
        ++gunIndexInput.presented;
    }
    if(gunIndexInput.ticks<=3)log("Native gun index input frame: kind=%u tick=%u presented=%d ticket=%llu",kind,gunIndexInput.ticks,presented,static_cast<unsigned long long>(hand.ticket));
    return presented?1:0;
}
