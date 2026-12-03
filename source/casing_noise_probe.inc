// Private automated evidence only. Observes the native map listener broadcast;
// it never suppresses, changes, or synthesizes an AI event.
using CasingNoiseBroadcast=void (*)(void*,const NativeString*,const Vec3*,float,int,bool,bool,const EntityIdentity*);
CasingNoiseBroadcast originalCasingNoiseBroadcast=nullptr;
std::atomic<uintptr_t> casingNoiseMap{0};
std::atomic<uint64_t> casingNoiseEpoch{0},casingNoiseStamp{0},casingNoiseCount{0};
bool casingNoiseHookReady=false;
bool casingNoiseProbeEnabled(){
    wchar_t flag[4]{};
    return GetEnvironmentVariableW(L"BUNKER_VR_CASING_LANDING_PROBE",flag,4)==1&&flag[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1';
}
void stopCasingNoiseProbe(){casingNoiseMap.store(0,std::memory_order_release);}
void observeCasingNoise(void* map,const NativeString* name,const Vec3* point,float radius,int priority,bool physicsObject,bool player,const EntityIdentity* source){
    observeSoundProbeBroadcast(name,point,radius,priority,physicsObject,player);   // R37 U6 (sound_event_probe.inc)
    const auto captured=casingNoiseMap.load(std::memory_order_acquire);
    const auto stamp=casingNoiseStamp.load(std::memory_order_relaxed),now=GetTickCount64();
    if(captured&&captured==reinterpret_cast<uintptr_t>(map)&&now>=stamp&&now-stamp<=8000){
        const auto count=casingNoiseCount.fetch_add(1,std::memory_order_relaxed)+1;
        if(count<=16){
            const bool valid=name&&name->length<=name->capacity&&name->length<0x100000;
            const auto* value=valid?(name->capacity>15?name->data.pointer:name->data.inlineText):nullptr;
            const int length=value?int(std::min<uint64_t>(name->length,127)):0;
            log("Private casing AI broadcast: count=%llu event=%.*s radius=%g priority=%d physics=%d player=%d position=(%g,%g,%g)",
                static_cast<unsigned long long>(count),length,value?value:"",radius,priority,physicsObject,player,point?point->x:0,point?point->y:0,point?point->z:0);
        }
    }
    originalCasingNoiseBroadcast(map,name,point,radius,priority,physicsObject,player,source);
}
bool prepareCasingNoiseProbe(){
    // R37 U6: the sound event probe observes the same broadcast through this hook.
    if(!casingNoiseProbeEnabled()&&!soundEventProbeEnabled())return true;
    auto* target=reinterpret_cast<void*>(base+bvr::retail::map_noise_event);
    const unsigned char expected[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x10,0x48,0x89,0x78,0x18,0x55,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    if(std::memcmp(target,expected,sizeof(expected)))return !casingNoiseProbeEnabled();
    casingNoiseHookReady=MH_CreateHook(target,reinterpret_cast<void*>(observeCasingNoise),reinterpret_cast<void**>(&originalCasingNoiseBroadcast))==MH_OK&&MH_QueueEnableHook(target)==MH_OK;
    return casingNoiseHookReady;
}
bool resetCasingNoiseProbe(uint64_t epoch,void* map){
    stopCasingNoiseProbe();
    if(!casingNoiseHookReady||!casingNoiseProbeEnabled()||!allowed()||epoch!=lifecycle.epoch||!map)return false;
    casingNoiseCount.store(0,std::memory_order_relaxed);casingNoiseEpoch.store(epoch,std::memory_order_relaxed);
    casingNoiseStamp.store(GetTickCount64(),std::memory_order_relaxed);
    casingNoiseMap.store(reinterpret_cast<uintptr_t>(map),std::memory_order_release);return true;
}
uint64_t readCasingNoiseProbe(uint64_t epoch){
    const auto now=GetTickCount64(),stamp=casingNoiseStamp.load(std::memory_order_relaxed);
    if(!casingNoiseHookReady||!allowed()||epoch!=lifecycle.epoch||epoch!=casingNoiseEpoch.load(std::memory_order_relaxed)||
       !casingNoiseMap.load(std::memory_order_acquire)||now<stamp||now-stamp>8000)return UINT64_MAX;
    return casingNoiseCount.load(std::memory_order_relaxed);
}
float casingSurfaceGap(uint64_t epoch,void* world,void* body){
    return allowed()&&casingNoiseProbeEnabled()?probeNativeCasingSurfaceGap(epoch,world,body):999.f;
}
