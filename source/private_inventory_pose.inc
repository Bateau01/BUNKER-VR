// SPDX-License-Identifier: GPL-3.0-or-later
// Included in the explicitly enabled private HPL/Newton fixture only. Real
// collision bodies and input state machines; source/native reservation is
// synthetic. No engine item, inventory permission or controller is claimed.
bool verifyPrivateInventorySourcePose(uint64_t epoch,unsigned fit,uint64_t& ticket,
                                      void* world,HandIdleInput& target,unsigned cycle) {
    if(fit%2)return true; // Canonical reload poses are currently left-only.
    // Use the existing explicit background-only COPIED XR readiness view.
    // Production lifecycle, native pause/story restrictions and XR stay intact.
    if(!beginInventoryProbeInput())return false;
    struct InputScope {~InputScope(){endInventoryProbeInput();}} inputScope;
    Matrix original[19];std::memcpy(original,appliedLocal[0],sizeof(original));
    int64_t prediction=9000000000ll;
    uint64_t publication=1000;
    const uint64_t generation=17;
    auto fail=[&](unsigned kind,const char* reason){
        log("Native private inventory pose: cycle=%u kind=%u passed=0 reason=%s",cycle,kind,reason);return false;};
    auto advance=[&](bool worldGrip,bool inventoryGrip,float squeeze){
        prediction+=16666667ll;++publication;target.target.m[3]+=.001f;
        if(!driveNativeHandBody(ticket,target,HandServoMode::Free)||!setNativeHandBodyContacts(ticket,true))return false;
        sampleNativeHandGrip(ticket,generation,prediction,worldGrip,squeeze);
        sampleNativeInventoryGrip(ticket,generation,prediction,inventoryGrip,squeeze);
        worldUpdate(world,1.f/60);return true;
    };
    for(unsigned kind=0;kind<2;++kind) {
        // A moving, collision-clear Free hand is established before the
        // source edge. No authored starting body or final state is injected.
        for(unsigned i=0;i<12;++i)if(!advance(true,false,0))return fail(kind,"free-input");
        prediction+=16666667ll;++publication;
        sampleNativeHandGrip(ticket,generation,prediction,true,1);
        NativeHandPressIdentity early;
        if(!readNativeHandPressIdentity(ticket,early)||early.processedPrediction>=early.press)return fail(kind,"early-source");
        InventoryPoseSource event;event.physical=early;event.publication=publication;
        event.prediction=prediction;event.squeeze=1;event.scriptScope=0x50524956415445ull;event.side=0;
        InventoryPoseGrant source;
        const auto token=source.offer(event,GetTickCount64());
        const InventoryPoseBinding binding{77+kind,{{1,700+kind,9}},kind+3};
        if(!token||!source.bind(token,event.scriptScope,binding,GetTickCount64()))return fail(kind,"synthetic-source-bind");
        if(stageNativeInventoryPose(source,token,ticket,fit)!=InventoryPoseCommit::Waiting)return fail(kind,"pre-physics-claim");
        worldUpdate(world,1.f/60);
        NativeHandPressIdentity processed;
        if(!readNativeHandPressIdentity(ticket,processed)||processed.processedPrediction!=prediction||
           processed.consumed||readNativeHandGripEdge(ticket,processed.step)!=early.press)return fail(kind,"source-processed");
        const bool injectRestore=cycle==2&&kind==0;injectCandidateFailure=injectRestore;
        const auto old=ticket;HandBodyState before;Matrix beforeLocal[19];bool warm=false;
        if(!readNativeHandBody(old,before,beforeLocal,warm)||!warm)return fail(kind,"before-body");
        auto result=stageNativeInventoryPose(source,token,ticket,fit);
        if(result!=(injectRestore?InventoryPoseCommit::Restored:InventoryPoseCommit::Staged))return fail(kind,"stage");
        if(source.phase()!=(injectRestore?InventoryPosePhase::Claimed:InventoryPosePhase::Replacing))return fail(kind,"stage-phase");
        HandBodyState after;Matrix applied[19];
        if(old==ticket||readNativeHandBody(old,after,applied,warm)||
           !readNativeHandBody(ticket,after,applied,warm)||warm)return fail(kind,"replacement-lifetime");
        for(unsigned k=0;k<16;++k)if(std::fabs(after.pose.m[k]-before.pose.m[k])>1e-6f)return fail(kind,"replacement-root");
        uint64_t input=0;int64_t press=0;
        if(inventoryGripEdges[0].heldIdentity(ticket,GetTickCount64(),input,press)||
           readNativeHandGripEdge(ticket,nativeHandPhysicsStep(ticket)))return fail(kind,"premature-input");
        // Complete the real dormant step before trying to drive the new body.
        worldUpdate(world,1.f/60);
        if(injectRestore) {
            for(unsigned i=0;i<12;++i){
                if(!advance(false,false,1)||!source.observe(epoch,reinterpret_cast<uintptr_t>(world),generation,
                    publication,prediction,GetTickCount64(),true,1))return fail(kind,"rollback-input");
            }
            const auto restored=ticket;
            result=stageNativeInventoryPose(source,token,ticket,fit);
            if(result!=InventoryPoseCommit::Staged||ticket==restored)return fail(kind,"rollback-retry");
            worldUpdate(world,1.f/60);
        }
        if(!advance(false,false,1)||!source.observe(epoch,reinterpret_cast<uintptr_t>(world),generation,
            publication,prediction,GetTickCount64(),true,1))return fail(kind,"warm-input");
        if(stageNativeInventoryPose(source,token,ticket,fit)!=InventoryPoseCommit::Ready)return fail(kind,"warm");
        Matrix expected[19];if(!toolHandPose(0,static_cast<HandTool>(kind+3),expected)||
            !readNativeHandBody(ticket,after,applied,warm)||!warm||std::memcmp(expected,applied,sizeof(applied)))return fail(kind,"applied-pose");
        auto wrong=binding;wrong.owner.words[1]++;
        if(adoptNativeInventoryPose(source,token,wrong,ticket)||source.token()!=token)return fail(kind,"foreign-owner");
        if(!adoptNativeInventoryPose(source,token,binding,ticket)||source.token()||
           adoptNativeInventoryPose(source,token,binding,ticket))return fail(kind,"one-shot-adoption");
        for(unsigned i=0;i<3;++i) {
            if(!advance(false,true,1)||!inventoryGripEdges[0].heldIdentity(ticket,GetTickCount64(),input,press)||
               input!=generation||press!=early.press||readNativeHandPressIdentity(ticket,processed)||
               readNativeHandGripEdge(ticket,nativeHandPhysicsStep(ticket)))return fail(kind,"held-continuity");
        }
        if(!advance(false,true,0)||inventoryGripEdges[0].heldIdentity(ticket,GetTickCount64(),input,press))return fail(kind,"release");
        for(unsigned i=0;i<12;++i)if(!advance(false,false,0))return fail(kind,"restore-input");
        const auto authored=ticket;
        if(rebuildNativeHandPose(ticket,fit,original)!=HandPoseCommit::Staged||ticket==authored)return fail(kind,"restore-free");
        worldUpdate(world,1.f/60);
        if(!advance(true,false,0))return fail(kind,"free-ready");
        log("Native private inventory pose: cycle=%u kind=%u passed=1 freeStart=1 processedFirst=1 retiredOld=1 rootRetained=1 authoredWarm=1 inventoryOnly=1 originalPress=1 once=1 release=1 rollback=%u",cycle,kind,injectRestore?1u:0u);
    }
    return true;
}
