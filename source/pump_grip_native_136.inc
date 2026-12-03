// SPDX-License-Identifier: GPL-3.0-or-later
// Owner-idle connected-forend handoff. The native script remains authoritative
// for weapon permission and every cartridge/check/feed/ejection side effect.
namespace {
unsigned pumpSide136(){return pumpContactProxy129.side;}
void clearPumpBindingAt136(int line){
    if(pumpBinding136.grip.phase()!=PumpGripPhase136::Empty){static unsigned resets=0;
        if(log&&resets++<24)log("Native pump binding reset: line=%d phase=%u",line,static_cast<unsigned>(pumpBinding136.grip.phase()));}
    pumpBinding136={};
}
bool pumpHandRestoring139(uint64_t hand){return hand&&pumpBinding136.grip.identity().hand==hand&&pumpBinding136.grip.phase()==PumpGripPhase136::Releasing;}
bool pumpPairPass136(uint64_t hand){const unsigned side=pumpSide136();return side<2&&hand&&pumpBinding136.grip.attached(hand,handPhysicsSteps[side]);}
bool pumpSurfaceTouch136(Vec3& point,Vec3& normal){
    const unsigned side=pumpSide136();if(side>1)return false;
    const auto& proxy=pumpContactProxy129;const auto ticket=bodyLeases.at(side);const auto* hand=bodyLeases.find(ticket);
    if(!proxy.body||proxy.retiring||!hand||!hand->warmed||hand->epoch!=proxy.epoch||hand->world!=reinterpret_cast<uintptr_t>(proxy.world)||
       proxy.ownerThread!=GetCurrentThreadId()||!nativeHandWorldReady(proxy.epoch,proxy.world))return false;
    NativeHandTouch contacts[128];unsigned count=0;
    if(!readNativeHandTouches(ticket,handPhysicsSteps[side],contacts,count))return false;
    for(unsigned i=0;i<count;++i){
        if(contacts[i].body==proxy.body&&finite(contacts[i].position)){
            Vec3 n=contacts[i].normal;if(!unit(n))continue;point=contacts[i].position;normal=n;return true;
        }
    }
    return false;
}
bool pumpBindingContext136(){
    const unsigned side=pumpSide136();if(side>1)return false;
    const auto& binding=pumpBinding136;const auto& id=binding.grip.identity();const auto* hand=bodyLeases.find(id.hand);const auto& proxy=pumpContactProxy129;
    const auto* state=scriptLifecycle();
    return binding.grip.phase()!=PumpGripPhase136::Empty&&state&&state->epoch==id.epoch&&
        hand&&bodyLeases.at(side)==id.hand&&hand->epoch==id.epoch&&hand->world==id.world&&hand->revision==binding.grip.revision()&&
        proxy.body&&!proxy.retiring&&proxy.epoch==id.epoch&&proxy.gun==id.gun&&reinterpret_cast<uintptr_t>(proxy.world)==id.world&&
        proxy.ownerThread==GetCurrentThreadId()&&nativeHandWorldReady(id.epoch,proxy.world);
}
// R88j (user decision 2026-11-28 "Freeze holds" extended to mechanism grips; hold_freeze.h): an ACTIVE slide
// grip kept by a headset input loss. Its hand lease is retained (native_hands inputGapRetainsHand); while the
// freeze keeps it, and in the bounded settling window after the return, its liveness (press sample, frame
// stamp, interaction) and the contact proxy's script refresh are not required: the slide stays where it is
// (the script samples no travel without interaction), no release runs. The identity checks
// (pumpBindingContext136: hand lease and revision, proxy, world) still apply. After it, ordinary rules.
bool pumpFreezeKept136(){
    const unsigned side=pumpSide136();const auto* state=scriptLifecycle();
    return side<2&&state&&pumpBinding136.grip.phase()==PumpGripPhase136::Active&&
        pumpBinding136.grip.identity().epoch==state->epoch&&holdFreezeMechanismSettling(state->epoch,side);
}
bool pumpOriginalHeld136(){
    const unsigned side=pumpSide136();if(side>1)return false;
    const auto& id=pumpBinding136.grip.identity();const auto* state=scriptLifecycle();const auto now=GetTickCount64();
    return pumpBindingContext136()&&state&&bvr_world_interaction_enabled(state)&&pumpBinding136.frameValid&&
        now>=pumpBinding136.frameStamp&&now-pumpBinding136.frameStamp<=100&&
        gripEdges[side].holding(id.hand,id.inputGeneration,id.press,now)&&handRequests[side].tracked&&!handRequests[side].retainedSafe;
}
bool pumpWarmStep137(unsigned side,const HandBodyLease& hand,uint64_t step){
    const auto& grip=pumpBinding136.grip;const auto& id=grip.identity();
    if(side>1||side!=pumpSide136()||hand.warmed||!grip.warmStep(hand.id,hand.revision,step))return false;
    const bool admitted=pumpOriginalHeld136()&&grip.live(id,GetTickCount64(),true)&&
        gripEdges[side].consumed(id.hand,id.inputGeneration,id.press,GetTickCount64());
    if(privatePumpCapture132()){static unsigned reports=0;if(reports++<128)log("Native pump continuity137: admitted=%d hand=%llu revision=%llu step=%llu press=%lld",
        admitted,static_cast<unsigned long long>(hand.id),static_cast<unsigned long long>(hand.revision),static_cast<unsigned long long>(step),static_cast<long long>(id.press));}
    return admitted;
}
void releasePumpBinding136(const char* reason){
    const unsigned side=pumpSide136();if(side>1)return;
    auto& binding=pumpBinding136;
    if(binding.grip.phase()!=PumpGripPhase136::Aligning&&binding.grip.phase()!=PumpGripPhase136::Active)return;
    binding.grip.release(handPhysicsSteps[side],GetTickCount64());targetHistory[side].reset();handIdle[side].reset();
    binding.queryReports150=binding.sweepReports150=0;
    static unsigned releases=0;
    // R24: bounded release log (pump released mid-stroke in r24d with no reason recorded).
    if(log&&(privatePumpCapture132()||releases++<32))log("Native pump release136: reason=%s hand=%llu step=%llu phase=%u",reason,
        static_cast<unsigned long long>(binding.grip.identity().hand),static_cast<unsigned long long>(handPhysicsSteps[side]),static_cast<unsigned>(binding.grip.phase()));
    // R35: the display-only grip never moved or re-shaped the physical hand, so
    // there is nothing to restore: the hand is free on its controller at once.
    // It stays out of collision with this gun until its bounds are clear.
    if(pumpContactProxy129.borrowedCarrier){
        const auto& id=binding.grip.identity();const auto* lease=bodyLeases.find(id.hand);
        auto& x=pumpHandExclusion353;
        if(lease&&pumpContactProxy129.body){
            x={id.hand,id.epoch,GetTickCount64(),lease->world,reinterpret_cast<uintptr_t>(pumpContactProxy129.body),id.gun,0,true,side};
            pumpExcludedPump353.store(x.pump,std::memory_order_release);
            pumpExcludedHand353.store(lease->body,std::memory_order_release);
        }
        clearPumpBinding136();
    }
}
// R35: end the released slide hand's exclusion from its gun once the hand's
// bounds have been clear of every body of that gun (1 cm margin) for 8 physics
// steps, or after 3 s, or when the hand or world changed.
void finishPumpHandExclusion353(const char* why){
    auto& x=pumpHandExclusion353;if(!x.hand)return;
    static unsigned reports=0;
    if(log&&reports++<60)log("Pump hand exclusion ended: reason=%s after=%llu ms",why,static_cast<unsigned long long>(GetTickCount64()-x.since));
    pumpExcludedHand353.store(0,std::memory_order_release);pumpExcludedPump353.store(0,std::memory_order_release);x={};
}
void maintainPumpHandExclusion353(unsigned side,const HandBodyLease& lease){
    auto& x=pumpHandExclusion353;
    if(!x.hand||!x.releasing||side>1)return;
    // A replacement body of the SAME hand (a shape rebuild) keeps the exclusion (r35a: one was
    // leased 15 ms after the release, which ended it while the hand still overlapped the gun).
    if(side==x.side&&lease.id!=x.hand&&bodyLeases.at(side)==lease.id&&lease.world==x.world&&lease.epoch==x.epoch){
        x.hand=lease.id;x.clearSteps=0;pumpExcludedHand353.store(lease.body,std::memory_order_release);
    }
    if(bodyLeases.at(0)!=x.hand&&bodyLeases.at(1)!=x.hand)return finishPumpHandExclusion353("hand-changed");
    if(lease.id!=x.hand)return;
    if(lease.world!=x.world||lease.epoch!=x.epoch||lease.body!=pumpExcludedHand353.load(std::memory_order_relaxed))return finishPumpHandExclusion353("hand-changed");
    if(GetTickCount64()-x.since>1500)return finishPumpHandExclusion353("timeout");
    static const auto aabb=procedure<void (*)(const void*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetAABB");
    const WeaponAssembly* gun=nullptr;
    for(const auto& a:weaponAssemblies)if(reinterpret_cast<uintptr_t>(a.world)==x.world&&a.identity==x.gun&&weaponAssemblyLive(a)){gun=&a;break;}
    if(!gun)return finishPumpHandExclusion353("gun-gone");
    auto* handRaw=field<void*>(reinterpret_cast<void*>(lease.body),0x2b8);
    if(!aabb||!handRaw)return;   // unknown layout: keep the exclusion until the timeout
    float h0[4]{},h1[4]{};aabb(handRaw,h0,h1);
    // Bounds only (1 cm margin). r35b tr-pumpgrip: the exact native pair test (hand compound
    // against each gun compound) every step after a release halved the frame rate until the
    // regrab. Conservative: the exclusion lasts while the bounds touch, at most 1.5 s.
    bool overlapping=false;
    for(unsigned i=0;i<gun->count&&!overlapping;++i){
        if(!gun->bodies[i].raw)continue;
        float g0[4]{},g1[4]{};aabb(gun->bodies[i].raw,g0,g1);
        overlapping=h0[0]<=g1[0]+.01f&&h1[0]>=g0[0]-.01f&&h0[1]<=g1[1]+.01f&&h1[1]>=g0[1]-.01f&&h0[2]<=g1[2]+.01f&&h1[2]>=g0[2]-.01f;
    }
    if(overlapping){x.clearSteps=0;return;}
    // R88l (finding 2, rate parity): 8 clear steps = 133 ms at native 60 Hz, 67 ms at 120 Hz. Require 133 ms
    // of consecutive clear outer steps at the hand's measured step length; unknown lengths keep 8.
    const float stepSeconds=lease.lastOuterStepSeconds;
    const unsigned required=std::isfinite(stepSeconds)&&stepSeconds>.001f&&stepSeconds<.05f?
        std::max(8u,unsigned((8.f/60.f)/stepSeconds+.5f)):8u;
    if(++x.clearSteps>=required)finishPumpHandExclusion353("hand-clear");
}
Matrix pumpReleaseTarget136(){
    const auto distance=pumpBinding136.restoreRetreat151;
    auto local=pumpBinding136.releaseLocal;local.m[3]+=pumpBinding136.releaseNormal.x*distance;
    local.m[7]+=pumpBinding136.releaseNormal.y*distance;local.m[11]+=pumpBinding136.releaseNormal.z*distance;
    return multiply(pumpBinding136.closed,local);
}
void pumpTargetMatrix138(const char* label,const Matrix& m){
    log("Native pump target matrix138: %s [%g,%g,%g,%g;%g,%g,%g,%g;%g,%g,%g,%g;%g,%g,%g,%g]",label,
        m.m[0],m.m[1],m.m[2],m.m[3],m.m[4],m.m[5],m.m[6],m.m[7],m.m[8],m.m[9],m.m[10],m.m[11],m.m[12],m.m[13],m.m[14],m.m[15]);
}
void tickPumpBinding136(void* world){
    const unsigned side=pumpSide136();if(side>1)return;
    auto& binding=pumpBinding136;if(binding.grip.phase()==PumpGripPhase136::Empty)return;
    if(binding.grip.identity().world!=reinterpret_cast<uintptr_t>(world))return;
    if(!pumpBindingContext136()){
        // R24 r24e: a granted pump grip vanished with no release reason; this is
        // the only silent clear. Record which identity check failed (bounded).
        static unsigned clears=0;
        if(log&&clears++<16){
            const auto& id=binding.grip.identity();const auto* hand=bodyLeases.find(id.hand);const auto& proxy=pumpContactProxy129;
            const auto* state=scriptLifecycle();
            log("Native pump binding cleared: phase=%u state=%d leaseNow=%d handLive=%d handEpoch=%d handWorld=%d revision=%d(%llu/%llu) proxy=%d proxyGun=%d proxyWorld=%d thread=%d worldReady=%d",
                static_cast<unsigned>(binding.grip.phase()),state&&state->epoch==id.epoch,bodyLeases.at(side)==id.hand,hand!=nullptr,
                hand&&hand->epoch==id.epoch,hand&&hand->world==id.world,hand&&hand->revision==binding.grip.revision(),
                static_cast<unsigned long long>(hand?hand->revision:0),static_cast<unsigned long long>(binding.grip.revision()),
                proxy.body&&!proxy.retiring&&proxy.epoch==id.epoch,proxy.gun==id.gun,reinterpret_cast<uintptr_t>(proxy.world)==id.world,
                proxy.ownerThread==GetCurrentThreadId(),nativeHandWorldReady(id.epoch,proxy.world));
        }
        clearPumpBinding136();return;
    }
    const auto now=GetTickCount64();
    if(pumpFreezeKept136()){   // R88j: kept through a headset input loss (no liveness release)
        static unsigned kept=0;static uint64_t last=0;
        if(log&&kept<24&&now-last>=1000){++kept;last=now;log("Native pump kept: hand=%llu (headset input lost; slide grip frozen)",
            static_cast<unsigned long long>(binding.grip.identity().hand));}
        return;
    }
    if(binding.grip.phase()!=PumpGripPhase136::Releasing&&!binding.grip.live(binding.grip.identity(),now,pumpOriginalHeld136())){
        static unsigned losses=0;
        if(log&&(privatePumpCapture132()||losses++<16)){
            const auto& id=binding.grip.identity();const auto edge=gripEdges[side].observe();
            log("Pump continuity loss: frameValid=%d frameAge=%llu inputAge=%llu pressed=%d samePress=%d consumed=%d tracked=%d retained=%d identity=%d permission=%d",
                binding.frameValid,(unsigned long long)(now-binding.frameStamp),(unsigned long long)(now-edge.sampleTime),edge.pressed,
                edge.press==id.press,edge.consumed==id.press,handRequests[side].tracked,handRequests[side].retainedSafe,
                pumpBindingContext136(),bvr_world_interaction_enabled(scriptLifecycle()));
        }
        releasePumpBinding136("permission-input-or-alignment-timeout");
    }
    const auto* handState=bodyLeases.find(binding.grip.identity().hand);
    if(binding.grip.phase()==PumpGripPhase136::Releasing&&handState&&
       binding.finalRestore.completed(handState->id,handState->revision,handPhysicsSteps[side],handState->warmed,successfulHandSteps[side]==handPhysicsSteps[side])){
        if(finishPumpRestoration139(handState->id,binding.restoreFinalPose)==PumpPoseCommit136::Ready)return;
    }
    if(binding.grip.releaseExpired(now)){
        // A final native SetShape at the deadline still needs its one actual
        // warm step. This exact one-shot fence cannot admit a later/reused
        // body, retry a failed step, or extend an unfinished pose sequence.
        if(handState&&binding.finalRestore.allowExpiredWarm(handState->id,handState->revision,handPhysicsSteps[side],handState->warmed)){
            if(privatePumpCapture132())log("Native pump final warm allowance139: hand=%llu revision=%llu step=%llu",static_cast<unsigned long long>(handState->id),static_cast<unsigned long long>(handState->revision),static_cast<unsigned long long>(handPhysicsSteps[side]));
            handRequests[side].target=pumpReleaseTarget136();return;
        }
        // Never re-enable a deeply overlapping pair on a timer. Retire only
        // this hand first. The normal presenter can recreate a Free body only
        // at its existing collision-checked tracked spawn; log as a failure.
        const auto hand=binding.grip.identity().hand;
        if(privatePumpCapture132())log("Native pump restoration failure136: hand=%llu bounded-timeout=1",static_cast<unsigned long long>(hand));
        releaseNativeHandBody(hand);clearPumpBinding136();return;
    }
    if(binding.grip.phase()==PumpGripPhase136::Releasing)handRequests[side].target=pumpReleaseTarget136();
}
bool drivePumpBinding136(uint64_t hand,const HandIdleInput& request,HandIdleInput& output){
    auto& binding=pumpBinding136;
    if(binding.grip.phase()==PumpGripPhase136::Empty||binding.grip.identity().hand!=hand)return true;
    const unsigned side=pumpSide136();if(side>1)return false;
    if(!pumpBindingContext136()||!request.tracked||request.retainedSafe){
        static unsigned reports=0;
        if(log&&reports++<16)log("Native pump drive refused: context=%d tracked=%d retained=%d phase=%u",pumpBindingContext136(),
            request.tracked,request.retainedSafe,static_cast<unsigned>(binding.grip.phase()));
        if(pumpBindingContext136())binding.tracked=request.target,binding.trackedStamp=GetTickCount64();
        return false;
    }
    binding.tracked=request.target;binding.trackedStamp=GetTickCount64();
    if(pumpContactProxy129.borrowedCarrier){
        // The visual-only slide grip projects the tracked hand onto the
        // rail of the gun as drawn. Only a live-grip failure retires it.
        // r35a tr-pumpflick: a still free hand went to sleep, its steps (and grip samples)
        // stopped and the held press was dropped. The gripping hand stays awake.
        handIdle[pumpSide136()].reset();
        if(binding.grip.phase()==PumpGripPhase136::Active&&binding.drawnValid){
            float travel=0;PumpTargetObservation138 observation;
            if(!binding.grip.displayTravel(binding.closedDrawn,binding.rearDrawn,request.target,travel,&observation)){
                static unsigned reports=0;
                if(log&&reports++<16)log("Native pump target rejection138: reason=%u drawn=1 axial=%g lateral=%g",
                    static_cast<unsigned>(observation.reason),observation.axial,std::sqrt(observation.lateralSquare));
            }
        }
        output=request;return true;
    }
    Matrix target;PumpTargetObservation138 observation;
    if(binding.grip.phase()!=PumpGripPhase136::Releasing&&!binding.grip.target(binding.closed,binding.rear,request.target,target,&observation)){
        {static unsigned reports=0;if(log&&reports++<8){
            log("Native pump target rejection138: reason=%u phase=%u step=%llu current=%g initial=%g axial=%g proposed=%g lateral=%g local=(%g,%g,%g) start=(%g,%g,%g) delta=(%g,%g,%g) travel=(%g,%g,%g) tracked=(%g,%g,%g) closed=(%g,%g,%g) rear=(%g,%g,%g)",
                static_cast<unsigned>(observation.reason),static_cast<unsigned>(binding.grip.phase()),static_cast<unsigned long long>(handPhysicsSteps[side]),binding.current,
                observation.initial,observation.axial,observation.proposed,std::sqrt(observation.lateralSquare),
                observation.local.x,observation.local.y,observation.local.z,observation.start.x,observation.start.y,observation.start.z,
                observation.delta.x,observation.delta.y,observation.delta.z,observation.travel.x,observation.travel.y,observation.travel.z,
                request.target.m[3],request.target.m[7],request.target.m[11],binding.closed.m[3],binding.closed.m[7],binding.closed.m[11],binding.rear.m[3],binding.rear.m[7],binding.rear.m[11]);
            if(observation.reason==PumpTargetReason138::Frame||observation.reason==PumpTargetReason138::Tracking){pumpTargetMatrix138("closed",binding.closed);pumpTargetMatrix138("rear",binding.rear);pumpTargetMatrix138("tracked",request.target);}
        }}
        releasePumpBinding136("withdrawal");
    }
    if(binding.grip.phase()==PumpGripPhase136::Releasing)target=pumpReleaseTarget136();
    if(binding.grip.phase()==PumpGripPhase136::Aligning&&binding.acquisitionRetreat>0){
        // Make room for the fingers before the palm settles onto the slide.
        // This is only a hand-motor target; the receiver and world stay solid.
        Matrix local=binding.releaseLocal;
        local.m[3]+=binding.releaseNormal.x*binding.acquisitionRetreat;
        local.m[7]+=binding.releaseNormal.y*binding.acquisitionRetreat;
        local.m[11]+=binding.releaseNormal.z*binding.acquisitionRetreat;
        target=multiply(binding.closed,local);
    }else if(binding.grip.phase()==PumpGripPhase136::Aligning&&binding.approachStarted){
        HandBodyState physical;
        if(!handJoints[side].snapshot(physical)||!rigidMatrix(physical.pose))return false;
        // Finish orienting underneath the fore-end before moving curled
        // fingertips past the receiver. Limit lead by measured hand travel.
        const auto delta=subtract(heldPosition(target),heldPosition(physical.pose));
        const float depth=dot(delta,binding.approachUp);
        const auto lateral=subtract(delta,heldScale(binding.approachUp,depth));
        const auto rotation=worldRotationVector(physical.pose,target);
        const bool linedUp=dot(lateral,lateral)<.003f*.003f&&dot(rotation,rotation)<.05f*.05f;
        const float remaining=std::clamp(depth-(linedUp?.006f:0.f),0.f,.125f);
        const auto setback=heldScale(binding.approachUp,remaining);
        target.m[3]-=setback.x;target.m[7]-=setback.y;target.m[11]-=setback.z;
        if(linedUp&&depth+.004f<binding.approachBest){
            binding.approachBest=std::max(depth,0.f);
            binding.grip.acknowledgeApproach(GetTickCount64());
        }
    }
    if(pumpContactProxy129.borrowedCarrier&&binding.grip.phase()==PumpGripPhase136::Active){
        float measured=0;
        const bool read=readBorrowedShotgunPumpPosition(binding.grip.identity().epoch,pumpContactProxy129.world,
            binding.grip.identity().gun,measured);
        if(!read||!binding.grip.physicalTarget(binding.closed,binding.rear,measured,target)){
            // R24 r24s: a refused step here made the presenter destroy the whole
            // pump hand (native_hands releasePhysical line 848). Let go of the
            // slide instead, through the normal restoring release, and log why.
            static unsigned reports=0;
            if(log&&reports++<16){
                const Vec3 tr=subtract({binding.rear.m[3],binding.rear.m[7],binding.rear.m[11]},{binding.closed.m[3],binding.closed.m[7],binding.closed.m[11]});
                const auto turn=worldRotationVector(binding.closed,binding.rear);
                const Matrix origin=multiply(binding.closed,binding.grip.attachment());
                log("Native pump drive refused: read=%d measured=%g phase=%u closedRigid=%d rearRigid=%d travel=%g turn=%g attachmentRigid=%d originRigid=%d",read,measured,static_cast<unsigned>(binding.grip.phase()),
                    rigidMatrix(binding.closed),rigidMatrix(binding.rear),std::sqrt(dot(tr,tr)),std::sqrt(dot(turn,turn)),
                    rigidMatrix(binding.grip.attachment()),rigidMatrix(origin));}
            releasePumpBinding136("drive-refused");
            target=pumpReleaseTarget136();
        }
    }
    if(!rigidMatrix(target)){
        static unsigned reports=0;
        if(log&&reports++<16)log("Native pump drive target not rigid: phase=%u",static_cast<unsigned>(binding.grip.phase()));
        return false;
    }
    output.target=target;return true;
}
// Conservative fitted guards for each complete interval, flat convex pieces.
void* pumpPoseGuard136(void* world,unsigned fit,const MechanismHandSweep136& sweep,float fraction,unsigned span=1){
    Matrix local[19];HandCollisionPose pose;if(!sweep.sample(fraction,local,pose))return nullptr;
    const auto box=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box);
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    void* children[fittedHandPartCapacity229]{};unsigned made=0;bool valid=true;
    for(unsigned i=0;i<5;++i){
        auto dimensions=metricHandFits[fit].palms[i].dimensions;dimensions.x+=.0001f;dimensions.y+=.0001f;dimensions.z+=.0001f;
        auto* child=box(world,&dimensions,&pose.palms[i]);if(!child){valid=false;break;}children[made++]=child;
    }
    if(valid)for(unsigned i=0;i<19;++i){
        Matrix frame;float radius=0,height=0;
        if(!sweep.capsule(i,pose,frame,radius,height,span)||!appendFittedCapsule229(world,radius,height,frame,children,made,fittedHandPartCapacity229)){valid=false;break;}
    }
    if(valid){const ShapeVector vector{children,children+made,children+made};if(auto* shape=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&vector))return shape;}
    for(unsigned i=0;i<made;++i)destroy(world,children[i]);return nullptr;
}
PumpPoseCommit136 pumpPoseIncrement136(uint64_t ticket,unsigned fit,const Matrix (&desired)[19],bool restoring){
    const unsigned side=pumpSide136();if(side>1)return PumpPoseCommit136::Invalid;
    auto& binding=pumpBinding136;const auto* lease=bodyLeases.find(ticket);
    if(!lease||fit>=4||fit%2!=side||appliedFits[side]!=fit||physicsDepth||destructionDepth||grabIntent.busy()||
       gameplayHolds[side].body||heldGrips.at(side)||handModes[side]!=HandServoMode::Free||!pumpBindingContext136())return PumpPoseCommit136::Invalid;
    if(!lease->warmed)return PumpPoseCommit136::Waiting;
    if(successfulHandSteps[side]!=handPhysicsSteps[side]||!targetTicks[side]||GetTickCount64()-targetTicks[side]>100)return PumpPoseCommit136::Invalid;
    HandBodyState before;if(!handJoints[side].snapshot(before)||!rigidMatrix(before.pose)||!finite(before.velocity)||!finite(before.omega))return PumpPoseCommit136::Invalid;
    if(!std::memcmp(appliedLocal[side],desired,sizeof(appliedLocal[side])))return PumpPoseCommit136::Ready;
    MechanismHandSweep136 sweep;if(!sweep.initialize(fit,appliedLocal[side],desired))return PumpPoseCommit136::Invalid;
    // Eight exact queries against the physical shotgun occupied 188 ms in
    // one presentation, expiring both hands' 100 ms input leases. Spread
    // those same swept intervals across warmed native shape revisions.
    const bool grouped=pumpContactProxy129.borrowedCarrier&&!restoring;
    const unsigned advance=std::min(grouped?binding.acquisitionSpan:(pumpContactProxy129.borrowedCarrier?2u:8u),sweep.steps());
    const unsigned span=grouped?advance:1u;
    void* world=reinterpret_cast<void*>(lease->world);
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    struct SolidScope{bool previous=pumpSolidQuery136;explicit SolidScope(bool solid){pumpSolidQuery136=solid;}~SolidScope(){pumpSolidQuery136=previous;}} scope(restoring);
    for(unsigned i=0;i<advance;i+=span){
        auto* guard=pumpPoseGuard136(world,fit,sweep,(float(i)+.5f*span)/sweep.steps(),span);if(!guard)return PumpPoseCommit136::Invalid;
        const auto clear=queryNativeHandShape(lease->epoch,world,guard,before.pose,side);destroy(world,guard);
        if(clear!=ShapeQuery::Clear){
            if(!restoring&&clear==ShapeQuery::Hit&&pumpContactProxy129.borrowedCarrier){
                if(span>1)binding.acquisitionSpan=std::max(1u,span/2);
                else{
                    // After a verified single-interval obstruction allow room
                    // for the fingers to curl before moving back onto the pump.
                    // The free-hand motor still resolves the intervening world.
                    binding.acquisitionRetreat=std::min(.125f,std::max(.025f,binding.acquisitionRetreat+.01f));
                }
            }
            if(restoring&&privatePumpCapture132()){
                if(binding.sweepReports150++<24){
                    const Matrix target=pumpReleaseTarget136();
                    log("Native pump restore sweep150: result=%u hand=%llu revision=%llu interval=%u remaining=%u target=(%g,%g,%g) velocity=(%g,%g,%g)",
                        static_cast<unsigned>(clear),static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(lease->revision),i,sweep.steps(),
                        target.m[3],target.m[7],target.m[11],before.velocity.x,before.velocity.y,before.velocity.z);
                    if(binding.sweepReports150==1){pumpTargetMatrix138("restore-physical150",before.pose);pumpTargetMatrix138("restore-target150",target);}
                }
            }
            return clear==ShapeQuery::Hit?PumpPoseCommit136::Blocked:PumpPoseCommit136::Invalid;
        }
    }
    if(grouped)binding.acquisitionSpan=std::min(8u,span*2);
    Matrix nextLocal[19];HandCollisionPose unused;if(!sweep.sample(float(advance)/sweep.steps(),nextLocal,unused))return PumpPoseCommit136::Invalid;
    if(lease->revision==std::numeric_limits<uint64_t>::max()||!worldContains(world,0x20,lease->body))return PumpPoseCommit136::Invalid;
    auto* wrapper=reinterpret_cast<void*>(lease->body);auto* raw=field<void*>(wrapper,0x2b8);
    if(field<uintptr_t>(wrapper,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(wrapper,0x128)!=world||!raw||bodyData(raw)!=wrapper||
       field<uintptr_t>(reinterpret_cast<void*>(field<uintptr_t>(wrapper,0)),0x88)!=imageBase+bvr::retail::physics_body_set_shape)return PumpPoseCommit136::Invalid;
    if(handAsleep[side]){handIdle[side].reset();targetHistory[side].reset();reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_auto_sleep)(wrapper,false);handAsleep[side]=false;return PumpPoseCommit136::Waiting;}
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto setMass=procedure<void (*)(const void*,float,float,float,float)>(module,"NewtonBodySetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");const auto setCOM=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetCentreOfMass");
    if(!getMass||!setMass||!getCOM||!setCOM)return PumpPoseCommit136::Invalid;
    float mass=0,inertia[3]{},center[4]{};getMass(raw,&mass,&inertia[0],&inertia[1],&inertia[2]);getCOM(raw,center);
    if(!std::isfinite(mass)||mass<=0)return PumpPoseCommit136::Invalid;
    for(unsigned i=0;i<3;++i)if(!std::isfinite(inertia[i])||inertia[i]<=0||!std::isfinite(center[i]))return PumpPoseCommit136::Invalid;
    Vec3 extent;auto* next=createNativeHandShape(lease->epoch,fit,world,nextLocal,extent);if(!next)return PumpPoseCommit136::Invalid;
    auto* rollback=createNativeHandShape(lease->epoch,fit,world,appliedLocal[side],extent);if(!rollback){destroy(world,next);return PumpPoseCommit136::Invalid;}
    const auto revision=lease->revision;const auto assign=reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_body_set_shape);
    frontNativeShapeTree(world,field<void*>(wrapper,0x130));binding.mutation=true;assign(wrapper,next);binding.mutation=false;setCOM(raw,center);setMass(raw,mass,inertia[0],inertia[1],inertia[2]);
    HandBodyState after;const bool retained=handJoints[side].snapshot(after)&&!std::memcmp(&before,&after,sizeof(before))&&
        field<void*>(wrapper,0x2b8)==raw&&field<void*>(wrapper,0x130)==next&&field<int>(next,0x64)==1;
    if(!retained){frontNativeShapeTree(world,field<void*>(wrapper,0x130));binding.mutation=true;assign(wrapper,rollback);binding.mutation=false;setCOM(raw,center);setMass(raw,mass,inertia[0],inertia[1],inertia[2]);
        bodyLeases.restartWarmup(ticket);successfulHandSteps[side]=0;traceTargetClear261(side,__LINE__);targetTicks[side]=0;handJoints[side].park();reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(wrapper,false);return PumpPoseCommit136::Invalid;}
    frontNativeShapeTree(world,rollback);destroy(world,rollback);discardCandidate(side);discardFingerQueries(side);std::memcpy(appliedLocal[side],nextLocal,sizeof(nextLocal));
    if(!bodyLeases.restartWarmup(ticket))return PumpPoseCommit136::Invalid;
    const auto* updated=bodyLeases.find(ticket);if(!updated)return PumpPoseCommit136::Invalid;
    if(!binding.grip.acknowledgePose(revision,updated->revision,pumpContactProxy129.borrowedCarrier?GetTickCount64():0))return PumpPoseCommit136::Invalid;
    if(!restoring&&!binding.grip.expectWarmStep(ticket,updated->revision,handPhysicsSteps[side]))return PumpPoseCommit136::Invalid;
    if(restoring&&advance==sweep.steps()){
        if(!binding.finalRestore.stage(ticket,updated->revision,handPhysicsSteps[side]))return PumpPoseCommit136::Invalid;
        std::memcpy(binding.restoreFinalPose,desired,sizeof(binding.restoreFinalPose));
    }
    successfulHandSteps[side]=0;if(!++touchRevision)++touchRevision;contactVisual[side].reset();publishPumpHand129();
    if(privatePumpCapture132())log("Native pump pose136: hand=%llu restoring=%d advance=%u steps=%u revision=%llu complete=%d",static_cast<unsigned long long>(ticket),restoring,advance,sweep.steps(),static_cast<unsigned long long>(updated->revision),advance==sweep.steps());
    return advance==sweep.steps()?PumpPoseCommit136::Complete:PumpPoseCommit136::Partial;
}
PumpPoseCommit136 finishPumpRestoration139(uint64_t hand,const Matrix (&expected)[19]){
    const unsigned side=pumpSide136();if(side>1)return PumpPoseCommit136::Invalid;
    if(!pumpBindingContext136()||pumpBinding136.grip.phase()!=PumpGripPhase136::Releasing||pumpBinding136.grip.identity().hand!=hand)return PumpPoseCommit136::Invalid;
    const auto* lease=bodyLeases.find(hand);HandBodyState physical;Matrix local[19];bool warmed=false;
    if(!lease||!readNativeHandBody(hand,physical,local,warmed)||!warmed)return PumpPoseCommit136::Waiting;
    if(std::memcmp(local,expected,sizeof(local))||successfulHandSteps[side]!=handPhysicsSteps[side])return PumpPoseCommit136::Invalid;
    const bool previous=pumpSolidQuery136;pumpSolidQuery136=true;
    const auto clear=queryNativeHandShape(lease->epoch,pumpContactProxy129.world,field<void*>(reinterpret_cast<void*>(lease->body),0x130),physical.pose,side);
    pumpSolidQuery136=previous;if(clear!=ShapeQuery::Clear)return clear==ShapeQuery::Hit?PumpPoseCommit136::Blocked:PumpPoseCommit136::Invalid;
    // The release target was displaced out of the authored fore-end overlap.
    // Preserve that departure until the tracked hand itself is clear; clearing
    // the binding must not immediately drive the restored hand into the wood.
    if(!rigidMatrix(pumpBinding136.tracked))return PumpPoseCommit136::Invalid;
    const auto departure=subtract(heldPosition(physical.pose),heldPosition(pumpBinding136.tracked));
    handReleaseOffsets[side]={lease->epoch,lease->world,hand,departure};
    if(privatePumpCapture132())log("Native pump departure617: hand=%llu offset=(%g,%g,%g)",
        static_cast<unsigned long long>(hand),departure.x,departure.y,departure.z);
    const auto world=pumpContactProxy129.world;clearPumpBinding136();targetHistory[side].reset();handIdle[side].reset();invalidateContacts(field<void*>(world,0x240));
    if(privatePumpCapture132())log("Native pump restored136: hand=%llu own-pair-solid=1",static_cast<unsigned long long>(hand));
    return PumpPoseCommit136::Ready;
}
}
bool nativePumpDisplayCarrier353(){return pumpContactProxy129.borrowedCarrier&&pumpContactProxy129.body;}
bool nativePumpDisplayGrip353(){
    return pumpContactProxy129.borrowedCarrier&&pumpBinding136.grip.phase()!=PumpGripPhase136::Empty;
}
void releaseNativePumpDisplayGrip353(const char* reason){if(nativePumpDisplayGrip353())releasePumpBinding136(reason);}
// The display-only pump hand when this render could not re-take the travel:
// the authored grip on the drawn rail of the last sample, at the sampled travel.
bool readNativePumpDisplayHand353(Matrix& hand){
    const auto& b=pumpBinding136;
    if(!nativePumpDisplayGrip353()||b.grip.phase()!=PumpGripPhase136::Active||!b.drawnValid)return false;
    return b.grip.physicalTarget(b.closedDrawn,b.rearDrawn,std::clamp(b.parentValid?b.sampled:b.current,0.f,1.f),hand);
}
bool nativePumpGripInput136(uint64_t epoch,unsigned side,uint64_t hand){return side<2&&side==pumpSide136()&&hand&&pumpBinding136.grip.phase()!=PumpGripPhase136::Empty&&pumpBinding136.grip.identity().epoch==epoch&&pumpBinding136.grip.identity().hand==hand;}
bool nativePhysicalMechanismBusy139(uint64_t epoch,unsigned side){
    if(side>1||side!=pumpSide136()||pumpBinding136.grip.phase()==PumpGripPhase136::Empty||pumpBinding136.grip.identity().epoch!=epoch)return false;
    const auto& id=pumpBinding136.grip.identity();const auto* hand=bodyLeases.find(bodyLeases.at(side));
    return hand&&hand->id==id.hand&&hand->epoch==id.epoch&&hand->world==id.world;
}
uint64_t nativePumpFreezeKey(uint64_t epoch,unsigned side){
    if(pumpBinding136.grip.phase()!=PumpGripPhase136::Active||!nativePhysicalMechanismBusy139(epoch,side))return 0;
    return pumpBinding136.grip.identity().hand;
}
bool readNativePumpWithdrawal148(uint64_t epoch,Vec3& normal,Vec3& travel){
    normal=travel={};const auto& binding=pumpBinding136;
    if(physicsDepth||destructionDepth||binding.grip.identity().epoch!=epoch||!pumpBindingContext136())return false;
    Vec3 n=rotateVector(binding.closed,binding.releaseNormal);
    Vec3 axis=subtract({binding.rear.m[3],binding.rear.m[7],binding.rear.m[11]},
        {binding.closed.m[3],binding.closed.m[7],binding.closed.m[11]});
    if(!unit(n)||!unit(axis))return false;normal=n;travel=axis;return true;
}
bool readNativePumpGrip136(uint64_t epoch,unsigned& phase,uint64_t& revision,bool& authoredWarm){
    phase=0;revision=0;authoredWarm=false;
    const unsigned side=pumpSide136();if(side>1)return false;
    if(physicsDepth||destructionDepth||pumpContactProxy129.epoch!=epoch||pumpContactProxy129.ownerThread!=GetCurrentThreadId())return false;
    phase=static_cast<unsigned>(pumpBinding136.grip.phase());revision=pumpBinding136.grip.revision();
    if(phase){const auto* hand=bodyLeases.find(pumpBinding136.grip.identity().hand);Matrix authored[19];
        authoredWarm=hand&&hand->warmed&&toolHandPose(side,HandTool::ShotgunPump,authored)&&!std::memcmp(appliedLocal[side],authored,sizeof(authored));}
    return true;
}
// R24 diagnostic: the parts of nativePumpGripHeld136 / pumpOriginalHeld136 as bits
// (1 context, 2 interaction, 4 frame valid, 8 frame fresh, 16 same press held,
// 32 tracked, 64 not retained, 128 live, 256 not releasing).
unsigned nativePumpLiveBits136(){
    const unsigned side=pumpSide136();if(side>1)return 0;
    const auto& b=pumpBinding136;const auto& id=b.grip.identity();const auto now=GetTickCount64();
    const auto* state=scriptLifecycle();unsigned bits=0;
    if(pumpBindingContext136())bits|=1;
    if(state&&bvr_world_interaction_enabled(state))bits|=2;
    if(b.frameValid)bits|=4;
    if(now>=b.frameStamp&&now-b.frameStamp<=100)bits|=8;
    if(gripEdges[side].holding(id.hand,id.inputGeneration,id.press,now))bits|=16;
    if(handRequests[side].tracked)bits|=32;
    if(!handRequests[side].retainedSafe)bits|=64;
    if(b.grip.live(id,now,pumpOriginalHeld136()))bits|=128;
    if(b.grip.phase()!=PumpGripPhase136::Releasing)bits|=256;
    return bits;
}
bool nativePumpGripHeld136(uint64_t epoch,const EntityIdentity& gun){return pumpBinding136.grip.identity().epoch==epoch&&pumpBinding136.grip.identity().gun==gun&&
    pumpBinding136.grip.phase()!=PumpGripPhase136::Releasing&&pumpBinding136.grip.live(pumpBinding136.grip.identity(),GetTickCount64(),pumpOriginalHeld136());}
