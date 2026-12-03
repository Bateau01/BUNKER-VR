// SPDX-License-Identifier: GPL-3.0-or-later
// Real game world/owner/body; explicit synthetic input and diagnostic held
// admission. This does NOT certify the production dispatcher, item-handler
// adoption, inventory, rendering, floor collision or physical controllers.
int probeNativeRoundRecoveryFlags(uint64_t epoch,void* world,void* body,void* owner) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_ROUND_RECOVERY_PROBE",flag,4)!=1||flag[0]!=L'1')return -1;
    const int shape=inspectNativeRoundShape(epoch,world,body,owner,false);
    if(shape!=1&&shape!=7)return -1;
    const auto sleep=procedure<int (*)(const void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetAutoSleep");
    if(!sleep)return -1;
    return (field<uint8_t>(body,0x2d4)?1:0)|(field<uint8_t>(body,0x2b0)?2:0)|
        (sleep(field<void*>(body,0x2b8))?4:0);
}
int probeNativeRoundRecovery(uint64_t epoch,void* world,void* body,void* owner,
    const Matrix* root,const Matrix* initialModel,unsigned kind,unsigned fit,unsigned initialFlags) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_ROUND_RECOVERY_PROBE",option,4)!=1||option[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||
       !root||!initialModel||!rigidMatrix(*root)||!rigidMatrix(*initialModel)||
       kind>=2||(fit!=0&&fit!=2)||initialFlags!=7||physicsDepth||destructionDepth)return -1;
    InventoryProbeInputScope simulated(true);
    if(!simulated.active||!nativeHandWorldReady(epoch,world))return 0;
    struct Fixture {
        uint64_t epoch=0,hand=0,held=0,step=0,pressStep=0;
        EntityIdentity owner{},body{};
        unsigned kind=2,fit=4,phase=0,calls=0,releaseWait=0;
        int64_t frame=1000000000,press=0;
        bool gravity=false,character=false,staged=false,moved=false;
        Matrix initial=identity();
    };
    static Fixture fixture;
    if(fixture.epoch&&fixture.epoch!=epoch){inventoryProbeHand=0;recoveryObservedBody=recoveryObservedEpoch=0;fixture={};}
    auto fail=[&](const char* reason){
        log("Native recovered round fixture: passed=0 kind=%u fit=%u phase=%u reason=%s",kind,fit,fixture.phase,reason);
        if(fixture.hand)requestNativeHandRelease(fixture.hand);
        inventoryProbeHand=0;recoveryObservedBody=recoveryObservedEpoch=0;fixture.phase=99;return -1;
    };
    if(fixture.phase==99)return -1;
    int profile=-1;
    if(inspectNativeRoundShape(epoch,world,body,owner,false,&profile)!=7||profile!=int(kind*2))return fail("canonical-body");
    const auto ownerID=copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140);
    const auto bodyID=copyEntityIdentity(static_cast<unsigned char*>(body)+0x30);
    if(fixture.epoch&&(fixture.kind!=kind||fixture.fit!=fit||fixture.owner!=ownerID||fixture.body!=bodyID))return fail("identity");
    if(fixture.phase==6)return 1;
    if(++fixture.calls>240)return fail("bounded-timeout");
    auto bodyMatrix=[&](void* wrapper,Matrix& result){
        float values[16]{};getBodyMatrix(field<void*>(wrapper,0x2b8),values);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)result.m[r*4+c]=values[c*4+r];
        return rigidMatrix(result);
    };
    if(!fixture.epoch) {
        if(bodyLeases.at(0)||gameplayHolds[0].body||grabIntent.busy()||grabOwnerPreparation.reservation)return fail("occupied");
        Matrix fingers[19];float open[5]{};
        if(!freeHandPose(0,open,fingers))return fail("free-pose");
        fixture.hand=createNativeHandBody(epoch,fit,world,fingers,*root);
        if(!fixture.hand)return fail("hand-create");
        fixture.epoch=epoch;fixture.kind=kind;fixture.fit=fit;fixture.owner=ownerID;fixture.body=bodyID;
        fixture.gravity=field<uint8_t>(body,0x2d4)!=0;fixture.character=field<uint8_t>(body,0x222)!=0;
        inventoryProbeHand=fixture.hand;return 0;
    }
    HandBodyState physical;Matrix fingers[19];bool warmed=false;
    if(!readNativeHandBody(fixture.hand,physical,fingers,warmed))return fail("hand-lifetime");
    if(!warmed)return 0;
    HandIdleInput input;input.tracked=true;input.target=*root;
    const bool angularValid=GetEnvironmentVariableW(L"BUNKER_VR_ROUND_RECOVERY_ANGULAR",option,4)==1&&option[0]==L'1';
    input.trackedOmegaValid=angularValid;input.trackedOmega={}; // Explicit stationary synthetic sample.
    const float squeeze=fixture.phase==0||fixture.phase==4||fixture.phase==5?0.f:1.f;
    for(float& curl:input.curl)curl=squeeze;
    if(!driveNativeHandBody(fixture.hand,input,HandServoMode::Free)||
       !setNativeHandBodyContacts(fixture.hand,true))return fail("hand-drive");
    fixture.frame+=16666667;
    sampleNativeHandGrip(fixture.hand,77,fixture.frame,true,squeeze);
    if(fixture.phase==0) {
        const auto* hand=bodyLeases.find(fixture.hand);
        if(!hand||queryNativeHandShapeInternal(epoch,world,field<void*>(reinterpret_cast<void*>(hand->body),0x130),
            physical.pose,0,reinterpret_cast<uintptr_t>(body))!=ShapeQuery::Clear)return fail("fixture-world-clearance");
        fixture.step=nativeHandPhysicsStep(fixture.hand);fixture.phase=1;return 0;
    }
    if(fixture.phase==1) {
        fixture.pressStep=nativeHandPhysicsStep(fixture.hand);fixture.phase=2;return 0;
    }
    if(fixture.phase==2) {
        NativeHandPressIdentity press;
        if(!readNativeHandPressIdentity(fixture.hand,press)||press.processedPrediction<press.press)return 0;
        // Explicit diagnostic admission, not a native permission/callback or
        // manifold test. Claim only this actual processed native world press.
        if(press.consumed||press.inputGeneration!=77||!gripEdges[0].claimProcessedSource(
            fixture.hand,77,press.press,GetTickCount64()))return fail("original-press");
        fixture.press=press.press;
        if(!bodyMatrix(body,fixture.initial))return fail("body-pose");
        Matrix center=identity();const auto& source=authoredAmmunition::profiles[kind*2];
        center.m[3]=source.center[0];center.m[7]=source.center[1];center.m[11]=source.center[2];
        const Matrix expected=multiply(*initialModel,center);
        const float initialError=heldLength(subtract(heldPosition(fixture.initial),heldPosition(expected)));
        const float initialAngle=heldLength(worldRotationVector(fixture.initial,expected));
        const float handError=heldLength(subtract(heldPosition(physical.pose),heldPosition(*root)));
        const float handAngle=heldLength(worldRotationVector(physical.pose,*root));
        log("Native recovered round initial: bodyError=%g bodyAngle=%g handError=%g handAngle=%g controlledFlags=%d angularValid=%d",
            initialError,initialAngle,handError,handAngle,!field<uint8_t>(body,0x2d4)&&!field<uint8_t>(body,0x2b0),angularValid);
        if(initialError>.00005f||initialAngle>.00005f||handError>.00005f||handAngle>.00005f||
           field<uint8_t>(body,0x2d4)||field<uint8_t>(body,0x2b0))return fail("controlled-initial-frame");
        fixture.phase=7;return 3; // AS restores the SAME native initialization setters now.
    }
    if(fixture.phase==7) {
        if(probeNativeRoundRecoveryFlags(epoch,world,body,owner)!=int(initialFlags))return fail("initial-flags-not-restored");
        Matrix current;if(!bodyMatrix(body,current))return fail("restored-initial-pose");
        for(unsigned i=0;i<16;++i)if(std::fabs(current.m[i]-fixture.initial.m[i])>1e-6f)return fail("initial-restore-moved-body");
        fixture.gravity=field<uint8_t>(body,0x2d4)!=0;
        GameplayHold next;next.hand=fixture.hand;next.epoch=epoch;next.world=reinterpret_cast<uintptr_t>(world);
        next.inputEpoch=77;next.press=fixture.press;
        next.semantic={epoch,next.world,reinterpret_cast<uintptr_t>(owner),ownerID};
        const Vec3 contact=heldPosition(physical.pose);
        next.localPoint=transform(inverseRigid(fixture.initial),contact);
        const auto reserved=grabOwners.reserve(next.semantic,0);
        if(!reserved.token||reserved.kind!=GrabOwners::Begin::First)return fail("semantic-reserve");
        if(!grabOwners.start(reserved.token)){grabOwners.abort(reserved.token);return fail("semantic-start");}
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::entity_set_interacted)(owner,true);
        if(!nativeInteractionOwnerLive(epoch,world,body,owner)||!liveGameplayOwner(next)||
           !grabOwners.commit(reserved.token)){grabOwners.abort(reserved.token);return fail("semantic-commit");}
        next.body=replaceNativeHeldGraph(epoch,0,world,body,owner);
        if(!next.body){grabOwners.released(0);return fail("held-graph");}
        if(!next.anchor.capture(epoch,next.body,input.target,physical.pose,fixture.initial,contact)){
            next.releasePending=true;gameplayHolds[0]=next;return fail("held-anchor");}
        gameplayHolds[0]=next;fixture.held=next.body;fixture.phase=3;
        recoveryObservedBody=next.body;recoveryObservedEpoch=epoch;recoveryDriveObservation={};
        invalidateContacts(field<void*>(world,0x240));
        log("Native recovered round admission: kind=%u fit=%u diagnosticHold=1 originalWorldPress=1 callbacksOmitted=1",kind,fit);
        return 0;
    }
    if(fixture.phase==3) {
        const auto ticket=fixture.hand;const auto* before=bodyLeases.find(ticket);
        if(!before)return fail("pre-stage-lease");
        const auto lease=*before;HandBodyState stateBefore=physical;
        RoundRecoveryDiagnostic observation;
        int progress=-1;
        {
            struct Capture {
                RoundRecoveryDiagnostic* previous=roundRecoveryDiagnostic;
                explicit Capture(RoundRecoveryDiagnostic& current){roundRecoveryDiagnostic=&current;}
                ~Capture(){roundRecoveryDiagnostic=previous;}
            } capture(observation);
            progress=stageNativeRecoveredRoundGrip(epoch,0,ticket,fixture.held,ownerID,kind);
        }
        if(fixture.calls<16||fixture.calls%8==0||progress!=0) {
            const auto sleep=procedure<int (*)(const void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetSleepState");
            log("Native recovered round trace: call=%u step=%llu delta=%llu phase=%u aligned=%d handError=%g handAngle=%g motorError=%g motorAngle=%g relativeSpeed=%g relativeOmega=%g exact=%d margin=%d handAsleep=%d bodySleep=%d progress=%d",
                fixture.calls,static_cast<unsigned long long>(observation.step),
                static_cast<unsigned long long>(observation.step>=fixture.step?observation.step-fixture.step:0),
                observation.phase,observation.aligned,observation.handError,observation.handAngle,
                observation.motorError,observation.motorAngle,observation.relativeSpeed,observation.relativeOmega,
                observation.exact,observation.margin,
                observation.asleep,sleep?sleep(field<void*>(body,0x2b8)):-1,progress);
            const auto& drive=recoveryDriveObservation;
            const auto omega=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetOmega");
            float w[4]{};if(omega)omega(field<void*>(body,0x2b8),w);
            Matrix actual;const bool valid=bodyMatrix(body,actual);
            const Vec3 current=valid?Vec3{actual.m[0]*w[0]+actual.m[4]*w[1]+actual.m[8]*w[2],
                actual.m[1]*w[0]+actual.m[5]*w[1]+actual.m[9]*w[2],
                actual.m[2]*w[0]+actual.m[6]*w[1]+actual.m[10]*w[2]}:Vec3{};
            log("Native recovered round torque: step=%llu dt=%g mass=%g solverMass=%g inertia=(%g,%g,%g) solverInertia=(%g,%g,%g) inverseInertia=(%g,%g,%g) omegaBefore=(%g,%g,%g) torque=(%g,%g,%g) omegaAfter=(%g,%g,%g) direct=%d",
                static_cast<unsigned long long>(drive.step),drive.dt,drive.mass,drive.solverMass,
                drive.inertia.x,drive.inertia.y,drive.inertia.z,
                drive.solverInertia.x,drive.solverInertia.y,drive.solverInertia.z,
                drive.inverseInertia.x,drive.inverseInertia.y,drive.inverseInertia.z,
                drive.localOmega.x,drive.localOmega.y,drive.localOmega.z,
                drive.localTorque.x,drive.localTorque.y,drive.localTorque.z,current.x,current.y,current.z,drive.direct);
        }
        fixture.step=observation.step;
        if(progress<0)return fail("authored-grip");
        if(progress==1) {
            HandBodyState after;Matrix applied[19];bool warm=false;
            const auto* current=bodyLeases.find(ticket);
            if(!current||current->body!=lease.body||current->revision!=lease.revision+1||
               !readNativeHandBody(ticket,after,applied,warm)||warm||
               std::memcmp(&stateBefore,&after,sizeof(after))||nativeHeldGripTicket(epoch,0)!=fixture.held||
               field<uint8_t>(body,0x2d4)||!field<uint8_t>(owner,0x3f8))return fail("in-place-state");
            fixture.staged=true;
        }
        if(progress!=2)return 0;
        if(!observation.aligned||observation.relativeSpeed<0||observation.relativeSpeed>.020f||
           observation.relativeOmega<0||observation.relativeOmega>.1f)return fail("unstable-ready-grip");
        Matrix actual,model,expected;NativeHandPressIdentity press;
        if(!fixture.staged||!bodyMatrix(body,actual)||
           !readNativeHeldRoundModelPose(epoch,0,kind,model)||
           !readNativeHandPressIdentity(ticket,press)||press.press!=fixture.press||!press.consumed||
           nativeInventoryHandTool(epoch,0,77)!=kind+3||readNativeHandGripEdge(ticket,nativeHandPhysicsStep(ticket))!=0)
            return fail("ready-owner-input");
        Matrix offset=identity();const auto& source=authoredAmmunition::profiles[kind*2];
        offset.m[3]=-source.center[0];offset.m[7]=-source.center[1];offset.m[11]=-source.center[2];
        expected=multiply(actual,offset);
        for(unsigned i=0;i<16;++i)if(std::fabs(model.m[i]-expected.m[i])>1e-6f)return fail("actual-model-frame");
        const Vec3 moved=subtract(heldPosition(actual),heldPosition(fixture.initial));
        const Vec3 rotated=worldRotationVector(fixture.initial,actual);
        fixture.moved=dot(moved,moved)>.005f*.005f||dot(rotated,rotated)>.05f*.05f;
        if(!fixture.moved)return fail("fixture-did-not-exercise-alignment");
        fixture.phase=4;
        log("Native recovered round authored: kind=%u fit=%u movedByMotor=1 sameHandBody=1 sameHeldBody=1 originalPress=1 actualModelFrame=1",kind,fit);
        return 0;
    }
    if(fixture.phase==4){fixture.phase=5;return 0;} // Release input must reach the native outer update.
    if(nativeHeldGripTicket(epoch,0))return ++fixture.releaseWait>5?fail("release-not-applied"):0;
    if(field<uint8_t>(owner,0x3f8))return ++fixture.releaseWait>5?fail("semantic-leave-not-applied"):0;
    if((field<uint8_t>(body,0x2d4)!=0)!=fixture.gravity||
       (field<uint8_t>(body,0x222)!=0)!=fixture.character||nativeInventoryHandTool(epoch,0,77)||
       probeNativeRoundRecoveryFlags(epoch,world,body,owner)!=int(initialFlags)||
       stageNativeRecoveredRoundGrip(epoch,0,fixture.hand,fixture.held,ownerID,kind)!=-1)return fail("release-restoration");
    const auto shapes=field<uint64_t>(world,0x18),bodies=field<uint64_t>(world,0x28);
    if(!releaseNativeHandBody(fixture.hand)||field<uint64_t>(world,0x18)+fittedHandPartCount229(fit)+1!=shapes||
       field<uint64_t>(world,0x28)+1!=bodies)return fail("hand-retirement-balance");
    inventoryProbeHand=0;recoveryObservedBody=recoveryObservedEpoch=0;fixture.hand=0;fixture.phase=6;
    log("Native recovered round fixture: passed=1 kind=%u fit=%u gravityRestored=1 semanticLeave=1 staleRejected=1 handShapesBalanced=1 noInventoryCalls=1",kind,fit);
    return 1;
}
