// Included in script_bridge's owner-thread namespace after native dispatch.
struct RoomscaleFrame {
    uint64_t epoch=0,generation=0,stamp=0;int64_t prediction=0;
    Vec3 head{},reference{};Matrix basis=identity();
} roomscaleFrame;
RoomscaleRequest roomscaleRequest;
bool roomscaleConstrained=false;
bool roomscalePreference=true;
struct RoomscaleRebase {uint64_t epoch=0,generation=0;Vec3 local{};bool pending=false;} roomscaleRebase;
Vec3 roomscaleVelocity{};uint64_t roomscaleVelocityStamp=0;
int64_t roomscalePreviousPrediction=0;uint64_t roomscalePreviousGeneration=0,roomscalePreviousEpoch=0;
void suspendRoomscale() {
    roomscaleRequest.suspend();roomscaleVelocity={};roomscaleVelocityStamp=0;
    roomscalePreviousPrediction=0;roomscaleConstrained=false;
    // A committed move still needs its presentation rebase after a short
    // pause. Epoch/generation checks retire it on an actual reference change.
}
bool configureWorldSize(unsigned percent){
    return allowed()&&WorldMetric::fromPercent(percent,requestedGameplayMetric);
}
bool configureRoomscale(bool enabled){
    if(!allowed())return false;
    if(roomscalePreference!=enabled){roomscalePreference=enabled;suspendRoomscale();}
    return true;
}
bool roomscaleEnabled(){return allowed()&&roomscalePreference;}
bool roomscaleStep(uint64_t token,void* player,void* world,bool permitted,Vec3* accepted) {
    if(accepted)*accepted={};
    const auto now=GetTickCount64();
    if(!accepted||!permitted||!roomscalePreference||!interaction()||token!=lifecycle.epoch||
       roomscaleFrame.epoch!=token||roomscaleFrame.generation!=controllerGeneration||
       now<roomscaleFrame.stamp||now-roomscaleFrame.stamp>100){suspendRoomscale();return false;}
    if(roomscaleRebase.pending)return false;
    if(roomscalePreviousGeneration!=roomscaleFrame.generation||roomscalePreviousEpoch!=token){
        roomscalePreviousPrediction=0;roomscalePreviousGeneration=roomscaleFrame.generation;roomscalePreviousEpoch=token;
    }
    const int64_t previous=roomscalePreviousPrediction;
    if(roomscaleFrame.prediction>previous){
        roomscalePreviousPrediction=roomscaleFrame.prediction;
        roomscaleVelocity={};roomscaleVelocityStamp=now;
    }
    const auto retireReach=[now](const char* reason){
        clearBackpackReach();
        // R87: the first 32, then at most one line per 2 s carrying the count
        // since the last line (the 1783 headset log hit the old 32 cap).
        static unsigned reports=0,suppressed=0;static uint64_t last=0;
        if(reports<32||(reports<512&&now-last>=2000)){
            ++reports;last=now;log("Backpack reach reset: %s (suppressed since last=%u)",reason,suppressed);suppressed=0;
        }else ++suppressed;
    };
    RoomscaleRequest::Ticket ticket;Vec3 request;bool headJump=false;
    if(!roomscaleRequest.sample(token,roomscaleFrame.generation,uint64_t(roomscaleFrame.prediction),now,
       roomscaleFrame.head,roomscaleFrame.reference,roomscaleFrame.basis,gameplayMetric.unitsPerMetre,true,ticket,request,&headJump)){
        if(headJump){roomscaleConstrained=false;retireReach("tracking displacement");}
        return false;
    }
    Vec3 delta;
    const bool moved=moveNativeRoomscale(token,player,world,request,delta);
    const bool constrained=!moved||std::hypot(request.x-delta.x,request.z-delta.z)>.005f;
    if(constrained&&!roomscaleConstrained)retireReach("native constraint");
    roomscaleConstrained=constrained;
    if(!moved){
        Vec3 unused;roomscaleRequest.acknowledge(ticket,{},unused);roomscaleVelocity={};return false;
    }
    Vec3 local;
    if(!roomscaleRequest.acknowledge(ticket,delta,local)){
        // Native fit checks this exact acceptance bound before committing.
        log("Roomscale receipt invariant failed: epoch=%llu",static_cast<unsigned long long>(token));
        suspendRoomscale();return false;
    }
    *accepted=delta;
    {   // r87a60 diagnostic: roomscale's own capsule moves (bounded), to separate them from pushes.
        static unsigned reports=0;
        if(std::hypot(delta.x,delta.z)>.005f&&reports<200){++reports;log("Roomscale moved capsule: mm=%.1f",std::hypot(delta.x,delta.z)*1000);}
    }
    if(std::hypot(local.x,local.z)>.000001f)roomscaleRebase={token,roomscaleFrame.generation,local,true};
    const double dt=double(roomscaleFrame.prediction-previous)*1e-9;
    roomscaleVelocity=previous>0&&dt>0&&dt<=.1?Vec3{float(delta.x/dt),0,float(delta.z/dt)}:Vec3{};
    roomscaleVelocityStamp=now;return true;
}
// Walk-animation deadband (1078 headset defect #8). Head pitch translates the
// eyes several centimetres; even with the pivot correction, small leans and
// postural sway must not switch the native body from Idle to Walk (above
// 0.1 m/s), whose entry lowers the camera socket 10-19 cm. Only sustained real
// walking (filtered speed above 0.25 m/s for 150 ms) reaches the animation and
// foot-speed consumers; release below 0.15 m/s for 250 ms. The collision-
// checked body translation itself is unchanged.
struct RoomscaleWalkGate {float filtered=0;uint64_t last=0,above=0,below=0;bool walking=false;} roomscaleWalkGate;
void readRoomscaleVelocity(Vec3* result){
    if(!result)return;
    const auto now=GetTickCount64();
    const Vec3 raw=roomscalePreference&&interaction()&&now>=roomscaleVelocityStamp&&now-roomscaleVelocityStamp<=100?roomscaleVelocity:Vec3{};
    auto& g=roomscaleWalkGate;
    // R88l: raw is the native capsule move in game units/s; the deadband is in
    // real metres/s, so divide by the world-size scale (1 at 100%).
    const float unitsPerMetre=gameplayMetric.unitsPerMetre>0.f?gameplayMetric.unitsPerMetre:1.f;
    const float speed=std::hypot(raw.x,raw.z)/unitsPerMetre;
    if(!g.last||now<g.last||now-g.last>250){g={};g.last=now;g.filtered=0;}
    const float dt=float(now-g.last)*.001f;g.last=now;
    const float a=dt>0?std::min(1.f,dt/.1f):0.f;
    g.filtered+=(speed-g.filtered)*a;
    if(!g.walking){
        if(g.filtered>.25f){if(!g.above)g.above=now;if(now-g.above>=150){g.walking=true;g.below=0;}}
        else g.above=0;
    }else{
        if(g.filtered<.15f){if(!g.below)g.below=now;if(now-g.below>=250){g.walking=false;g.above=0;}}
        else g.below=0;
    }
    *result=g.walking?raw:Vec3{};
}

