// SPDX-License-Identifier: GPL-3.0-or-later
// Included after the native hand/held graph definitions. Engine references are
// resolved afresh for each call and never retained by RoundRecoveryGrip.
// Wrist distance from Henri's authored handle grip within which a grab (or a
// second hand's hand-over) adopts that grip (Alyx-style; 1134 headset report:
// shotgun grabs 13-14 cm from the grip were refused at the old 7 cm). The
// revolver is small, so its barrel and cylinder stay loose grips.
inline float weaponHandleReach(unsigned kind){return kind==1?.16f:.10f;}
struct RoundRecoveryDiagnostic {
    unsigned rejectionLine=0;
    uint64_t step=0;
    unsigned phase=0;
    float handError=-1,handAngle=-1,motorError=-1,motorAngle=-1;
    float relativeSpeed=-1,relativeOmega=-1;
    int exact=-1,margin=-1;
    bool aligned=false,asleep=false;
};
// An explicit private fixture temporarily points this at its own stack value.
// No pointer survives the synchronous native call; normal gameplay leaves it null.
static RoundRecoveryDiagnostic* roundRecoveryDiagnostic=nullptr;
bool nativeRecoveredRoundGripInput(uint64_t epoch,unsigned side,uint64_t hand) {
    if(side>=2||!epoch||!hand)return false;
    const auto& hold=gameplayHolds[side];const auto& binding=hold.roundRecovery.binding();
    return hold.body&&!hold.releasePending&&!hold.inventoryOrigin&&hold.epoch==epoch&&
        hold.hand==hand&&binding.hand==hand&&binding.body==hold.body&&
        binding.owner==hold.semantic.entityID&&hold.roundRecovery.phase()!=RoundRecoveryPhase::Empty;
}
// One fresh alignment after the recorded competing pump hand has physically
// cleared the shotgun. The original caught handle remains owned by this press.
static bool caughtPumpNowClear(GameplayHold& hold,unsigned side){
    struct CatchTiming587 {
        uint64_t start=0;
        explicit CatchTiming587(bool enabled):start(enabled?GetTickCount64():0){}
        ~CatchTiming587(){
            static unsigned reports=0;
            if(start&&reports<16){
                const auto elapsed=GetTickCount64()-start;
                if(elapsed>=10){++reports;log("Shotgun catch timing587: milliseconds=%llu",static_cast<unsigned long long>(elapsed));}
            }
        }
    } timing587(privatePhysicalRoundSourceFrame());
    if(!hold.caughtShotgunHandle||!hold.withdrawnPumpHand||!hold.weaponHandleEligible||
       hold.releasePending||hold.weaponRecovery.phase()!=RoundRecoveryPhase::Empty)return false;
    const auto other=1-side;
    // The same accepted grip may wait behind a physical obstacle for longer
    // than four seconds. Its recorded peer identity, not a timer, determines
    // whether clearing that peer can resume this pending authored handoff.
    // Opening the departing hand can replace its physical lease. Keep the
    // accepted stock grip pending and check the current hand in this world.
    // Clearing the recorded lease here made every later retry fail above.
    if(!handRequests[other].tracked||handRequests[other].retainedSafe||gameplayHolds[other].body)return false;
    const auto* pumpHand=bodyLeases.find(bodyLeases.at(other));
    auto* world=reinterpret_cast<void*>(hold.world);
    if(!pumpHand||!pumpHand->warmed||pumpHand->world!=hold.world||pumpHand->epoch!=hold.epoch||
       !worldContains(world,0x20,pumpHand->body))return false;
    const auto* gun=slideGun(world,hold.semantic.entityID);
    if(!gun)return false;
    static const auto aabb=procedure<void (*)(const void*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetAABB");
    if(!aabb)return false;
    void* raw=field<void*>(reinterpret_cast<void*>(pumpHand->body),0x2b8);
    if(!raw)return false;
    float lo[4],hi[4],woodLo[4],woodHi[4];aabb(raw,lo,hi);aabb(gun->bodies[3].raw,woodLo,woodHi);
    for(unsigned i=0;i<3;++i){
        if(!(std::isfinite(lo[i])&&std::isfinite(hi[i])&&std::isfinite(woodLo[i])&&std::isfinite(woodHi[i])&&
             lo[i]<=hi[i]&&woodLo[i]<=woodHi[i]))return false;
    }
    bool clear=false;
    for(unsigned i=0;i<3;++i)if(hi[i]+.002f<woodLo[i]||woodHi[i]+.002f<lo[i])clear=true;
    if(!clear){
        auto* handShape=field<void*>(reinterpret_cast<void*>(pumpHand->body),0x130);
        auto* woodShape=gun->bodies[3].shape;
        if(!handShape||!woodShape)return false;
        float handPose[16],woodPose[16];getBodyMatrix(raw,handPose);getBodyMatrix(gun->bodies[3].raw,woodPose);
        // Newton's whole compound-pair query was measured at94ms here. This
        // predicate only needs the first positive-depth contact, not a full
        // compound manifold. Use the same owned leaf instances and their
        // conservative world bounds as pump withdrawal; retain no references.
        std::vector<const void*> handLeaves,woodLeaves;
        if(!slideLeaves(handShape,world,handLeaves)||!slideLeaves(woodShape,world,woodLeaves))return false;
        Matrix handMatrix,woodMatrix;
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){
            handMatrix.m[4*r+c]=handPose[4*c+r];woodMatrix.m[4*r+c]=woodPose[4*c+r];
        }
        std::vector<SolidBounds> woodBounds;woodBounds.reserve(woodLeaves.size());
        for(const auto* leaf:woodLeaves){
            const auto box=convexQueryBounds(support,leaf,woodMatrix);
            if(!box.valid)return false;
            woodBounds.push_back(box);
        }
        float depth=0.f;clear=true;
        for(const auto* leaf:handLeaves){
            const auto box=convexQueryBounds(support,leaf,handMatrix);
            if(!box.valid)return false;
            for(size_t i=0;i<woodLeaves.size();++i){
                if(solidBoundsGap(box,woodBounds[i])>.0001f)continue;
                depth=slideDepth(world,leaf,handPose,woodLeaves[i],woodPose);
                if(depth!=0.f){clear=false;break;}
            }
            if(!clear)break;
        }
        if(privatePhysicalRoundSourceFrame()){
            static unsigned rows=0;
            if(rows++<12||clear)log("Shotgun catch clearance: boxesOverlap=1 depth=%g clear=%d",depth,clear);
        }
    }
    if(clear){
        hold.withdrawnPumpHand=0;
        if(privatePhysicalRoundSourceFrame())log("Shotgun catch: released pump hand clear, retrying held stock once");
        return true;
    }
    return false;
}
static int stageNativeAuthoredHeldGripImpl(uint64_t epoch,unsigned side,uint64_t hand,
    uint64_t bodyTicket,const EntityIdentity& ownerID,unsigned kind,bool weapon,bool support=false) {
    const auto reject282=[&](unsigned line){
        if(roundRecoveryDiagnostic)roundRecoveryDiagnostic->rejectionLine=line;
        if(privateInputTiming143()&&side<2&&gameplayHolds[side].weaponRecovery.phase()==RoundRecoveryPhase::Ready){
            static unsigned reports680=0;
            if(reports680++<8){
                const auto input680=gripEdges[side].observe();
                log("Ready grip rejection680: side=%u line=%u now=%llu sample=%llu target=%llu step=%llu pressed=%d input=%llu press=%lld consumed=%lld",
                    side,line,(unsigned long long)GetTickCount64(),(unsigned long long)input680.sampleTime,
                    (unsigned long long)targetTicks[side],(unsigned long long)handPhysicsSteps[side],input680.pressed,
                    (unsigned long long)input680.generation,(long long)input680.press,(long long)input680.consumed);
            }
        }
        static unsigned reports=0;
        if(weapon&&weaponContactTrace246()&&log&&reports++<24)
            log("Weapon pose282: reject side=%u line=%u",side,line);
        return -1;
    };
    if(side>=2||kind>=2||physicsDepth||destructionDepth||grabIntent.busy()||
       grabOwnerPreparation.reservation||!scriptExecutionScope())return reject282(__LINE__);
    const auto* state=scriptLifecycle();auto& hold=gameplayHolds[side];
    if(weapon&&kind==1&&hold.body&&privatePhysicalRoundSourceFrame()){
        static unsigned rows=0;static uint64_t previous[2]{};
        const uint64_t flags=(hold.caughtShotgunHandle?1ull:0ull)|(hold.weaponGripRejected?2ull:0ull)|
            (hold.withdrawnPumpHand?4ull:0ull)|(hold.weaponHandleEligible?8ull:0ull)|
            (uint64_t(hold.weaponRecovery.phase())<<4)|(hold.releasePending?256ull:0ull);
        if(rows<24&&previous[side]!=flags){
            previous[side]=flags;++rows;
            log("Shotgun grip lifecycle: side=%u flags=%llu body=%llu pumpHand=%llu age=%llu",side,
                (unsigned long long)flags,(unsigned long long)hold.body,(unsigned long long)hold.withdrawnPumpHand,
                (unsigned long long)(hold.withdrawnPumpHand?GetTickCount64()-hold.withdrawnPumpSince:0));
        }
    }
    if(weapon&&state&&state->epoch==epoch){
        const bool paused=reinterpret_cast<uint8_t (*)()>(imageBase+bvr::retail::get_game_paused)()!=0;
        observeNativeWeaponPause(epoch,paused);
        if(paused)return 0;
    }
    const auto* lease=bodyLeases.find(hand);const auto* body=heldBodies.find(bodyTicket);
    if(!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||
       !lease||lease->epoch!=epoch||bodyLeases.at(side)!=hand||!body||body->epoch!=epoch||
       hold.hand!=hand||hold.body!=bodyTicket||hold.semantic.entityID!=ownerID||hold.inventoryOrigin||
       hold.releasePending||hold.world!=lease->world||body->world!=hold.world||
       !liveGameplayOwner(hold)||!targetTicks[side]||
       !handRequests[side].tracked||handRequests[side].retainedSafe)return reject282(__LINE__);
    const auto checkTime=GetTickCount64();
    if(checkTime-targetTicks[side]>100||!gripEdges[side].holding(hand,hold.inputEpoch,hold.press,checkTime)){
        // Presentation does not own release of an already committed grip.
        // Expensive native work can age an input sample after its owner update.
        // Wait without changing pose/motor or authorizing fire/acquisition;
        // the authoritative input/tracking lifecycle handles actual release.
        if(weapon && hold.weaponRecovery.phase()==RoundRecoveryPhase::Ready &&
           nativeRegisteredWeaponGrip(epoch,side,hand,ownerID,kind,support))return 0;
        // An already authorized primary grip can still be aligning when a
        // processing gap occurs. Retain it without observing old input. The
        // owner must later prove a fresh same-press sample and successful step.
        if(weapon&&!support&&hold.weaponRecovery.phase()==RoundRecoveryPhase::Aligning&&
           gripEdges[side].staleOwned(hand,hold.inputEpoch,hold.press,checkTime)&&
           nativeRegisteredWeaponGrip(epoch,side,hand,ownerID,kind,false))return 0;
        // Match stepGameplayHeld's existing stale-owned retention. This grants
        // no alignment, input edge or insertion; release/tracking/lifetime stay
        // under the normal owner. A stale sample alone is not a grip release.
        if(!weapon&&gripEdges[side].staleOwned(hand,hold.inputEpoch,hold.press,checkTime))return 0;
        return reject282(__LINE__);
    }
    void* world=reinterpret_cast<void*>(hold.world);
    void* wrapper=reinterpret_cast<void*>(body->wrapper);
    void* owner=reinterpret_cast<void*>(hold.semantic.owner);
    if(field<uintptr_t>(wrapper,0x2b8)!=body->raw||body->owner!=hold.semantic.owner)return reject282(__LINE__);
    // 1078 headset #6 remainder (SOMA same-body hand-over-hand transfer): the
    // other hand carries this gun loosely (no authored grip: barrel, cylinder or
    // frame) and this second hand closes on the grip. When this wrist is within
    // the same 7 cm of Henri's authored handle grip as a first grab, the loose
    // carry is released (through the normal pending-release step, outside
    // physics); this hand then holds the gun alone, becomes its carrier hand
    // and adopts the authored grip by the rule below on its following steps.
    // A peer that already holds the grip, is aligning, or is a support grip is
    // never displaced. 2026-11-10 (1121): this check ran after the weapon-grip
    // registration below, which a second hand's added grip never has, so the
    // hand-over was unreachable (world:Gun:0:handover; rejected at that check).
    // The live same-body hold, peer and role conditions here are sufficient.
    if(weapon&&!support&&body){
        auto& peer=gameplayHolds[1-side];const auto* peerGrip=heldGrips.at(1-side);
        if(peerGrip&&peer.body==bodyTicket&&peer.epoch==epoch&&peer.world==hold.world&&!peer.releasePending&&
           !peer.weaponSupport&&peer.weaponRecovery.phase()==RoundRecoveryPhase::Empty&&
           heldGrips.role(side,{bodyTicket,epoch,hold.world,hold.semantic.owner},HeldPairRelation::Connected)==HeldDriveRole::Passive){
            HandBodyState physical;float values[16]{};Matrix object,authoredHandToBody;
            if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose))return 0;
            getBodyMatrix(reinterpret_cast<void*>(body->raw),values);
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
            if(!rigidMatrix(object)||!weaponItemSocketForHand(kind,side,authoredHandToBody))return 0;
            const auto wanted=multiply(object,inverseRigid(authoredHandToBody));
            const auto gap=subtract(heldPosition(physical.pose),heldPosition(wanted));
            const float reach=weaponHandleReach(kind);   // Alyx-style, per gun (1134 headset report)
            if(dot(gap,gap)>reach*reach){              // a second hand elsewhere stays a passive helper
                if(log){static unsigned declined=0;
                    if(declined++<8)log("Gun hand-over declined: side=%u kind=%u wrist %.3f m from the grip (limit %.2f)",
                        side,kind,std::sqrt(dot(gap,gap)),reach);}
                return 0;
            }
            peer.releasePending=true;
            if(log){static unsigned reports=0;
                if(reports++<16)log("Gun hand-over: side=%u takes kind=%u from loose side=%u (wrist %.3f m from the grip)",
                    side,kind,1-side,std::sqrt(dot(gap,gap)));}
            return 0;
        }
    }
    if(weapon) {
        if(!nativeRegisteredWeaponGrip(epoch,side,hand,ownerID,kind,support)||
           hold.roundRecovery.phase()!=RoundRecoveryPhase::Empty)return reject282(__LINE__);
        if(hold.weaponGripRejected){
            if(kind!=1||support||!caughtPumpNowClear(hold,side))return reject282(__LINE__);
            hold.weaponGripRejected=false;
        }
    }else {
        int profile=-1;
        if(hold.weaponRecovery.phase()!=RoundRecoveryPhase::Empty||
           inspectNativeRoundShape(epoch,world,wrapper,owner,false,&profile)!=7||profile!=int(kind*2))return reject282(__LINE__);
    }
    HeldGraph graph;
    if(!captureNativeHeldGraph(world,wrapper,owner,graph)||graph.staticAnchors||
       (weapon?(graph.count!=(kind==0?6u:9u)||graph.joints!=(kind==0?5u:8u)):(graph.count!=1||graph.joints))||
       (!support&&heldGrips.role(side,{bodyTicket,epoch,hold.world,hold.semantic.owner},HeldPairRelation::Connected)!=HeldDriveRole::Full))return reject282(__LINE__);
    // A completed authored grip remains valid when a support hand joins.
    // Do not begin/reconfigure an alignment while that hand constrains the
    // same body, but also do not retire a ready primary merely for two-handing.
    if(const auto* peer=heldGrips.at(1-side))if(!support&&peer->body==bodyTicket&&
        !(weapon&&hold.weaponRecovery.phase()==RoundRecoveryPhase::Ready))return reject282(__LINE__);
    const RoundRecoveryIdentity binding{epoch,hold.world,hand,bodyTicket,hold.inputEpoch,hold.press,ownerID,kind};
    HandBodyState physical;Matrix object;float values[16]{};
    if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose))return reject282(__LINE__);
    getBodyMatrix(reinterpret_cast<void*>(body->raw),values);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    if(!rigidMatrix(object))return reject282(__LINE__);
    auto& recovery=weapon?hold.weaponRecovery:hold.roundRecovery;const auto now=GetTickCount64();
    const auto tool=support?HandTool::RevolverSupport:static_cast<HandTool>(kind+(weapon?1:3));
    Matrix authored[19];
    if(!toolHandPose(side,tool,authored))return reject282(__LINE__);
    if(recovery.phase()==RoundRecoveryPhase::Empty) {
        if(weapon&&!support){
            // Acquisition already proved a genuine contact. Classify that
            // fixed contact in the physical frame's model-rest space, once
            // per grip. Barrel/cylinder grips keep their arbitrary anchor.
            // This is eligibility geometry, never a collision exclusion.
            if(!hold.weaponHandleChecked){
                hold.weaponHandleChecked=true;hold.weaponHandleEligible=false;
                hold.weaponHandleEligible=onWeaponHandle(kind,hold.localPoint);
                // 1078 headset defect #6: the first manifold point of a palm
                // wrapped round the grip is often on the frame or trigger
                // guard, so a genuine handle grip stayed a loose carry. Also
                // accept the grip when the physical wrist is within 7 cm of
                // the authored handle-grip wrist position (either orientation;
                // the adoption below aligns it). Barrel, cylinder and frame-top
                // grips sit well outside that and keep their arbitrary anchor.
                Matrix authoredHandToBody;
                if(!hold.weaponHandleEligible&&weaponItemSocketForHand(kind,side,authoredHandToBody)){
                    const auto wanted=multiply(object,inverseRigid(authoredHandToBody));
                    const auto gap=subtract(heldPosition(physical.pose),heldPosition(wanted));
                    hold.weaponHandleEligible=dot(gap,gap)<=weaponHandleReach(kind)*weaponHandleReach(kind);
                }
                // R15 (1173 headset: "grabbing the revolver/shotgun on the
                // ground STILL doesn't use the authored grip"): reaching down
                // to a gun on the floor, the first manifold point is often the
                // frame or trigger guard and the wrist comes from above, far
                // from Henri's wrist, although the palm is wrapped round the
                // grip. The brief: the authored grip applies once the hand
                // grips any part of the handle. Also accept the physical palm
                // centre within 4 cm of the handle surface (same model space).
                if(!hold.weaponHandleEligible){
                    Vec3 palm;
                    if(readNativeHandPoint(epoch,side,-1,palm))
                        hold.weaponHandleEligible=onWeaponHandle(kind,transform(inverseRigid(object),palm),.04);
                }
                // R12 #12: a gun the player already held and released in this
                // world session snaps into Henri's grip wherever it is grabbed.
                if(!hold.weaponHandleEligible&&releasedWeaponGrip(epoch,ownerID))hold.weaponHandleEligible=true;
                // R16 user decision (2026-11-11, supersedes the brief's free
                // initial grab): a gun grabbed anywhere, on the ground or at its
                // first retrieval, always takes Henri's authored grip in the
                // grabbing hand. Support (revolver) and fore-end (pump) grips of
                // the second hand are separate holds and never reach this point.
                // The checks above stay as diagnostics (Gun handle299 trace).
                hold.weaponHandleEligible=true;
                if(weaponContactTrace246()&&log){static unsigned reports299=0;
                    if(reports299++<8)log("Gun handle299: side=%u kind=%u local=(%.9g,%.9g,%.9g) eligible=%d",
                        side,kind,hold.localPoint.x,hold.localPoint.y,hold.localPoint.z,hold.weaponHandleEligible);}
            }
            if(!hold.weaponHandleEligible)return 0;
        }
        NativeHandPressIdentity press;
        Matrix modelFromHand,fingers[19],modelFromBody=identity();
        if(!lease->warmed||!readNativeHandPressIdentity(hand,press)){
            // A resumed hold can have its original consumed press again
            // before a fresh hand step has completed. Wait for that step.
            // The hold still owns release and the helper grants no new grab.
            if(!weapon&&(gripEdges[side].consumed(hand,hold.inputEpoch,hold.press,now)||
                         gripEdges[side].staleOwned(hand,hold.inputEpoch,hold.press,now)))return 0;
            return reject282(__LINE__);
        }
        if(!press.consumed||press.press!=hold.press||press.inputGeneration!=hold.inputEpoch)return reject282(__LINE__);
        Matrix handToBody;
        if(support) {
            if(!authoredSupportPoseForHand180(0,0,side,handToBody,fingers))return reject282(__LINE__);
            const auto wanted=multiply(object,inverseRigid(handToBody));
            const auto distance=subtract(heldPosition(physical.pose),heldPosition(wanted));
            const auto angle=worldRotationVector(physical.pose,wanted);
            // Existing native contact authorized this grip. Only a nearby
            // support wrist may adopt; arbitrary barrel grips remain arbitrary.
            // Alyx-style two-handing (1134 headset report): 12 cm and ~92 deg.
            // R24: a zone support grip (any orientation) always adopts Henri's pose.
            if(dot(distance,distance)>.12f*.12f||(!hold.supportZone&&dot(angle,angle)>1.6f*1.6f))return 0;
        }else if(weapon) {
            // Carrier frame is the native model origin in metres; there is no
            // ammunition COM translation and no controller-space double offset.
            if(!weaponItemSocketForHand(kind,side,handToBody))return reject282(__LINE__);
        }else {
            if(!reloadGripForHand(kind,side,modelFromHand,fingers))return reject282(__LINE__);
            const auto& profileData=authoredAmmunition::profiles[kind*2];
            modelFromBody.m[3]=profileData.center[0];modelFromBody.m[7]=profileData.center[1];
            modelFromBody.m[11]=profileData.center[2];
            handToBody=multiply(modelFromHand,modelFromBody);
        }
        if(!recovery.begin(binding,now,hold.anchor,handRequests[side].target,physical.pose,handToBody)){
            // R24 r24ab: the zone support grip was refused here on every step.
            static unsigned reports=0;
            if(log&&reports++<12){
                const Matrix desired=multiply(physical.pose,handToBody);Matrix previousHand;
                const bool current=hold.anchor.currentHand(binding.epoch,binding.body,desired,previousHand);
                log("Recovery begin refused: side=%u support=%d phase=%u ids=%d tracked=%d physical=%d handToBody=%d desired=%d anchorCurrent=%d",
                    side,support,static_cast<unsigned>(recovery.phase()),
                    binding.epoch&&binding.world&&binding.hand&&binding.body&&binding.input&&binding.press>0&&!binding.owner.isInvalid()&&binding.kind<2,
                    rigidMatrix(handRequests[side].target),rigidMatrix(physical.pose),rigidMatrix(handToBody),rigidMatrix(desired),current);
            }
            return reject282(__LINE__);
        }
        hold.weaponSupport=support;
        // Only the motor's target frame changes. A Passive support grip does
        // not drive the gun; its hand servo aligns to the actual gun frame.
        // The actual body matrix,
        // original hand/contact press and native held flags remain untouched.
        hold.anchor=recovery.target();hold.servo.resetDerivative();return 0;
    }
    if(!(recovery.binding()==binding))return reject282(__LINE__);
    if(auto* trace=roundRecoveryDiagnostic) {
        trace->step=handPhysicsSteps[side];trace->phase=static_cast<unsigned>(recovery.phase());
        trace->asleep=handAsleep[side];
        const Matrix desired=multiply(physical.pose,recovery.handToBody());
        const auto position=subtract(heldPosition(object),heldPosition(desired));
        const auto rotation=worldRotationVector(object,desired);
        trace->handError=heldLength(position);trace->handAngle=heldLength(rotation);
        const bool contact=handJoints[side].hasContact()||recoveryHold[side]!=0||recovery.physicalTarget();
        Matrix motor;Vec3 point;
        if(hold.anchor.target(epoch,bodyTicket,contact?physical.pose:handRequests[side].target,
            contact?HeldTargetSource::PhysicalContact:HeldTargetSource::Tracked,motor,point)) {
            trace->motorError=heldLength(subtract(heldPosition(object),heldPosition(motor)));
            trace->motorAngle=heldLength(worldRotationVector(object,motor));
        }
    }
    if(recovery.phase()==RoundRecoveryPhase::Ready) {
        if(weapon&&!support){
            // Trigger articulation owns subsequent shape revisions. Re-entering
            // the grip presenter must not restore idle fingers or cancel it.
            if(!lease->warmed)return authoredHeldWarmStep(side,*lease,handPhysicsSteps[side]+1)?0:-1;
            Matrix pressed[19];
            if(!gunIndexPoseForHand(kind,true,side,pressed))return reject282(__LINE__);
            return !std::memcmp(appliedLocal[side],authored,sizeof(authored))||
                !std::memcmp(appliedLocal[side],pressed,sizeof(pressed))||
                intermediateShotgunIndex(kind,side,appliedLocal[side])?2:-1;
        }
        if(!weapon&&kind==1&&hold.shellPush.poseRevision&&hold.shellPush.poseRevision==lease->revision)
            return lease->warmed?2:0;
        return lease->warmed&&!std::memcmp(appliedLocal[side],authored,sizeof(authored))?2:-1;
    }
    if(!recovery.live(binding,now,true)){
        const auto freshStep=handPhysicsSteps[side];
        if(weapon){if(!resumePrimaryWeaponAlignment946(side,now))return reject282(__LINE__);}
        else if(!lease->warmed||successfulHandSteps[side]!=freshStep||
                !recovery.resumeObservation(binding,now,freshStep,true))return reject282(__LINE__);
    }
    if(!lease->warmed)return 0;
    const auto step=handPhysicsSteps[side];
    if(!worldContains(world,0x20,lease->body))return reject282(__LINE__);
    void* handWrapperForMotion=reinterpret_cast<void*>(lease->body);
    void* handRawForMotion=field<void*>(handWrapperForMotion,0x2b8);
    if(!handRawForMotion||bodyData(handRawForMotion)!=handWrapperForMotion)return reject282(__LINE__);
    const auto motionModule=GetModuleHandleW(L"Newton.dll");
    const auto motionCOM=procedure<void (*)(const void*,float*)>(motionModule,"NewtonBodyGetCentreOfMass");
    const auto motionVelocity=procedure<void (*)(const void*,float*)>(motionModule,"NewtonBodyGetVelocity");
    const auto motionOmega=procedure<void (*)(const void*,float*)>(motionModule,"NewtonBodyGetOmega");
    if(!motionCOM||!motionVelocity||!motionOmega)return reject282(__LINE__);
    float handCOM[4]{},bodyCOM[4]{},bodyVelocity[4]{},bodyOmega[4]{};
    void* roundRawForMotion=reinterpret_cast<void*>(body->raw);
    motionCOM(handRawForMotion,handCOM);motionCOM(roundRawForMotion,bodyCOM);
    motionVelocity(roundRawForMotion,bodyVelocity);motionOmega(roundRawForMotion,bodyOmega);
    const RoundRecoveryMotion motion{
        transform(physical.pose,{handCOM[0],handCOM[1],handCOM[2]}),
        transform(object,{bodyCOM[0],bodyCOM[1],bodyCOM[2]}),physical.velocity,
        {bodyVelocity[0],bodyVelocity[1],bodyVelocity[2]},physical.omega,{bodyOmega[0],bodyOmega[1],bodyOmega[2]}};
    if(roundRecoveryDiagnostic) {
        Vec3 linear,angular;
        if(roundRecoveryRelativeMotion(motion,linear,angular)) {
            roundRecoveryDiagnostic->relativeSpeed=heldLength(linear);
            roundRecoveryDiagnostic->relativeOmega=heldLength(angular);
        }
    }
    if(!step||successfulHandSteps[side]!=step||
       !recovery.observe(binding,now,step,true,physical.pose,object,motion,
           weapon&&kind==1&&hold.caughtShotgunHandle,!weapon))return reject282(__LINE__);
    if(roundRecoveryDiagnostic)roundRecoveryDiagnostic->aligned=recovery.aligned();
    // R29 diagnostic (bounded): a loose round still aligning, and why.
    if(!weapon&&recovery.phase()==RoundRecoveryPhase::Aligning&&!recovery.aligned()){
        static unsigned reports=0;static uint64_t last=0;
        if(reports<24&&now-last>=1000&&now-recovery.startedAt()>=1000){
            ++reports;last=now;Vec3 linear,angular;roundRecoveryRelativeMotion(motion,linear,angular);
            log("Loose round aligning: side=%u kind=%u distanceMm=%.1f rotation=%.3f relSpeed=%.3f relOmega=%.3f ms=%llu",
                side,kind,recovery.lastDistance()*1000.f,recovery.lastRotation(),heldLength(linear),heldLength(angular),
                static_cast<unsigned long long>(now-recovery.startedAt()));
        }
    }
    if(recovery.phase()==RoundRecoveryPhase::Staged) {
        if(std::memcmp(appliedLocal[side],authored,sizeof(authored)))return reject282(__LINE__);
        return recovery.warmed(hand,lease->revision,step,true)?2:0;
    }
    if(!recovery.aligned())return 0;
    const unsigned fit=appliedFits[side];
    if(fit>=4||fit%2!=side||
       lease->revision==UINT64_MAX||!finite(physical.velocity)||!finite(physical.omega))return reject282(__LINE__);
    if(weapon)for(unsigned member=0;member<graph.count;++member){
        const auto* owned=heldBodies.findWrapper(graph.dynamic[member]);
        if(!owned||owned->epoch!=epoch||owned->world!=hold.world||owned->owner!=hold.semantic.owner||
           !(heldFlags.users(owned->ticket,HeldGravity)&(1u<<side)))return reject282(__LINE__);
    }
    const auto queryStart262=GetTickCount64();
    if(!cacheHandCandidate(epoch,hand,fit,world,authored))return reject282(__LINE__);
    const auto candidate=candidates[side];
    auto exact=queryNativeHandShapeInternal(epoch,world,candidate.shape,physical.pose,side,weapon?0:body->wrapper,weapon?&graph:nullptr);
    auto margin=exact==ShapeQuery::Clear?
        queryNativeHandShapeInternal(epoch,world,candidate.margin,physical.pose,side,weapon?0:body->wrapper,weapon?&graph:nullptr):exact;
    // R37 debug 2a item 5 (row 19; r37u3e tr-pumpejectfloor runs 2 and 3: "Loose round aligning ...
    // aligned=1 exact=2 margin=2" for 2 s, i.e. relation met but Henri's pinch shape at the hand's
    // pose HITS: the hand of a standing player pressing on the floor rests on it, and the closed
    // pinch reaches a few mm below the shell into the floor, so the pinch never staged and the
    // player's grip took nothing). For a LOOSE round only: when the pinch hits at the hand's pose
    // but is clear (exact and margin) 15 mm higher, the obstacle is the surface the round lies on;
    // the pinch stages (the hand body then rests on that surface by contact, as any hand on a floor).
    // A pinch blocked sideways (a wall, a corner, another body above) still waits as before.
    if(!weapon&&(exact==ShapeQuery::Hit||margin==ShapeQuery::Hit)&&exact!=ShapeQuery::Invalid&&margin!=ShapeQuery::Invalid){
        Matrix raised=physical.pose;raised.m[7]+=.015f;
        const auto raisedExact=queryNativeHandShapeInternal(epoch,world,candidate.shape,raised,side,body->wrapper,nullptr);
        const auto raisedMargin=raisedExact==ShapeQuery::Clear?
            queryNativeHandShapeInternal(epoch,world,candidate.margin,raised,side,body->wrapper,nullptr):raisedExact;
        if(raisedExact==ShapeQuery::Clear&&raisedMargin==ShapeQuery::Clear){
            static unsigned reports=0;
            if(log&&reports<32){++reports;log("Loose round pinch on a surface: side=%u kind=%u pinch hits at the hand, clear 15 mm above; staged",side,kind);}
            exact=margin=ShapeQuery::Clear;
        }
    }
    if(weapon&&weaponContactTrace246()){static unsigned reports262=0;if(reports262++<12)
        log("Gun hand query262: side=%u milliseconds=%llu exact=%u margin=%u",side,
            static_cast<unsigned long long>(GetTickCount64()-queryStart262),unsigned(exact),unsigned(margin));}
    if(roundRecoveryDiagnostic){roundRecoveryDiagnostic->exact=static_cast<int>(exact);roundRecoveryDiagnostic->margin=static_cast<int>(margin);}
    if(exact==ShapeQuery::Invalid||margin==ShapeQuery::Invalid)return reject282(__LINE__);
    if(exact!=ShapeQuery::Clear||margin!=ShapeQuery::Clear)return 0;
    if(handAsleep[side]) {
        handIdle[side].reset();targetHistory[side].reset();
        reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_auto_sleep)(reinterpret_cast<void*>(lease->body),false);
        handAsleep[side]=false;return 0;
    }
    if(!worldContains(world,0x20,lease->body))return reject282(__LINE__);
    void* handWrapperBody=reinterpret_cast<void*>(lease->body);
    if(field<uintptr_t>(handWrapperBody,0)!=imageBase+bvr::retail::physics_body_vtable||
       field<void*>(handWrapperBody,0x128)!=world||
       field<uintptr_t>(reinterpret_cast<void*>(field<uintptr_t>(handWrapperBody,0)),0x88)!=imageBase+bvr::retail::physics_body_set_shape)return reject282(__LINE__);
    void* raw=field<void*>(handWrapperBody,0x2b8);
    if(!raw||bodyData(raw)!=handWrapperBody)return reject282(__LINE__);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto setMass=procedure<void (*)(const void*,float,float,float,float)>(module,"NewtonBodySetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    const auto setCOM=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetCentreOfMass");
    if(!getMass||!setMass||!getCOM||!setCOM)return reject282(__LINE__);
    float mass=0,inertia[3]{},center[4]{};
    getMass(raw,&mass,&inertia[0],&inertia[1],&inertia[2]);getCOM(raw,center);
    if(!std::isfinite(mass)||mass<=0)return reject282(__LINE__);
    for(unsigned a=0;a<3;++a)if(!std::isfinite(center[a])||!std::isfinite(inertia[a])||inertia[a]<=0)return reject282(__LINE__);
    Vec3 extent;
    void* rollback=createNativeHandShape(epoch,fit,world,appliedLocal[side],extent);
    if(!rollback)return reject282(__LINE__);
    // Native SetShape destroys the previous shape. Consume the independently
    // owned candidate now, retaining a separate rollback clone until verified.
    candidates[side].shape=nullptr;discardCandidate(side);
    const auto assign=reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_body_set_shape);
    frontNativeShapeTree(world,field<void*>(handWrapperBody,0x130));assign(handWrapperBody,candidate.shape);setCOM(raw,center);setMass(raw,mass,inertia[0],inertia[1],inertia[2]);
    HandBodyState after;
    const bool retained=handJoints[side].snapshot(after)&&!std::memcmp(&physical,&after,sizeof(physical))&&
        field<void*>(handWrapperBody,0x2b8)==raw&&field<void*>(handWrapperBody,0x130)==candidate.shape&&
        field<int>(candidate.shape,0x64)==1;
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    if(!retained) {
        if(weapon&&weaponContactTrace246()){static unsigned reports260=0;if(reports260++<4){
            log("Gun hand pose260: rollback side=%u raw=%d shape=%d refs=%d poseSame=%d velocitySame=%d omegaSame=%d",
                side,field<void*>(handWrapperBody,0x2b8)==raw,field<void*>(handWrapperBody,0x130)==candidate.shape,
                field<int>(candidate.shape,0x64),!std::memcmp(&physical.pose,&after.pose,sizeof(Matrix)),
                !std::memcmp(&physical.velocity,&after.velocity,sizeof(Vec3)),!std::memcmp(&physical.omega,&after.omega,sizeof(Vec3)));
            for(unsigned i=0;i<16;++i)if(physical.pose.m[i]!=after.pose.m[i])
                log("Gun hand pose260: matrix[%u] before=%.9g after=%.9g",i,physical.pose.m[i],after.pose.m[i]);
        }}
        frontNativeShapeTree(world,field<void*>(handWrapperBody,0x130));assign(handWrapperBody,rollback);setCOM(raw,center);setMass(raw,mass,inertia[0],inertia[1],inertia[2]);
        bodyLeases.restartWarmup(hand);successfulHandSteps[side]=0;traceTargetClear261(side,__LINE__);targetTicks[side]=0;
        handJoints[side].park();return reject282(__LINE__);
    }
    frontNativeShapeTree(world,rollback);destroy(world,rollback);discardFingerQueries(side);
    std::memcpy(appliedLocal[side],authored,sizeof(authored));
    if(!bodyLeases.restartWarmup(hand)||!recovery.staged(lease->revision,step))return reject282(__LINE__);
    hold.inventoryTool=tool;
    hold.acquisitionTool=HandTool::Free;
    successfulHandSteps[side]=0;contactVisual[side].reset();
    invalidateContacts(field<void*>(world,0x240));
    // Do not reset either grip ledger: this is the SAME hand and the SAME
    // consumed native world acquisition, not inventory-source continuity.
    return 1;
}
int stageNativeRecoveredRoundGrip(uint64_t epoch,unsigned side,uint64_t hand,
    uint64_t bodyTicket,const EntityIdentity& ownerID,unsigned kind) {
    // Explicit source-session diagnostics observe the REAL presenter/hold path.
    // Existing native component fixtures keep their own stack diagnostic. No
    // pointer escapes this call and no diagnostic changes an acceptance result.
    const bool observe=!roundRecoveryDiagnostic&&privatePhysicalRoundSourcePresentation();
    RoundRecoveryDiagnostic trace;
    auto* previous=roundRecoveryDiagnostic;
    // R37 U3 row 19: the stack observation is always taken for the production log below.
    const bool production=!roundRecoveryDiagnostic;
    const unsigned phaseBefore=side<2?static_cast<unsigned>(gameplayHolds[side].roundRecovery.phase()):0;
    if(observe||production)roundRecoveryDiagnostic=&trace;
    const int result=stageNativeAuthoredHeldGripImpl(epoch,side,hand,bodyTicket,ownerID,kind,false);
    roundRecoveryDiagnostic=previous;
    if(production&&side<2&&log){
        // Bounded production record of a loose round/shell pickup (1421: floor shells never
        // reached Henri's pinch and nothing said why): the hold starting to align, every 250 ms
        // while it waits (relation, slip, the pinch shape queries exact/margin: ShapeQuery 0 invalid,
        // 1 clear, 2 hit, -1 not reached), the pinch staged, and any refusal (rejection line).
        static unsigned reports=0;static uint64_t lastWait[2]{};static unsigned lastLine[2]{};
        const auto& rec=gameplayHolds[side].roundRecovery;const auto now=GetTickCount64();
        if(reports<96){
            if(phaseBefore==unsigned(RoundRecoveryPhase::Empty)&&rec.phase()==RoundRecoveryPhase::Aligning){++reports;lastWait[side]=now;
                log("Loose round pickup: side=%u kind=%u body=%llu aligning",side,kind,static_cast<unsigned long long>(bodyTicket));}
            else if(result==1){++reports;
                log("Loose round pinch staged: side=%u kind=%u afterMs=%llu distMm=%.1f angle=%.3f slip=%.3f",side,kind,
                    static_cast<unsigned long long>(rec.startedAt()&&now>=rec.startedAt()?now-rec.startedAt():0),
                    rec.lastDistance()*1000.f,rec.lastRotation(),rec.lastLinear());}
            else if(result==0&&rec.phase()==RoundRecoveryPhase::Aligning&&now-lastWait[side]>=250){++reports;lastWait[side]=now;
                log("Loose round aligning: side=%u kind=%u ms=%llu distMm=%.1f angle=%.3f slip=%.3f omega=%.2f aligned=%d exact=%d margin=%d asleep=%d",
                    side,kind,static_cast<unsigned long long>(rec.startedAt()&&now>=rec.startedAt()?now-rec.startedAt():0),
                    rec.lastDistance()*1000.f,rec.lastRotation(),rec.lastLinear(),rec.lastAngular(),int(rec.aligned()),trace.exact,trace.margin,int(trace.asleep));}
            else if(result<0&&lastLine[side]!=trace.rejectionLine){++reports;lastLine[side]=trace.rejectionLine;
                log("Loose round pickup refused: side=%u kind=%u line=%u phase=%u",side,kind,trace.rejectionLine,static_cast<unsigned>(rec.phase()));}
        }
    }
    if(observe) {
        static uint64_t lastEpoch=0,lastBody=0,lastStep=0;static unsigned rows=0;
        if(epoch!=lastEpoch||bodyTicket!=lastBody){lastEpoch=epoch;lastBody=bodyTicket;lastStep=0;rows=0;}
        if(rows<80&&(trace.step!=lastStep||result!=0)) {
            ++rows;lastStep=trace.step;
            log("Native production recovered grip: result=%d phase=%u step=%llu handError=%g handAngle=%g motorError=%g motorAngle=%g relativeSpeed=%g relativeOmega=%g aligned=%d exact=%d margin=%d asleep=%d hand=%llu body=%llu",
                result,trace.phase,trace.step,trace.handError,trace.handAngle,trace.motorError,trace.motorAngle,
                trace.relativeSpeed,trace.relativeOmega,trace.aligned,trace.exact,trace.margin,trace.asleep,hand,bodyTicket);
            if(result<0)log("Recovered grip rejection693: side=%u kind=%u line=%u phase=%u",side,kind,trace.rejectionLine,trace.phase);
        }
    }
    return result;
}

