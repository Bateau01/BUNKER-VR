bool verifyPrivateGunIndexCommit(void* world,unsigned cycle) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_GUN_INDEX_SWEEP_PROBE",flag,4)!=1||flag[0]!=L'1')return true;
    const auto fail=[&](const char* stage){log("Native private gun index commit failure: cycle=%u stage=%s physicsDepth=%u destructionDepth=%u rightTicket=%llu",cycle,stage,physicsDepth,destructionDepth,static_cast<unsigned long long>(bodyLeases.at(1)));return false;};
    if(!privateWorldActive||physicsDepth||destructionDepth||bodyLeases.at(1))return fail("entry");
    const auto* state=scriptLifecycle();if(!state)return fail("lifecycle");
    const auto epoch=state->epoch;const unsigned kind=cycle%2,fit=(cycle/2)%2*2+1;
    Matrix idle[19],pressed[19];if(!gunIndexPose(kind,false,idle)||!gunIndexPose(kind,true,pressed))return false;
    Matrix root=identity();root.m[3]=.37f;root.m[7]=-.21f;root.m[11]=.49f;
    const auto shapes=field<uint64_t>(world,0x18),bodies=field<uint64_t>(world,0x28);
    const auto ticket=createClearNativeHandBody(epoch,fit,world,idle,root);if(!ticket){
        log("Native private gun index spawn: ready=%d candidate=%p margin=%p bodies=%llu",nativeHandWorldReady(epoch,world),candidates[1].shape,candidates[1].margin,static_cast<unsigned long long>(field<uint64_t>(world,0x28)));
        return fail("clear-spawn");
    }
    worldUpdate(world,1.f/60);
    HandIdleInput input;input.tracked=true;input.target=root;
    if(!driveNativeHandBody(ticket,input,HandServoMode::Free)||!setNativeHandBodyContacts(ticket,true))return fail("initial-drive");
    worldUpdate(world,1.f/60);
    const auto* lease=bodyLeases.find(ticket);if(!lease)return fail("initial-lease");
    const auto body=lease->body;auto* raw=field<void*>(reinterpret_cast<void*>(body),0x2b8);
    Matrix leftLocal[19];float curls[5]{};
    if(!freeHandPose(0,curls,leftLocal))return fail("left-profile");
    Matrix leftRoot=root;leftRoot.m[3]+=1.f;
    const auto leftTicket=createClearNativeHandBody(epoch,fit-1,world,leftLocal,leftRoot);
    if(!leftTicket)return fail("left-spawn");
    worldUpdate(world,1.f/60);
    HandIdleInput leftInput;leftInput.tracked=true;leftInput.target=leftRoot;
    if(!driveNativeHandBody(leftTicket,leftInput,HandServoMode::Free)||!setNativeHandBodyContacts(leftTicket,true)||
       !driveNativeHandBody(ticket,input,HandServoMode::Free))return fail("left-drive");
    worldUpdate(world,1.f/60);
    const auto leftBefore=*bodyLeases.find(leftTicket);
    if(!verifyPrivateGunAimSpace(world,epoch,ticket,leftTicket,cycle))return fail("gun-aim-space");
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    const auto getSleep=procedure<int (*)(const void*)>(module,"NewtonBodyGetSleepState");
    const auto getAutoSleep=procedure<int (*)(const void*)>(module,"NewtonBodyGetAutoSleep");
    if(!getMass||!getCOM||!getSleep||!getAutoSleep)return fail("mass-sleep-api");
    float properties[8]{};getMass(raw,&properties[0],&properties[1],&properties[2],&properties[3]);getCOM(raw,properties+4);
    const auto flagValue=[](void* wrapper){return unsigned(field<uint8_t>(wrapper,8))|
        (unsigned(field<uint8_t>(wrapper,0x2d4))<<8)|(unsigned(field<uint8_t>(wrapper,0x222))<<16)|(unsigned(field<uint8_t>(wrapper,0x2b0))<<24);};
    const auto flags=flagValue(reinterpret_cast<void*>(body));
    bool propertiesPreserved=true,leftPreserved=true;
    const auto rowsBefore=handJoints[1].rowsSubmitted();
    unsigned staged=0,waited=0,ready=0;
    for(bool down:{true,false,true,false}) {
        input.curl[1]=down?1.f:0.f;
        if(!driveNativeHandBody(ticket,input,HandServoMode::Free))return false;
        const auto result=stageNativeGunIndex(ticket,kind,down);
        if(result!=GunIndexCommit::Staged){log("Native private gun index commit rejection: cycle=%u pressed=%d result=%u",cycle,down,unsigned(result));return false;}
        ++staged;
        if(stageNativeGunIndex(ticket,kind,down)!=GunIndexCommit::Waiting)return fail("pending-must-wait");
        HandBodyState hidden;Matrix local[19];bool warm=true;
        if(!readNativeHandBody(ticket,hidden,local,warm)||warm)return fail("pending-not-warm");
        ++waited;
        if(!driveNativeHandBody(leftTicket,leftInput,HandServoMode::Free))return fail("left-refresh");
        worldUpdate(world,1.f/60);
        const bool drove=driveNativeHandBody(ticket,input,HandServoMode::Free);
        const auto accepted=stageNativeGunIndex(ticket,kind,down);
        if(!drove||accepted!=GunIndexCommit::Ready){
            const auto* current=bodyLeases.find(ticket);
            log("Native private gun index post-step: drove=%d result=%u warm=%d revision=%llu step=%llu successful=%llu",drove,unsigned(accepted),current&&current->warmed,static_cast<unsigned long long>(current?current->revision:0),static_cast<unsigned long long>(handPhysicsSteps[1]),static_cast<unsigned long long>(successfulHandSteps[1]));
            return fail("post-step-not-ready");
        }
        if(!readNativeHandBody(ticket,hidden,local,warm)||!warm||std::memcmp(local,down?pressed:idle,sizeof(local))||
           !bodyLeases.find(ticket)||bodyLeases.find(ticket)->body!=body||field<void*>(reinterpret_cast<void*>(body),0x2b8)!=raw)return false;
        float observed[8]{};getMass(raw,&observed[0],&observed[1],&observed[2],&observed[3]);getCOM(raw,observed+4);
        for(unsigned i=0;i<8;++i)propertiesPreserved=propertiesPreserved&&std::isfinite(observed[i])&&std::fabs(observed[i]-properties[i])<1e-7f;
        propertiesPreserved=propertiesPreserved&&flagValue(reinterpret_cast<void*>(body))==flags;
        const auto* other=bodyLeases.find(leftTicket);
        leftPreserved=leftPreserved&&other&&other->body==leftBefore.body&&other->revision==leftBefore.revision&&other->warmed;
        ++ready;
    }
    // Park with fixed controller/skeletal values, then request only an authored
    // index change. It must intentionally wake this hand without global sleep
    // changes, and still wait for physical validation before accepting it.
    for(unsigned step=0;step<120;++step) {
        if(!driveNativeHandBody(ticket,input,HandServoMode::Free)||!driveNativeHandBody(leftTicket,leftInput,HandServoMode::Free))return fail("idle-drive");
        worldUpdate(world,1.f/60);
    }
    const int sleepingBefore=getSleep(raw),automaticBefore=getAutoSleep(raw);
    const bool parked=handAsleep[1]&&sleepingBefore==1&&automaticBefore==1;
    const bool waking=stageNativeGunIndex(ticket,kind,true)==GunIndexCommit::Waiting&&!handAsleep[1]&&getSleep(raw)==0&&getAutoSleep(raw)==0;
    log("Native private gun index native sleep: cycle=%u sleeping=%d automatic=%d woke=%d",cycle,sleepingBefore,automaticBefore,waking);
    if(!parked||!waking)return fail("idle-wake");
    worldUpdate(world,1.f/60);
    if(!driveNativeHandBody(ticket,input,HandServoMode::Free)||stageNativeGunIndex(ticket,kind,true)!=GunIndexCommit::Staged)return fail("idle-stage");
    worldUpdate(world,1.f/60);
    const bool idleAccepted=driveNativeHandBody(ticket,input,HandServoMode::Free)&&stageNativeGunIndex(ticket,kind,true)==GunIndexCommit::Ready;
    if(!idleAccepted||stageNativeGunIndex(ticket,kind,false)!=GunIndexCommit::Staged)return fail("idle-accept");
    worldUpdate(world,1.f/60);
    if(!driveNativeHandBody(ticket,input,HandServoMode::Free)||stageNativeGunIndex(ticket,kind,false)!=GunIndexCommit::Ready)return fail("idle-return");
    // Explicit private fault, after the native solver and before its guarded
    // snapshot. Collision is off for this update; no real game body is used.
    if(stageNativeGunIndex(ticket,kind,true)!=GunIndexCommit::Staged||!setNativeHandBodyContacts(ticket,false))return fail("fault-stage");
    privateGunIndexFaultTicket=ticket;
    worldUpdate(world,1.f/60);
    const auto faultStatus=stageNativeGunIndex(ticket,kind,true);
    const bool failedStepRejected=faultStatus==GunIndexCommit::Invalid&&successfulHandSteps[1]==0;
    log("Native private gun index fault boundary: cycle=%u result=%u warm=%d step=%llu successful=%llu target=%llu",cycle,unsigned(faultStatus),bodyLeases.find(ticket)&&bodyLeases.find(ticket)->warmed,static_cast<unsigned long long>(handPhysicsSteps[1]),static_cast<unsigned long long>(successfulHandSteps[1]),static_cast<unsigned long long>(targetTicks[1]));
    const bool droveAfterFault=failedStepRejected&&driveNativeHandBody(ticket,input,HandServoMode::Free);
    const bool collisionAfterFault=droveAfterFault&&setNativeHandBodyContacts(ticket,true);
    if(!failedStepRejected||!droveAfterFault||!collisionAfterFault)return fail("fault-rejection");
    worldUpdate(world,1.f/60);
    if(!driveNativeHandBody(ticket,input,HandServoMode::Free)||stageNativeGunIndex(ticket,kind,true)!=GunIndexCommit::Ready||
       stageNativeGunIndex(ticket,kind,false)!=GunIndexCommit::Staged)return fail("fault-recovery");
    worldUpdate(world,1.f/60);
    if(!driveNativeHandBody(ticket,input,HandServoMode::Free)||stageNativeGunIndex(ticket,kind,false)!=GunIndexCommit::Ready)return fail("fault-return");
    HandBodyState before;if(!handJoints[1].snapshot(before))return false;
    HandCollisionPose target;if(!handCollisionPose(fit,pressed,target))return false;
    unsigned index=0;while(index<19&&handJointDefinitions[1][index].finger!=1)++index;
    if(index==19)return false;
    const auto centre=multiply(before.pose,target.fingers[index]);
    Matrix place=identity();place.m[3]=centre.m[3];place.m[7]=centre.m[7];place.m[11]=centre.m[11];
    // Diagnostic placement only: no physics step occurs with the left hand
    // teleported. Test actual compound selection, then restore the original
    // matrix before native history/servo advances. This is not a reach test.
    HandCollisionPose leftCollision;if(!handCollisionPose(fit-1,leftLocal,leftCollision))return fail("left-collision");
    Matrix proximityPose=identity();
    proximityPose.m[3]=place.m[3]-leftCollision.palms[0].m[3];
    proximityPose.m[7]=place.m[7]-leftCollision.palms[0].m[7];
    proximityPose.m[11]=place.m[11]-leftCollision.palms[0].m[11];
    auto* leftBody=reinterpret_cast<void*>(leftBefore.body);
    if(!placePrivateShapeBody(leftBody,proximityPose))return fail("left-place");
    const bool leftBlocked=stageNativeGunIndex(ticket,kind,true)==GunIndexCommit::Blocked;
    if(!setNativeHandBodyContacts(leftTicket,false))return fail("left-disable");
    const bool disabledAllows=stageNativeGunIndex(ticket,kind,true)==GunIndexCommit::Staged;
    if(!placePrivateShapeBody(leftBody,leftRoot)||!setNativeHandBodyContacts(leftTicket,true)||
       !driveNativeHandBody(leftTicket,leftInput,HandServoMode::Free))return fail("left-restore");
    if(!leftBlocked||!disabledAllows)return fail("left-filter");
    worldUpdate(world,1.f/60);
    if(!driveNativeHandBody(ticket,input,HandServoMode::Free)||stageNativeGunIndex(ticket,kind,true)!=GunIndexCommit::Ready||
       stageNativeGunIndex(ticket,kind,false)!=GunIndexCommit::Staged)return fail("left-recovery");
    if(!driveNativeHandBody(leftTicket,leftInput,HandServoMode::Free))return fail("left-refresh-return");
    worldUpdate(world,1.f/60);
    if(!driveNativeHandBody(ticket,input,HandServoMode::Free)||stageNativeGunIndex(ticket,kind,false)!=GunIndexCommit::Ready)return fail("left-return-ready");
    const Vec3 size{.002f,.002f,.002f};
    auto* obstacleShape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,&place);
    if(!obstacleShape)return false;
    ProbeName name;auto* obstacle=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,obstacleShape,0.f);
    if(!obstacle){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,obstacleShape);return false;}
    const auto currentShape=field<void*>(reinterpret_cast<void*>(body),0x130);
    const auto revision=bodyLeases.find(ticket)->revision;
    const bool blocked=stageNativeGunIndex(ticket,kind,true)==GunIndexCommit::Blocked&&
        field<void*>(reinterpret_cast<void*>(body),0x130)==currentShape&&bodyLeases.find(ticket)->revision==revision&&
        !std::memcmp(appliedLocal[1],idle,sizeof(idle));
    reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,obstacle);
    const bool recovered=stageNativeGunIndex(ticket,kind,true)==GunIndexCommit::Staged;
    if(recovered){worldUpdate(world,1.f/60);if(!driveNativeHandBody(ticket,input,HandServoMode::Free))return false;}
    const bool accepted=recovered&&stageNativeGunIndex(ticket,kind,true)==GunIndexCommit::Ready;
    const bool jointStepped=handJoints[1].rowsSubmitted()>rowsBefore;
    if(!releaseNativeHandBody(ticket)||!releaseNativeHandBody(leftTicket))return false;
    const bool retired=stageNativeGunIndex(ticket,kind,true)==GunIndexCommit::Invalid;
    const bool balanced=field<uint64_t>(world,0x18)==shapes&&field<uint64_t>(world,0x28)==bodies;
    const bool passed=staged==4&&waited==4&&ready==4&&blocked&&accepted&&jointStepped&&retired&&balanced&&leftBlocked&&disabledAllows&&leftPreserved&&propertiesPreserved&&idleAccepted&&failedStepRejected;
    log("Native private gun index commit recovery: cycle=%u idleWake=%d failedStepRejected=%d recovered=1 passed=%d",cycle,idleAccepted,failedStepRejected,passed);
    log("Native private gun index commit competition: cycle=%u leftBlocked=%d disabledAllows=%d leftPreserved=%d massCOMFlags=%d passed=%d",cycle,leftBlocked,disabledAllows,leftPreserved,propertiesPreserved,passed);
    log("Native private gun index commit: cycle=%u kind=%u fit=%u staged=%u waited=%u ready=%u blocked=%d recovered=%d sameLease=1 jointStepped=%d retired=%d balanced=%d passed=%d",cycle,kind,fit,staged,waited,ready,blocked,accepted,jointStepped,retired,balanced,passed);
    return passed;
}
