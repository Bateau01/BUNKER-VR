// Engine thread after the outer Newton step. Never replace a body/lease just
// to change hand size: joints, pending input and the held object belong to it.
void stepWorldSize(void* world){
    const auto* life=scriptLifecycle();
    if(!life||!bvr_world_ready(life)||!nativeHandWorldReady(life->epoch,world))return;
    const bool changing=requestedGameplayMetric.unitsPerMetre!=gameplayMetric.unitsPerMetre&&
        !grabIntent.busy()&&!grabOwnerPreparation.reservation&&!remotePulls[0].active()&&
        !remotePulls[1].active()&&scriptWorldScaleSafe(life->epoch);
    const auto metric=changing?requestedGameplayMetric:gameplayMetric;
    const float target[2]={metric.handGeometry(authoredScaleHand(life->epoch,0)),
                           metric.handGeometry(authoredScaleHand(life->epoch,1))};
    if(target[0]==metricHandFits.scale[0]&&target[1]==metricHandFits.scale[1]){
        gameplayMetric=metric;return;
    }
    const auto module=GetModuleHandleW(L"Newton.dll");
    static const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    static const auto setMass=procedure<void (*)(const void*,float,float,float,float)>(module,"NewtonBodySetMassMatrix");
    static const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    static const auto setCOM=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetCentreOfMass");
    if(!getMass||!setMass||!getCOM||!setCOM)return;
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    const float previous[2]={metricHandFits.scale[0],metricHandFits.scale[1]};
    struct Replacement {void* wrapper=nullptr;void* raw=nullptr;void* shape=nullptr;} next[2];
    // Avoid allocating compounds every physics step if the larger hand would
    // currently enter a solid object. Only the same request is throttled.
    struct Retry {uint64_t epoch=0,after=0;float target[2]{};};
    static Retry retry;
    const auto now=GetTickCount64();
    if(retry.epoch==life->epoch&&now<retry.after&&target[0]==retry.target[0]&&target[1]==retry.target[1])return;
    bool ready[2]{true,true};
    for(unsigned side=0;side<2;++side){
        if(previous[side]==target[side])continue;
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(!lease)continue;
        if(lease->world!=reinterpret_cast<uintptr_t>(world)||!lease->warmed||lease->epoch!=life->epoch){ready[side]=false;continue;}
        auto& entry=next[side];entry.wrapper=reinterpret_cast<void*>(lease->body);
        entry.raw=field<void*>(entry.wrapper,0x2b8);
        HandBodyState current;
        if(!entry.raw||!handJoints[side].snapshot(current)){ready[side]=false;continue;}
        Vec3 extent;
        metricHandFits.set(side,target[side]);
        entry.shape=createNativeHandShape(life->epoch,appliedFits[side],world,appliedLocal[side],extent);
        ready[side]=entry.shape&&(target[side]<=previous[side]||
            queryNativeHandShape(life->epoch,world,entry.shape,current.pose,side)==ShapeQuery::Clear);
        metricHandFits.set(side,previous[side]);
    }
    if(!ready[0]||!ready[1]){
        retry={life->epoch,now+100,{target[0],target[1]}};
        for(unsigned side=0;side<2;++side)if((changing||!ready[side])&&next[side].shape)destroy(world,next[side].shape);
        // World size commits atomically. At an unchanged size each grip owns
        // its own transition, even when the other hand can't expand yet.
        if(changing)return;
    }else retry={};
    bool committed=false;
    for(unsigned side=0;side<2;++side){
        if(!ready[side]||previous[side]==target[side])continue;
        committed=true;
        auto& entry=next[side];
        discardCandidate(side);discardFingerQueries(side);clearMechanismFingers(side);
        if(entry.shape){
            float mass=0,inertia[3]{},center[4]{};
            getMass(entry.raw,&mass,&inertia[0],&inertia[1],&inertia[2]);getCOM(entry.raw,center);
            reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_body_set_shape)(entry.wrapper,entry.shape);
            setCOM(entry.raw,center);setMass(entry.raw,mass,inertia[0],inertia[1],inertia[2]);
        }
        metricHandFits.set(side,target[side]);contactVisual[side].reset();
    }
    if(committed&&!++touchRevision)++touchRevision;
    gameplayMetric=metric;
    if(changing&&log)log("World size: epoch=%llu unitsPerMetre=%g handScale=%g/%g",static_cast<unsigned long long>(life->epoch),
        metric.unitsPerMetre,target[0],target[1]);
}