// Private, read-only test aim (world:Gun:0:handover): the world vector from
// this hand's physical wrist to Henri's authored grip wrist on the gun body
// the OTHER hand holds. Grants nothing; the native 7 cm rule still decides.
bool readPrivateGunHandOverGap(uint64_t epoch,unsigned side,unsigned kind,Vec3& gap) {
    gap={};
    if(side>=2||kind>=2||physicsDepth||destructionDepth)return false;
    const auto& peer=gameplayHolds[1-side];
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!peer.body||peer.epoch!=epoch||!getBodyMatrix)return false;
    const auto* body=heldBodies.find(peer.body);
    if(!body||!body->raw)return false;
    HandBodyState physical;float values[16]{};Matrix object,authoredHandToBody;
    if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose))return false;
    getBodyMatrix(reinterpret_cast<void*>(body->raw),values);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    if(!rigidMatrix(object)||!weaponItemSocketForHand(kind,side,authoredHandToBody))return false;
    const auto wanted=multiply(object,inverseRigid(authoredHandToBody));
    gap=subtract(heldPosition(wanted),heldPosition(physical.pose));
    return finite(gap);
}
// Private read-only probes (2026-11-10 headset report: a world revolver held
// without Henri's grip). Grip state of this hand's hold: phase is the weapon
// recovery phase; flags 1 body, 2 handle checked, 4 handle eligible, 8 grip
// rejected, 16 support, 32 release pending, 64/128 authored revolver/shotgun
// fingers applied. The gap is from this hand's wrist to Henri's authored grip
// wrist on the body THIS hand holds.
bool readPrivateWeaponGripState(uint64_t epoch,unsigned side,unsigned& phase,unsigned& flags) {
    phase=0;flags=0;
    const auto* state=scriptLifecycle();
    if(side>=2||!state||state->epoch!=epoch)return false;
    const auto& hold=gameplayHolds[side];
    phase=static_cast<unsigned>(hold.weaponRecovery.phase());
    flags=(hold.body?1u:0u)|(hold.weaponHandleChecked?2u:0u)|(hold.weaponHandleEligible?4u:0u)|
        (hold.weaponGripRejected?8u:0u)|(hold.weaponSupport?16u:0u)|(hold.releasePending?32u:0u);
    for(unsigned kind=0;kind<2;++kind){
        Matrix authored[19];
        if(toolHandPose(side,static_cast<HandTool>(kind+1),authored)&&!std::memcmp(appliedLocal[side],authored,sizeof(authored)))flags|=64u<<kind;
    }
    return true;
}
// The same wrist gap for a supplied gun frame (VR_Frame world matrix), before
// any grip exists (direct-grab histories aiming at a world pickup).
bool readPrivateGunHandleGapAt(uint64_t epoch,unsigned side,unsigned kind,const Matrix& frame,Vec3& gap) {
    gap={};
    const auto* state=scriptLifecycle();
    if(side>=2||kind>=2||physicsDepth||destructionDepth||!state||state->epoch!=epoch||!rigidMatrix(frame))return false;
    HandBodyState physical;Matrix authoredHandToBody;
    if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose)||!weaponItemSocketForHand(kind,side,authoredHandToBody))return false;
    gap=subtract(heldPosition(multiply(frame,inverseRigid(authoredHandToBody))),heldPosition(physical.pose));
    return finite(gap);
}
bool readPrivateGunHandleGap(uint64_t epoch,unsigned side,unsigned kind,Vec3& gap) {
    gap={};
    if(side>=2||kind>=2||physicsDepth||destructionDepth)return false;
    const auto& hold=gameplayHolds[side];
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!hold.body||hold.epoch!=epoch||!getBodyMatrix)return false;
    const auto* body=heldBodies.find(hold.body);
    if(!body||!body->raw)return false;
    HandBodyState physical;float values[16]{};Matrix object,authoredHandToBody;
    if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose))return false;
    getBodyMatrix(reinterpret_cast<void*>(body->raw),values);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    if(!rigidMatrix(object)||!weaponItemSocketForHand(kind,side,authoredHandToBody))return false;
    gap=subtract(heldPosition(multiply(object,inverseRigid(authoredHandToBody))),heldPosition(physical.pose));
    return finite(gap);
}
// R23b test probe: the gap from this hand's physical wrist to Henri's revolver
// support wrist on the gun the OTHER hand holds (the 12 cm / 92 deg support
// adoption in stageNativeWeaponGrip). Read-only.
bool readPrivateGunSupportGap(uint64_t epoch,unsigned side,Vec3& gap,Matrix* gripFrame) {
    gap={};
    if(side>=2||physicsDepth||destructionDepth||!getBodyMatrix)return false;
    const auto& hold=gameplayHolds[1-side];
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!hold.body||hold.epoch!=epoch)return false;
    const auto* body=heldBodies.find(hold.body);
    if(!body||!body->raw)return false;
    HandBodyState physical;float values[16]{};Matrix object,handToBody,fingers[19];
    if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose))return false;
    getBodyMatrix(reinterpret_cast<void*>(body->raw),values);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    if(!rigidMatrix(object)||!authoredSupportPoseForHand180(0,0,side,handToBody,fingers))return false;
    const Matrix grip=multiply(object,inverseRigid(handToBody));
    if(gripFrame)*gripFrame=grip;
    gap=subtract(heldPosition(grip),heldPosition(physical.pose));
    return finite(gap);
}
// R31 (user: "if I let go of grip in the original hand that was gripping it, it
// should snap to my other hand with its authored pose"): a support hold that
// survived its primary (promotedToPrimary) is restaged as the gun's PRIMARY handle
// grip through the same transaction a world-grabbed gun takes (alignment into
// Henri's handle grip). Atomic: the support binding is restored unchanged if the
// staging refuses, so the gun stays in the support grip rather than falling.
bool nativeWeaponPromoted(uint64_t epoch,unsigned side,uint64_t hand){
    return side<2&&gameplayHolds[side].promotedToPrimary&&gameplayHolds[side].hand==hand&&gameplayHolds[side].epoch==epoch&&
        !gameplayHolds[side].releasePending;
}
int restageNativeWeaponHandle(uint64_t epoch,unsigned side,uint64_t hand,uint64_t body,const EntityIdentity& owner,unsigned kind){
    if(!nativeWeaponPromoted(epoch,side,hand)||kind!=0||gameplayHolds[side].body!=body||
       gameplayHolds[side].semantic.entityID!=owner)return -1;
    auto& hold=gameplayHolds[side];
    static unsigned reports=0;
    // The primary grip is held by the ordinary grip edge: adopt the CONTINUING press
    // (never a new one) as this hold's identity, consumed like an acquisition press.
    const auto now=GetTickCount64();uint64_t generation=0;int64_t press=0;
    if(!gripEdges[side].adoptContinuingPress(hand,now,generation,press)&&!gripEdges[side].heldIdentity(hand,now,generation,press)){
        if(log&&reports<24){++reports;log("Weapon promoted handle restage waiting: side=%u (no continuing press on the grip edge yet)",side);}
        return 0;
    }
    if(!gripEdges[side].consumed(hand,generation,press,now))gripEdges[side].claimProcessedSource(hand,generation,press,now);
    const auto savedRecovery=hold.weaponRecovery;const bool savedSupport=hold.weaponSupport,savedZone=hold.supportZone;
    const auto savedInput=hold.inputEpoch;const auto savedPress=hold.press;
    hold.inputEpoch=generation;hold.press=press;
    hold.weaponRecovery.clear();hold.weaponSupport=false;hold.supportZone=false;
    const int result=stageNativeAuthoredHeldGripImpl(epoch,side,hand,body,owner,kind,true,false);
    // 0 right after recovery.begin = the handle alignment began (it completes on later
    // calls through stageNativeWeaponGrip); restore only if it never began.
    if(result!=1&&hold.weaponRecovery.phase()==RoundRecoveryPhase::Empty){
        hold.weaponRecovery=savedRecovery;hold.weaponSupport=savedSupport;hold.supportZone=savedZone;
        hold.inputEpoch=savedInput;hold.press=savedPress;
        if(log&&reports<24){++reports;log("Weapon promoted handle restage refused: side=%u result=%d (support grip kept)",side,result);}
        return result;
    }
    hold.promotedToPrimary=false;hold.promotedAligning=result!=1;
    if(log&&reports<24){++reports;log("Weapon promoted handle restaged: side=%u result=%d (aligning into the handle grip)",side,result);}
    return result;
}
bool nativeWeaponPromotedAligning(uint64_t epoch,unsigned side,uint64_t hand){
    return side<2&&gameplayHolds[side].promotedAligning&&gameplayHolds[side].hand==hand&&gameplayHolds[side].epoch==epoch&&
        !gameplayHolds[side].releasePending&&!gameplayHolds[side].weaponSupport;
}
void finishNativeWeaponPromotion(unsigned side){if(side<2)gameplayHolds[side].promotedAligning=false;}
int stageNativeWeaponGrip(uint64_t epoch,unsigned side,uint64_t hand,
    uint64_t body,const EntityIdentity& owner,unsigned kind) {
    const bool support=side<2&&(gameplayHolds[side].weaponSupport||
        nativeRegisteredWeaponGrip(epoch,side,hand,owner,kind,true));
    if(side<2&&gameplayHolds[side].supportZone){
        // R24 r24q/r24t: the zone support hand never adopted Henri's support pose.
        static unsigned reports=0;
        const auto* grip=heldGrips.at(side);
        const auto edge=gripEdges[side].observe();const auto* zoneLease=bodyLeases.find(hand);
        if(log&&reports++<12)log("Zone support staging: side=%u support=%d registeredPrimary=%d role=%d phase=%u peerPhase=%u edgeBody=%d edgePress=%lld consumed=%lld pressed=%d resets=%u why=%u warmed=%d revision=%llu step=%llu",side,support,
            nativeRegisteredWeaponGrip(epoch,side,hand,owner,kind,false),
            grip?static_cast<int>(heldGrips.role(side,*grip,HeldPairRelation::Connected)):-1,
            static_cast<unsigned>(gameplayHolds[side].weaponRecovery.phase()),static_cast<unsigned>(gameplayHolds[1-side].weaponRecovery.phase()),
            edge.body==hand,static_cast<long long>(edge.press),static_cast<long long>(edge.consumed),edge.pressed,edge.resets,
            static_cast<unsigned>(edge.resetWhy),zoneLease&&zoneLease->warmed,
            static_cast<unsigned long long>(zoneLease?zoneLease->revision:0),static_cast<unsigned long long>(handPhysicsSteps[side]));
    }
    RoundRecoveryDiagnostic observation282;
    auto* previous282=roundRecoveryDiagnostic;
    // R37 U3 row 8 / L2: the alignment observation is always taken (stack value, no engine
    // reference retained) so the production log below can say which gate held a gun in
    // "aligning" (1421: 3-50 s, the log could not tell). The trace logs keep their test gate.
    const bool observe282=previous282==nullptr;
    const bool diagnostic282=weaponContactTrace246()&&observe282;
    const uint64_t phaseBefore=side<2?static_cast<uint64_t>(gameplayHolds[side].weaponRecovery.phase()):0;
    const uint64_t alignStart=side<2?gameplayHolds[side].weaponRecovery.startedAt():0;
    if(observe282)roundRecoveryDiagnostic=&observation282;
    const int result=stageNativeAuthoredHeldGripImpl(epoch,side,hand,body,owner,kind,true,support);
    roundRecoveryDiagnostic=previous282;
    if(observe282&&side<2&&log&&!support){
        // Bounded production log: the moment a primary gun grip stages (time since the
        // alignment began, last relation and slip), and while it waits, every 500 ms after
        // the first 300 ms, which gate refuses (rejection line, distance, angle, slip, the
        // hand shape queries exact/margin: 0 clear, 1 hit, 2 invalid, -1 not reached).
        static unsigned stagedReports=0,waitReports=0;static uint64_t lastWait[2]{};
        const auto now=GetTickCount64();
        const auto& rec=gameplayHolds[side].weaponRecovery;
        if(result==1&&phaseBefore==uint64_t(RoundRecoveryPhase::Aligning)&&stagedReports<48){++stagedReports;
            log("Weapon grip staging: side=%u kind=%u afterMs=%llu distMm=%.1f angle=%.3f slip=%.3f omega=%.2f",side,kind,
                static_cast<unsigned long long>(alignStart&&now>=alignStart?now-alignStart:0),rec.lastDistance()*1000.f,rec.lastRotation(),
                rec.lastLinear(),rec.lastAngular());}
        else if(result==0&&rec.phase()==RoundRecoveryPhase::Aligning&&rec.startedAt()&&now>=rec.startedAt()&&
                now-rec.startedAt()>=300&&now-lastWait[side]>=500&&waitReports<96){++waitReports;lastWait[side]=now;
            // R87 diagnostic (tr-stallrollback on 1790: 75-94 mm for 4.8 s after a mid-alignment stall,
            // gun motionless): the physical hand's distance to its request and the gun frame's contacts
            // (count, heaviest peer mass), so a blocked gun is told apart from an undriven one.
            float handMm=-1.f;{HandBodyState hb;if(handJoints[side].snapshot(hb)&&rigidMatrix(hb.pose))
                handMm=1000.f*heldLength(subtract(heldPosition(hb.pose),heldPosition(handRequests[side].target)));}
            unsigned gunContacts=0;float peerMass=-1.f;
            if(const auto* gunBody=heldBodies.find(gameplayHolds[side].body);gunBody&&gunBody->raw&&!physicsDepth&&!destructionDepth){
                static const auto module=GetModuleHandleW(L"Newton.dll");
                static const auto first=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
                static const auto following=procedure<void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
                static const auto count=procedure<int (*)(const void*)>(module,"NewtonContactJointGetContactCount");
                static const auto body0=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody0");
                static const auto body1=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody1");
                static const auto mass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
                auto* raw=reinterpret_cast<void*>(gunBody->raw);unsigned visited=0;
                if(first&&following&&count&&body0&&body1&&mass)for(auto* joint=first(raw);joint&&visited++<64;joint=following(raw,joint)){
                    if(count(joint)<=0)continue;
                    auto* a=body0(joint);auto* b=body1(joint);auto* other=a==raw?b:(b==raw?a:nullptr);if(!other)continue;
                    ++gunContacts;float m=-1,ix=0,iy=0,iz=0;mass(other,&m,&ix,&iy,&iz);peerMass=std::max(peerMass,m);
                }
            }
            log("Weapon grip aligning: side=%u kind=%u ms=%llu distMm=%.1f angle=%.3f slip=%.3f omega=%.2f aligned=%d exact=%d margin=%d line=%u asleep=%d handToRequestMm=%.1f gunContacts=%u peerMass=%g",
                side,kind,static_cast<unsigned long long>(now-rec.startedAt()),rec.lastDistance()*1000.f,rec.lastRotation(),
                rec.lastLinear(),rec.lastAngular(),int(rec.aligned()),observation282.exact,observation282.margin,
                observation282.rejectionLine,int(observation282.asleep),handMm,gunContacts,peerMass);}
        else if(result<0){static unsigned refusals=0,lastLine[2]{};
            if(refusals<48&&lastLine[side]!=observation282.rejectionLine){++refusals;lastLine[side]=observation282.rejectionLine;
                log("Weapon grip staging refused: side=%u kind=%u line=%u phase=%u",side,kind,observation282.rejectionLine,
                    static_cast<unsigned>(rec.phase()));}}
    }
    if(diagnostic282&&side<2&&log){
        if(kind==1&&gameplayHolds[side].caughtShotgunHandle&&observation282.phase==1&&observation282.step%4==0){
            static unsigned remaining=32;
            if(remaining){--remaining;
                if(!physicsDepth&&!destructionDepth)for(const auto& gun:weaponAssemblies){
                    if(gun.kind!=1||gun.identity!=owner||!weaponAssemblyLive(gun))continue;
                    const auto mod=GetModuleHandleW(L"Newton.dll");
                    const auto first=procedure<const void* (*)(const void*)>(mod,"NewtonBodyGetFirstContactJoint");
                    const auto next=procedure<const void* (*)(const void*,const void*)>(mod,"NewtonBodyGetNextContactJoint");
                    const auto start=procedure<const void* (*)(const void*)>(mod,"NewtonContactJointGetFirstContact");
                    const auto mat=procedure<const void* (*)(const void*)>(mod,"NewtonContactGetMaterial");
                    const auto force=procedure<void (*)(const void*,const void*,float*)>(mod,"NewtonMaterialGetContactForce");
                    const auto a=procedure<const void* (*)(const void*)>(mod,"NewtonJointGetBody0");
                    const auto b=procedure<const void* (*)(const void*)>(mod,"NewtonJointGetBody1");
                    const auto mass=procedure<void (*)(const void*,float*,float*,float*,float*)>(mod,"NewtonBodyGetMassMatrix");
                    if(!first||!next||!start||!mat||!force||!a||!b||!mass)break;
                    unsigned contacts=0;
                    for(unsigned part=0;part<gun.count;++part){
                        const void* self=gun.bodies[part].raw;
                        for(auto* joint=first(self);joint&&contacts<24;joint=next(self,joint)){
                            auto* point=start(joint);if(!point)continue;
                            auto* value=mat(point);if(!value)continue;
                            auto* peer=a(joint)==self?b(joint):a(joint);
                            int tag=-1;
                            for(unsigned i=0;i<gun.count;++i)if(peer==gun.bodies[i].raw)tag=int(i);
                            const auto* wrapper=bodyData(peer);
                            const auto key=reinterpret_cast<uintptr_t>(wrapper);
                            if(playerBodies.contains(key))tag=30;
                            for(unsigned i=0;i<2;++i){
                                const auto* lease=bodyLeases.find(bodyLeases.at(i));
                                if(lease&&lease->body==key)tag=26+int(i);
                            }
                            float load[4]{};force(value,self,load);++contacts;
                            float massKg=0,ix=0,iy=0,iz=0;mass(peer,&massKg,&ix,&iy,&iz);
                            log("Stock catch manifold: step=%llu part=%u peer=%d raw=%p mass=%g load=%g,%g,%g",
                                (unsigned long long)observation282.step,part,tag,peer,massKg,load[0],load[1],load[2]);
                        }
                    }
                    log("Stock catch manifolds: step=%llu count=%u",(unsigned long long)observation282.step,contacts);
                }
                log("Caught shotgun alignment: step=%llu hand=%g motor=%g relative=%g angular=%g clear=%d margin=%d",
                static_cast<unsigned long long>(observation282.step),observation282.handError,observation282.motorError,
                observation282.relativeSpeed,observation282.relativeOmega,observation282.exact,observation282.margin);}
        }
        if(support&&side<2&&gameplayHolds[side].supportZone){
            // R24 r24ak: the zone support pose aligned ~65 steps after its grant
            // (the primary grip takes ~20). Trace the convergence (bounded).
            static unsigned supportReports=0;
            if(log&&supportReports<40&&(observation282.step%4==0||result!=0)){
                ++supportReports;
                log("Support alignment: step=%llu result=%d phase=%u error=%g angle=%g speed=%g omega=%g",
                    static_cast<unsigned long long>(observation282.step),result,static_cast<unsigned>(observation282.phase),
                    observation282.handError,observation282.handAngle,observation282.relativeSpeed,observation282.relativeOmega);
            }
        }
        static unsigned reports[2]{};static int last[2]{-9,-9};
        if(reports[side]<18&&(reports[side]<5||last[side]!=result)){
            ++reports[side];last[side]=result;
            log("Weapon pose282: side=%u result=%d phase=%u step=%llu error=%g angle=%g speed=%g omega=%g aligned=%d exact=%d margin=%d",side,result,
                observation282.phase,static_cast<unsigned long long>(observation282.step),observation282.handError,observation282.handAngle,
                observation282.relativeSpeed,observation282.relativeOmega,observation282.aligned,observation282.exact,observation282.margin);
        }
    }
    if(result>=0||side>=2||physicsDepth||destructionDepth)return result;
    auto& hold=gameplayHolds[side];
    // Cancellation is scoped to this very attempt. An expired caller cannot
    // restore an anchor or release a later object held by the same hand.
    if(hold.epoch!=epoch||hold.hand!=hand||hold.body!=body||hold.semantic.entityID!=owner||
       hold.weaponRecovery.phase()==RoundRecoveryPhase::Empty)return result;
    if(hold.weaponRecovery.phase()==RoundRecoveryPhase::Aligning){
        hold.anchor=hold.weaponRecovery.presentation();hold.weaponRecovery.clear();
        hold.weaponSupport=false;
        hold.servo.resetDerivative();hold.weaponGripRejected=true;
        // Stay in the original arbitrary prop grip. A new physical grip is
        // needed before retrying; repeated script calls cannot renew a timeout.
    }else {
        // A committed collider must never be silently replaced with the old
        // shape. Retire only this grip through normal collision/flag cleanup.
        hold.releasePending=true;releaseGameplayHold(side,__FILE__,__LINE__);
    }
    return result;
}