// R30 row 6 (user on 1327: "The shotgun pump still lerps behind ... remove all
// traces of that in the code if you have to"; tr-pumpswing on 1340: the drawn
// slide and the pump hand trailed the pump controller by up to 18.5 mm along
// the rail, the travel being a 60 Hz value from a one-step-old sample). At each
// RENDER, in the pump hand's pass (after the gun hand's), the travel is taken
// again from THIS render's pump controller against the rail of the gun AS
// DRAWN this render (this render's held correction x the gun's last physics
// frame), with the same target/motion arithmetic as the step. Returns the pump
// hand's drawn pose and the absolute world position of the slide at that
// travel. Display only: the script's travel
// (detents, shell feed, native effects) and the physical bodies are unchanged.
bool renderNativePumpPresentation(uint64_t epoch,unsigned side,const Matrix& controller,Matrix& hand,Vec3& slidePosition){
    slidePosition={};
    auto& binding=pumpBinding136;
    static unsigned lastWhy=0,reports=0;
    auto fail=[&](unsigned why){if(why!=lastWhy&&reports<24&&log){++reports;log("Pump render travel refused: why=%u phase=%u",why,unsigned(binding.grip.phase()));}lastWhy=why;return false;};
    if(side!=pumpSide136()||side>1)return fail(1);
    if(physicsDepth||destructionDepth||binding.grip.phase()!=PumpGripPhase136::Active||binding.grip.identity().epoch!=epoch)return fail(2);
    if(!binding.parentValid||GetTickCount64()-binding.sampleStamp>100)return fail(3);
    if(!rigidMatrix(controller))return fail(4);
    // The gun drawn on its hand this render. R35: when this render drew the gun
    // at its Newton pose (no shift applied), that pose is what the player sees:
    // the slide and pump hand are drawn on it (was: no render travel, the hand
    // left at its physical body).
    Matrix correction;if(!heldRenderAppliedCorrection(epoch,1-side,correction))correction=identity();
    // The j_pump parent bone frame carries the mesh's scale (it is never rigid);
    // pumpHandTravel136 takes it through weaponSocketFrame. Only the correction is rigid.
    if(!rigidMatrix(correction))return fail(6);
    // R30 (tr-pumpswing on 1346: 9.4 mm along the rail left): the correction is
    // relative to the gun's Newton pose NOW; a physics step may have run since the
    // script read the parent frame. Carry the parent along with the gun frame body
    // from that sample to now, then onto the drawn gun.
    // (currentCarrierMechanism needs a script scope; a render has none: same checks here.)
    const WeaponAssembly* carrier=nullptr;
    for(const auto& a:weaponAssemblies)
        if(a.world&&a.identity==binding.grip.identity().gun&&a.kind==1&&nativeHandWorldReady(epoch,a.world)&&weaponAssemblyLive(a)){carrier=&a;break;}
    if(!carrier||!getBodyMatrix||carrier->frame>=carrier->count||!carrier->bodies[carrier->frame].raw)return fail(11);
    Matrix frameNow;
    {float values[16]{};getBodyMatrix(carrier->bodies[carrier->frame].raw,values);
     for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)frameNow.m[r*4+c]=values[c*4+r];}
    if(!rigidifyNearRigid(frameNow))return fail(12);
    Matrix stepped=multiply(frameNow,inverseRigid(binding.frameAtSample));if(!rigidifyNearRigid(stepped))return fail(13);
    const Matrix drawnParent=multiply(multiply(correction,stepped),binding.parentPhysics);
    Matrix closed,rear;if(!pumpHandTravel136(appliedFits[side],drawnParent,closed,rear))return fail(7);
    float travel=binding.sampled;
    if(!binding.grip.displayTravel(closed,rear,controller,travel))return fail(8);
    if(!binding.grip.physicalTarget(closed,rear,travel,hand))return fail(10);
    lastWhy=0;
    Matrix slideLocal;
    if(!shotgunPumpPose(travel,slideLocal))return fail(14);
    slidePosition=heldPosition(multiply(drawnParent,slideLocal));
    return finite(slidePosition)&&rigidMatrix(hand);
}
bool sampleNativePumpGrip136(uint64_t epoch,const EntityIdentity& gun,const Matrix& parentPhysics,float current,bool eligible,float& position){
    const unsigned side=pumpSide136();if(side>1){position=current;return false;}
    // R29 (user on 1327: "The shotgun pump still lerps behind ... why does it
    // still displace a lot when moving?"; R27 row B3, never fixed): the slide's
    // rail was taken from the gun's PHYSICS pose, which trails the controller,
    // while the gun is DRAWN on the controller (held render shift). The travel
    // read from the pump hand therefore carried the gun's lag along the barrel.
    // The TRAVEL is now read on the gun as drawn (the physics pose moved by
    // the last render's correction of the hand that holds it). The physical
    // pump hand is still driven on the physics rail (binding.closed/rear), and
    // drawn with the gun's correction (native_hands).
    const Matrix& parent=parentPhysics;
    Matrix drawnParent=parentPhysics;
    // R30 (1343 log, CONFIRMED): the parent bone frame carries the mesh scale, so
    // the old `rigidMatrix(moved)` test always failed and this R29 correction never
    // applied. Only the correction must be rigid (pumpHandTravel136 normalises).
    {Matrix drawn;if(heldRenderLastCorrection(epoch,1-side,drawn)&&rigidMatrix(drawn))drawnParent=multiply(drawn,parentPhysics);}
    position=current;const auto* state=scriptLifecycle();const auto ticket=bodyLeases.at(side);const auto* lease=bodyLeases.find(ticket);auto& binding=pumpBinding136;const auto& proxy=pumpContactProxy129;
    if(physicsDepth||destructionDepth||!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||!lease||lease->epoch!=epoch||
       !proxy.body||proxy.retiring||proxy.epoch!=epoch||proxy.gun!=gun||proxy.ownerThread!=GetCurrentThreadId()||
       lease->world!=reinterpret_cast<uintptr_t>(proxy.world)||!std::isfinite(current)||current<0||current>1)return false;
    // R87 (pump_grab_priority.h): the script's current permission, read by the direct-grab dispatch.
    pumpPermit136={epoch,gun,eligible?GetTickCount64():0};
    Matrix closed,rear;if(!pumpHandTravel136(appliedFits[side],parent,closed,rear))return false;
    binding.closed=closed;binding.rear=rear;binding.current=current;binding.frameStamp=GetTickCount64();binding.frameValid=true;
    {Matrix c,r;binding.drawnValid=pumpHandTravel136(appliedFits[side],drawnParent,c,r);
     if(binding.drawnValid){binding.closedDrawn=c;binding.rearDrawn=r;}else{binding.closedDrawn=closed;binding.rearDrawn=rear;}}
    binding.approachUp={parent.m[1],parent.m[5],parent.m[9]};
    if(!unit(binding.approachUp))return false;
    if(binding.grip.phase()!=PumpGripPhase136::Empty){
        if(binding.grip.identity().epoch!=epoch||binding.grip.identity().gun!=gun||binding.grip.identity().hand!=ticket)return false;
        if(!eligible)releasePumpBinding136("native-script-denial");
        if(!nativePumpGripHeld136(epoch,gun))return false;
        HandBodyState physical;Matrix local[19];bool warmed=false;
        if(!readNativeHandBody(ticket,physical,local,warmed)||!warmed)return true;
        Matrix authored[19];if(!toolHandPose(side,HandTool::ShotgunPump,authored))return false;
        if(!std::memcmp(local,authored,sizeof(local))&&binding.grip.phase()==PumpGripPhase136::Aligning){
            if(privatePumpCapture132()&&binding.alignmentReports<8){
                Matrix wanted;
                if(binding.grip.target(closed,rear,binding.tracked,wanted)){
                    ++binding.alignmentReports;
                    const Vec3 delta=subtract({physical.pose.m[3],physical.pose.m[7],physical.pose.m[11]},
                        {wanted.m[3],wanted.m[7],wanted.m[11]});
                    const auto rotation=worldRotationVector(physical.pose,wanted);
                    int query=-1;
                    if(binding.alignmentReports==1){
                        auto* wrapper=reinterpret_cast<void*>(lease->body);
                        pumpFinalPlacementDiagnostic=true;
                        query=int(queryNativeHandShape(epoch,proxy.world,field<void*>(wrapper,0x130),wanted,side));
                        pumpFinalPlacementDiagnostic=false;
                    }
                    log("Pump final alignment: sample=%u delta=(%g,%g,%g) rotation=(%g,%g,%g) goalQuery=%d",
                        binding.alignmentReports,delta.x,delta.y,delta.z,rotation.x,rotation.y,rotation.z,query);
                    NativeHandTouch touches[128];unsigned count=0;
                    if(readNativeHandTouches(ticket,handPhysicsSteps[side],touches,count)){
                        for(const auto& assembly:weaponAssemblies){
                            if(assembly.world!=proxy.world||assembly.identity!=gun||!assembly.committed)continue;
                            for(unsigned part=0;part<assembly.count;++part){
                                for(unsigned i=0;i<count;++i)if(touches[i].body==assembly.bodies[part].wrapper){
                                    Matrix frame;if(!carrierPartPose(assembly,part,frame))break;
                                    const auto localPoint=transform(inverseRigid(frame),touches[i].position);
                                    log("Pump approach contact: sample=%u part=%u local=(%g,%g,%g)",
                                        binding.alignmentReports,part,localPoint.x,localPoint.y,localPoint.z);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if(binding.grip.activate(lease->revision,GetTickCount64(),closed,rear,binding.tracked,physical.pose)){
                targetHistory[side].reset();handIdle[side].reset();
                if(privatePumpCapture132())log("Native pump active136: hand=%llu position=%g",static_cast<unsigned long long>(ticket),current);
            }
        }
        if(binding.grip.phase()==PumpGripPhase136::Active){
            Matrix requested=physical.pose;
            Matrix closedDrawn=closed,rearDrawn=rear;
            if(!pumpHandTravel136(appliedFits[side],drawnParent,closedDrawn,rearDrawn)){closedDrawn=closed;rearDrawn=rear;}
            if(proxy.borrowedCarrier){
                // This is only a motor proposal. Script detents separately
                // require actual pump/receiver travel before native effects.
                // R29: the controller against the DRAWN rail (see above).
                if(!binding.trackedStamp||GetTickCount64()<binding.trackedStamp||
                   GetTickCount64()-binding.trackedStamp>100||
                   !binding.grip.displayTravel(closedDrawn,rearDrawn,binding.tracked,position))return false;
            } else {
                binding.grip.motion(closedDrawn,rearDrawn,requested,current,position);
            }
            binding.parentValid=false;
            if(auto* carrier=currentCarrierMechanism(epoch,gun,1)){Matrix frameNow;
                {float values[16]{};getBodyMatrix(carrier->bodies[carrier->frame].raw,values);
                 for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)frameNow.m[r*4+c]=values[c*4+r];}
                if(rigidifyNearRigid(frameNow)){
                    binding.parentPhysics=parentPhysics;binding.frameAtSample=frameNow;binding.sampled=position;
                    binding.sampleStamp=GetTickCount64();binding.parentValid=true;}}
        }
        return true;
    }
    // R30 DIAGNOSTIC (r30w2: the pump regrab failed with the press 6.5 cm from the
    // slide, inside the zone): which check refuses a FRESH press (one in the 200 ms
    // catch), logged when the reason changes, bounded.
    float zoneMm=-1;
    auto refuse=[&](unsigned why){
        static unsigned reports=0;
        // R36 (user on 1404: "I can't grip the slide if my palm [is] directly on the slide"; the log
        // showed only two refusals because only a CHANGED reason was logged): every refused fresh
        // press is logged (bounded), with the palm's distance to the slide's zone.
        static uint64_t lastPress=0;const int64_t pressNow=gripEdges[side].catchPress(ticket,GetTickCount64());
        if(pressNow!=0&&uint64_t(pressNow)!=lastPress&&reports<40&&log){++reports;lastPress=uint64_t(pressNow);
            log("Pump acquisition refused: side=%u why=%u zoneMm=%.1f eligible=%d warmed=%d held=%d grips=%d intent=%d tracked=%d retained=%d ready=%u reachMm=%.1f trackedMm=%.1f",side,why,zoneMm,
                eligible,lease->warmed,gameplayHolds[side].body!=0,heldGrips.at(side)!=nullptr,grabIntent.busy(),handRequests[side].tracked,handRequests[side].retainedSafe,
                why==2?pumpReadyWhy129:0u,why==2?pumpReadyReachMm129:-1.f,why==2?pumpReadyTrackedMm129:-1.f);}
        return false;};
    if(!eligible||!lease->warmed||gameplayHolds[side].body||heldGrips.at(side)||grabIntent.busy()||grabOwnerPreparation.reservation||
       !handRequests[side].tracked||handRequests[side].retainedSafe)return refuse(1);
    if(!nativePumpContactReady129(epoch,gun,parent))return refuse(2);
    HandBodyState physical;Matrix local[19];bool warmed=false;if(!readNativeHandBody(ticket,physical,local,warmed)||!warmed)return refuse(3);
    // 1134 headset report: an exact fore-end manifold plus a 69-degree hand
    // match was rarely met by a real grip. Alyx-style reach: touching the
    // slide, or the hand within the pump zone (9 cm default) of the authored
    // pump grip at the slide's current travel, takes it; the authored pump pose
    // then aligns the hand. R17 (user 2026-11-11): "the hand" is the hand root,
    // the palm or any fingertip, whichever is nearest; the radius is
    // GripTune::PumpZone (the zone "Show grip zones" draws).
    // R24: the zone is centred on the slide (proxy.slide, the fore-end's bounds
    // centre at its current travel), so its radius matches the slide the user
    // sees. Readiness above already proved the zone or a touch.
    Vec3 point,normal;const bool touching=pumpSurfaceTouch136(point,normal);
    if(!touching){
        // R27: the zone is a tube round the slide's long axis (pumpZonePoint129).
        // R29: measured against the DRAWN slide (as pumpZoneReach129): hand points are
        // mapped into the Newton gun's frame by the holding hand's last render shift.
        Matrix drawn=identity(),back=identity();
        if(heldRenderLastCorrection(epoch,1-side,drawn)&&rigidMatrix(drawn))back=inverseRigid(drawn);
        const Vec3 rootPoint=transform(back,{physical.pose.m[3],physical.pose.m[7],physical.pose.m[11]});
        point=pumpZonePoint129(rootPoint);
        Vec3 offset=subtract(rootPoint,point);
        HandPoints hand;float nearest=-1.f;
        if(readNativeHandPoints(epoch,side,hand)){
            for(auto& handPoint:hand.point)handPoint=transform(back,handPoint);
            const int chosen=hand.select(point,-1,nearest);
            if(chosen>=0){
                const Vec3 section=pumpZonePoint129(hand.point[chosen]);
                const Vec3 candidate=subtract(hand.point[chosen],section);
                if(dot(candidate,candidate)<dot(offset,offset)){offset=candidate;point=section;}
            }
        }
        zoneMm=std::sqrt(dot(offset,offset))*1000.f;
        if(dot(offset,offset)>gripTune(GripTune::PumpZone)*gripTune(GripTune::PumpZone)){
            // R87 (pump_grab_priority.h pumpBlockedTrackedReach): the physical hand is held back by this
            // shotgun; the tracked hand root in the zone reaches the slide.
            float trackedReach=-1.f;
            if(!pumpBlockedTrackedReach129(epoch,side,ticket,trackedReach))return refuse(4);
            const Vec3 trackedRoot=transform(back,heldPosition(handRequests[side].target));
            point=pumpZonePoint129(trackedRoot);offset=subtract(trackedRoot,point);zoneMm=trackedReach*1000.f;
        }
        normal=offset;if(!unit(normal))normal=binding.approachUp;
    }
    NativeHandPressIdentity press;if(!readNativeHandPressIdentity(ticket,press)||press.consumed)return refuse(5);
    // R24 (user: "two-handing must be grip-only, with no automatic grip"): only a
    // grip press that began within the 200 ms curl catch while in the zone takes
    // the slide. A grip already held when the hand arrives never acquires it.
    if(gripEdges[side].catchPress(ticket,GetTickCount64())!=press.press)return refuse(6);
    const auto edge=readNativeHandGripEdge(ticket,press.step);
    const bool claimed=edge==press.press?consumeNativeHandGripEdge(ticket,press.step,edge):gripEdges[side].claimProcessedSource(ticket,press.inputGeneration,press.press,GetTickCount64());
    if(!claimed||!readNativeHandPressIdentity(ticket,press)||!press.consumed)return refuse(7);
    const PumpGripIdentity136 id{epoch,lease->world,ticket,press.inputGeneration,press.press,gun};
    // handRequests contains the solid departure target; the mechanism's input
    // reference must stay in the raw controller frame used by drivePumpBinding.
    auto tracked=handRequests[side].target;
    auto& departure=handReleaseOffsets[side];
    const bool departing=departure.hand==ticket&&departure.epoch==epoch&&departure.world==lease->world;
    if(departing){tracked.m[3]-=departure.applied.x;tracked.m[7]-=departure.applied.y;tracked.m[11]-=departure.applied.z;}
    if(!binding.grip.begin(id,press,lease->revision,GetTickCount64(),closed,rear,tracked,current))return refuse(8);
    // R35: display-only grip, Active at once on the drawn rail (see activateDisplay).
    if(proxy.borrowedCarrier&&!binding.grip.activateDisplay(binding.closedDrawn,binding.rearDrawn,tracked)){
        clearPumpBinding136();return refuse(9);
    }
    if(departing)departure={};
    binding.tracked=tracked;binding.trackedStamp=GetTickCount64();binding.releaseLocal=multiply(inverseRigid(closed),physical.pose);
    const Vec3 direction=subtract({physical.pose.m[3],physical.pose.m[7],physical.pose.m[11]},point);if(dot(normal,direction)<0)normal={-normal.x,-normal.y,-normal.z};
    binding.releaseNormal=rotateVector(inverseRigid(closed),normal);targetHistory[side].reset();handIdle[side].reset();invalidateContacts(field<void*>(proxy.world,0x240));
    // R37 U2 L9 (1421: "Pump render travel refused: why=3" after every grant): the render's slide
    // sample is seeded at the grant (the slide where the script placed it this update), so the
    // first render draws the slide and hand at this render's controller travel, not at a stale
    // sample from before the grip.
    if(auto* carrier=currentCarrierMechanism(epoch,gun,1)){Matrix frameNow;
        {float values[16]{};getBodyMatrix(carrier->bodies[carrier->frame].raw,values);
         for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)frameNow.m[r*4+c]=values[c*4+r];}
        if(rigidifyNearRigid(frameNow)){
            binding.parentPhysics=parentPhysics;binding.frameAtSample=frameNow;binding.sampled=current;
            binding.sampleStamp=GetTickCount64();binding.parentValid=true;}}
    // R37 U2 row 3: arm the two-hand aim. The axis is the direction from the primary hand's
    // (unaimed) target to this controller, in the primary hand's frame: the gun keeps its
    // current relation to that line, so the grant itself never turns it.
    {const unsigned p=1-side;Vec3 axis{},line{};binding.aimValid=false;binding.aimPrimary=2;
     const bool armed=p<2&&gameplayHolds[p].body&&!gameplayHolds[p].releasePending&&gameplayHolds[p].epoch==epoch&&
         gameplayHolds[p].semantic.entityID==gun&&handRequests[p].tracked&&!handRequests[p].retainedSafe&&
         nativePumpControllerLine(epoch,p,line)&&
         twoHandAimAxis(handRequests[p].target,heldAdd(heldPosition(handRequests[p].target),line),axis);
     if(armed){binding.aimAxis=axis;binding.aimPrimary=p;binding.aimValid=true;binding.primaryRaw=handRequests[p].target;binding.primaryRawStamp=GetTickCount64();}
     static unsigned aimReports=0;
     if(log&&aimReports++<32){const Vec3 d=subtract(heldPosition(tracked),heldPosition(handRequests[p<2?p:0].target));
         log("Two-hand aim armed: primary=%u armed=%d axis=(%.3f,%.3f,%.3f) distance=%.3f",p,int(armed),axis.x,axis.y,axis.z,std::sqrt(dot(d,d)));}}
    // R35: no physical approach/retreat for the display-only grip (the former
    // borrowed-carrier acquisition retreat moved the hand body onto the slide).
    static unsigned grants=0;
    // R24: bounded release log (the 1269 session could not show whether the pump was ever taken).
    if(log&&(privatePumpCapture132()||grants++<32))log("Native pump grant136: hand=%llu press=%lld generation=%llu revision=%llu",static_cast<unsigned long long>(ticket),static_cast<long long>(press.press),static_cast<unsigned long long>(press.inputGeneration),static_cast<unsigned long long>(lease->revision));
    return true;
}
PumpPoseCommit136 stageNativePumpPose136(uint64_t hand,unsigned fit,bool requestedPump,const Matrix (&desired)[19]){
    const unsigned side=pumpSide136();if(side>1)return PumpPoseCommit136::None;
    auto& binding=pumpBinding136;if(!nativePumpGripInput136(binding.grip.identity().epoch,side,hand))return PumpPoseCommit136::None;
    if(!pumpBindingContext136())return PumpPoseCommit136::Invalid;
    if(!requestedPump)releasePumpBinding136("presenter-tool-change");
    const bool restoring=binding.grip.phase()==PumpGripPhase136::Releasing;
    if(restoring&&requestedPump)return PumpPoseCommit136::Waiting;
    if(!restoring){Matrix authored[19];if(!toolHandPose(side,HandTool::ShotgunPump,authored)||std::memcmp(authored,desired,sizeof(authored)))return PumpPoseCommit136::Invalid;}
    if(restoring){
        if(!binding.restorePlanned151){
            const auto* lease=bodyLeases.find(hand);if(!lease||!lease->warmed)return PumpPoseCommit136::Waiting;
            if(lastHandDisplayTime>0&&binding.lastRestoreSample==lastHandDisplayTime)return PumpPoseCommit136::Waiting;
            binding.lastRestoreSample=lastHandDisplayTime;
            MechanismHandSweep136 sweep;
            if(!sweep.initialize(fit,appliedLocal[side],desired))return PumpPoseCommit136::Invalid;
            auto* world=reinterpret_cast<void*>(lease->world);
            auto* guard=pumpPoseGuard136(world,fit,sweep,1.f);if(!guard)return PumpPoseCommit136::Invalid;
            MechanismHandEnvelope160 envelope;
            if(!envelope.initialize(fit,sweep)){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,guard);return PumpPoseCommit136::Invalid;}
            // Each box encloses one part's complete guarded trajectory. The
            // union preserves clear gaps between fingers, unlike one hand AABB.
            void* envelopeParts934[24]{};unsigned envelopeCount934=0;
            for(unsigned part=0;part<24;++part){
                const auto dimensions=envelope.partDimensions(part);const auto offset=envelope.partOffset(part);
                auto* shape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&offset);
                if(!shape)break;envelopeParts934[envelopeCount934++]=shape;
            }
            void* entire=nullptr;
            if(envelopeCount934==24){const ShapeVector vector{envelopeParts934,envelopeParts934+24,envelopeParts934+24};
                entire=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&vector);}
            if(!entire)for(unsigned i=0;i<envelopeCount934;++i)reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,envelopeParts934[i]);
            if(!entire){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,guard);return PumpPoseCommit136::Invalid;}
            const bool previous=pumpSolidQuery136;pumpSolidQuery136=true;
            const bool capturePrevious932=privatePumpPair932;
            static const bool captureEnabled932=GetEnvironmentVariableW(L"BUNKER_VR_MORPH_PAIR_CAPTURE",nullptr,0)>0;
            privatePumpPair932=captureEnabled932&&privatePumpCapture132();
            if(privatePumpPair932&&binding.restoreProbe==0){
                log("Private pump sweep932: fit=%u steps=%u normal=(%.9g,%.9g,%.9g)",fit,sweep.steps(),binding.releaseNormal.x,binding.releaseNormal.y,binding.releaseNormal.z);
                pumpTargetMatrix138("closed932",binding.closed);pumpTargetMatrix138("release-local932",binding.releaseLocal);
                for(unsigned bone=0;bone<19;++bone){
                    log("Private pump sweep932 bone=%u",bone);
                    pumpTargetMatrix138("from932",appliedLocal[side][bone]);pumpTargetMatrix138("to932",desired[bone]);
                }
            }
            float selected=.025f;unsigned tested=0;
            // Same recorded outward normal, nearest checked bounded endpoint.
            // No timer/filter/servo change and no body/transform assignment.
            for(unsigned end=std::min(21u,binding.restoreProbe+2u);binding.restoreProbe<end;){
                const unsigned i=binding.restoreProbe++;
                const float distance=.025f+.005f*i;
                auto local=binding.releaseLocal;
                local.m[3]+=binding.releaseNormal.x*distance;local.m[7]+=binding.releaseNormal.y*distance;local.m[11]+=binding.releaseNormal.z*distance;
                const auto result=queryNativeHandShape(lease->epoch,world,guard,multiply(binding.closed,local),side);++tested;
                if(result==ShapeQuery::Clear){
                    const auto full=queryNativeHandShape(lease->epoch,world,entire,multiply(binding.closed,local),side);
                    if(privatePumpCapture132())log("Native pump full morph160: hand=%llu distance=%g finalClear=1 envelope=%u intervals=%u",
                        static_cast<unsigned long long>(hand),distance,static_cast<unsigned>(full),sweep.steps());
                    if(full==ShapeQuery::Clear){selected=distance;binding.restoreClear151=true;break;}
                    if(full==ShapeQuery::Invalid){binding.restoreProbe=21;break;}
                }
                if(result==ShapeQuery::Invalid){binding.restoreProbe=21;break;}
            }
            privatePumpPair932=capturePrevious932;
            pumpSolidQuery136=previous;reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,entire);
            reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,guard);
            // This finite search advances real release work before any shape
            // revision can occur. Repeated probes cannot renew the stall clock.
            binding.grip.acknowledgeReleasePlan(binding.restoreProbe,GetTickCount64());
            if(!binding.restoreClear151&&binding.restoreProbe<21)return PumpPoseCommit136::Waiting;
            binding.restorePlanned151=true;binding.restoreRetreat151=selected;std::memcpy(binding.restoreGoal151,desired,sizeof(binding.restoreGoal151));
            if(privatePumpCapture132())log("Native pump restore plan151: hand=%llu clear=%d retreat=%g tested=%u frozen=1",
                static_cast<unsigned long long>(hand),binding.restoreClear151,selected,tested);
        }
        if(std::memcmp(binding.restoreGoal151,desired,sizeof(binding.restoreGoal151)))return PumpPoseCommit136::Invalid;
        if(!binding.restoreClear151)return PumpPoseCommit136::Blocked;
    }
    if(!restoring&&pumpContactProxy129.borrowedCarrier&&lastHandDisplayTime>0){
        if(binding.lastPumpSample==lastHandDisplayTime)return PumpPoseCommit136::Waiting;
        binding.lastPumpSample=lastHandDisplayTime;
    }
    const auto result=pumpPoseIncrement136(hand,fit,desired,restoring);
    if(!restoring&&(result==PumpPoseCommit136::Ready||result==PumpPoseCommit136::Complete)){
        if(pumpContactProxy129.borrowedCarrier&&binding.acquisitionRetreat>0){
            binding.approachBest=.125f;binding.approachStarted=true;
        }
        binding.acquisitionRetreat=0;
    }
    if(restoring&&result==PumpPoseCommit136::Ready){
        return finishPumpRestoration139(hand,desired);
    }
    return result;
}