// Private native-engine fixture supplies tracking samples only. The production
// script permission, character fit/commit and body handoff remain in the path.
struct RoomscaleProbe {
    bool active=false,preference=false,constrained=false; BvrLifecycle saved{};
    uint64_t generation=0,epoch=0;int64_t sample=0;Vec3 reference{};
    RoomscaleRequest request;int64_t previousPrediction=0;
} roomscaleProbe;
bool beginRoomscaleProbe(const Vec3* head,bool enabled,bool repeat){
    wchar_t flag[4]{};
    if(!allowed()||roomscaleProbe.active||!head||!finite(*head)||!bvr_world_ready(&lifecycle)||
       GetEnvironmentVariableW(L"BUNKER_VR_ROOMSCALE_PROBE",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1')return false;
    if(roomscaleProbe.epoch!=lifecycle.epoch){
        roomscaleProbe={};roomscaleProbe.epoch=lifecycle.epoch;
        roomscaleRequest.reset();roomscaleRebase={};roomscaleProbe.sample=1000000000;
    }
    roomscaleProbe.saved=lifecycle;roomscaleProbe.generation=controllerGeneration;
    roomscaleProbe.preference=roomscalePreference;roomscaleProbe.active=true;
    // The no-XR smoke harness correctly clears live controller state each
    // frame. Retain this synthetic provider's own policy, as the button probe
    // retains its edge history; never weaken production tracking-loss cleanup.
    roomscaleRequest=roomscaleProbe.request;
    roomscaleConstrained=roomscaleProbe.constrained;
    roomscalePreviousPrediction=roomscaleProbe.previousPrediction;
    controllerGeneration=UINT64_MAX-3;
    bvr_after_end_frame(&lifecycle,true);bvr_observe_neutral(&lifecycle,true,true);
    configureRoomscale(enabled);
    if(!repeat)roomscaleProbe.sample+=16666667;
    roomscaleFrame={lifecycle.epoch,controllerGeneration,GetTickCount64(),roomscaleProbe.sample,
        *head,roomscaleProbe.reference,identity()};
    return interaction();
}
bool endRoomscaleProbe(Vec3* rebase){
    if(!allowed()||!roomscaleProbe.active||!rebase)return false;
    *rebase={};
    if(roomscaleRebase.pending){
        *rebase=roomscaleRebase.local;
        roomscaleProbe.reference.x+=rebase->x;roomscaleProbe.reference.z+=rebase->z;
        roomscaleRebase={};
    }
    lifecycle=roomscaleProbe.saved;controllerGeneration=roomscaleProbe.generation;
    roomscaleProbe.request=roomscaleRequest;
    roomscaleProbe.constrained=roomscaleConstrained;
    roomscaleProbe.previousPrediction=roomscalePreviousPrediction;
    roomscalePreference=roomscaleProbe.preference;roomscaleProbe.active=false;
    return true;
}
