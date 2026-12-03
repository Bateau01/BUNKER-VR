// R37 U6 (row 16, L15): private automated evidence only (BUNKER_VR_BACKGROUND_TEST=1 and
// BUNKER_VR_SOUND_EVENT_PROBE=1, set by run_background_smoke.py --sound-event-probe). It never
// suppresses, changes or synthesizes a sound or an AI event.
//
// Observes (1) every sound entry the engine starts: the map handler's sound callback
// cMapHandlerSoundCallback::OnStart (vtable 14083a1f0 slot 1 -> thunk 140233090 -> FUN_140230cf0,
// Ghidra), which is also where the AI-reaction table (config/game.cfg AIReactionSoundsFile =
// sounds/ai_reaction_sounds.dat, loaded by FUN_1402311a0) turns a started sound into an AI
// "sound heard" event; and (2) every AI sound-heard broadcast (cLuxMap::BroadcastSoundHeardEvent,
// FUN_14021b690, shared with casing_noise_probe.inc's hook). Sound entry layout read by
// FUN_140230cf0: name kind int at +0x138 (0: *(+0x140)+0x10, 1: *(+0x148), 2: *(+0x150) is the
// tString), world position floats +0x94/+0xa4/+0xb4 (FUN_1403635e0), caused-by-player byte +0x20c.
// The records are read back by the fixture (VR_SoundProbe*) and logged bounded.
using SoundStartCallback=void (*)(void*,void*);
SoundStartCallback originalSoundStart=nullptr;
bool soundStartHookReady=false;
struct SoundProbeRecord {char name[96]{};Vec3 at{};uint64_t tick=0;float radius=0;int priority=0;bool player=false,physics=false;};
struct SoundProbeState {
    std::mutex lock;uint64_t epoch=0,stamp=0;bool armed=false;
    SoundProbeRecord starts[160];unsigned startCount=0,startOverflow=0;
    SoundProbeRecord broadcasts[64];unsigned broadcastCount=0,broadcastOverflow=0;
    unsigned logged=0;
} soundProbe;
bool soundEventProbeEnabled(){
    static const bool enabled=[](){wchar_t flag[4]{},test[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_SOUND_EVENT_PROBE",flag,4)==1&&flag[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1&&test[0]==L'1';}();
    return enabled;
}
// A borrowed MSVC tString (see NativeString): copied only when its header is plausible. No
// alignment requirement: AngelScript passes `const tString &in` arguments from its 4-byte-slot
// stack (r37u6a, build 1447: substrings at a 4-aligned address were rejected, so the filter
// matched every record).
bool copySoundProbeName(const NativeString* value,char (&out)[96]){
    out[0]=0;
    if(!value||value->length>value->capacity||value->length>4096)return false;
    const char* text=value->capacity>15?value->data.pointer:value->data.inlineText;
    if(!text)return false;
    const size_t n=std::min<size_t>(value->length,sizeof(out)-1);
    std::memcpy(out,text,n);out[n]=0;return true;
}
void observeSoundStart(void* callback,void* entry){
    if(soundEventProbeEnabled()&&entry&&!(reinterpret_cast<uintptr_t>(entry)&7)){
        std::lock_guard<std::mutex> guard(soundProbe.lock);
        if(soundProbe.armed){
            const auto* bytes=static_cast<const unsigned char*>(entry);
            const int kind=*reinterpret_cast<const int*>(bytes+0x138);
            const NativeString* name=nullptr;
            if(kind==0){const auto owner=*reinterpret_cast<const uintptr_t*>(bytes+0x140);if(owner&&!(owner&7))name=reinterpret_cast<const NativeString*>(owner+0x10);}
            else if(kind==1)name=*reinterpret_cast<const NativeString* const*>(bytes+0x148);
            else if(kind==2)name=*reinterpret_cast<const NativeString* const*>(bytes+0x150);
            SoundProbeRecord r;
            if(copySoundProbeName(name,r.name)){
                r.at={*reinterpret_cast<const float*>(bytes+0x94),*reinterpret_cast<const float*>(bytes+0xa4),*reinterpret_cast<const float*>(bytes+0xb4)};
                r.player=bytes[0x20c]!=0;r.tick=GetTickCount64();
                if(soundProbe.startCount<sizeof(soundProbe.starts)/sizeof(soundProbe.starts[0]))soundProbe.starts[soundProbe.startCount++]=r;
                else ++soundProbe.startOverflow;
                if(soundProbe.logged<240){++soundProbe.logged;
                    log("Private sound start: n=%u name=%s at=(%.3f,%.3f,%.3f) player=%d",soundProbe.startCount,r.name,r.at.x,r.at.y,r.at.z,int(r.player));}
            }
        }
    }
    originalSoundStart(callback,entry);
}
// Called by casing_noise_probe.inc's broadcast observer (same native call, before the original).
void observeSoundProbeBroadcast(const NativeString* name,const Vec3* point,float radius,int priority,bool physicsObject,bool player){
    if(!soundEventProbeEnabled())return;
    std::lock_guard<std::mutex> guard(soundProbe.lock);
    if(!soundProbe.armed)return;
    SoundProbeRecord r;copySoundProbeName(name,r.name);
    if(point)r.at=*point;r.radius=radius;r.priority=priority;r.physics=physicsObject;r.player=player;r.tick=GetTickCount64();
    if(soundProbe.broadcastCount<sizeof(soundProbe.broadcasts)/sizeof(soundProbe.broadcasts[0]))soundProbe.broadcasts[soundProbe.broadcastCount++]=r;
    else ++soundProbe.broadcastOverflow;
    if(soundProbe.logged<240){++soundProbe.logged;
        log("Private AI sound broadcast: n=%u event=%s at=(%.3f,%.3f,%.3f) radius=%g priority=%d physics=%d player=%d",
            soundProbe.broadcastCount,r.name,r.at.x,r.at.y,r.at.z,radius,priority,int(physicsObject),int(player));}
}
bool prepareSoundEventProbe(){
    if(!soundEventProbeEnabled())return true;
    auto* target=reinterpret_cast<void*>(base+bvr::retail::sound_start_callback);
    const unsigned char expected[]{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x4c,0x24,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,
        0x48,0x81,0xec,0x90,0x00,0x00,0x00};
    if(std::memcmp(target,expected,sizeof(expected))){log("Private sound probe: OnStart layout differs, not installed");return true;}
    soundStartHookReady=MH_CreateHook(target,reinterpret_cast<void*>(observeSoundStart),reinterpret_cast<void**>(&originalSoundStart))==MH_OK&&
        MH_QueueEnableHook(target)==MH_OK;
    log("Private sound probe: OnStart hook=%d",int(soundStartHookReady));
    return true;
}
bool resetSoundProbe(uint64_t epoch){
    if(!soundStartHookReady||!soundEventProbeEnabled()||!allowed()||epoch!=lifecycle.epoch)return false;
    std::lock_guard<std::mutex> guard(soundProbe.lock);
    soundProbe.epoch=epoch;soundProbe.stamp=GetTickCount64();soundProbe.armed=true;
    soundProbe.startCount=soundProbe.startOverflow=soundProbe.broadcastCount=soundProbe.broadcastOverflow=0;
    return true;
}
void stopSoundProbe(){std::lock_guard<std::mutex> guard(soundProbe.lock);soundProbe.armed=false;}
bool soundProbeNear(const SoundProbeRecord& r,const Vec3* around,float radius){
    if(!around||!(radius>0))return true;
    const float dx=r.at.x-around->x,dy=r.at.y-around->y,dz=r.at.z-around->z;return dx*dx+dy*dy+dz*dz<=radius*radius;
}
// Sound entries started since the reset whose name contains `substring` (empty: any) within
// `radius` of `around` (radius <= 0: anywhere). UINT_MAX when not armed for this epoch.
unsigned soundProbeStarts(uint64_t epoch,const NativeString* substring,const Vec3* around,float radius){
    char want[96]{};if(!copySoundProbeName(substring,want))return UINT_MAX;   // never match-all on a bad argument
    std::lock_guard<std::mutex> guard(soundProbe.lock);
    if(!soundProbe.armed||epoch!=soundProbe.epoch||epoch!=lifecycle.epoch)return UINT_MAX;
    unsigned n=0;
    for(unsigned i=0;i<soundProbe.startCount;++i)
        if((!want[0]||std::strstr(soundProbe.starts[i].name,want))&&soundProbeNear(soundProbe.starts[i],around,radius))++n;
    return n;
}
unsigned soundProbeBroadcasts(uint64_t epoch,const NativeString* substring,const Vec3* around,float radius){
    char want[96]{};if(!copySoundProbeName(substring,want))return UINT_MAX;   // never match-all on a bad argument
    std::lock_guard<std::mutex> guard(soundProbe.lock);
    if(!soundProbe.armed||epoch!=soundProbe.epoch||epoch!=lifecycle.epoch)return UINT_MAX;
    unsigned n=0;
    for(unsigned i=0;i<soundProbe.broadcastCount;++i)
        if((!want[0]||std::strstr(soundProbe.broadcasts[i].name,want))&&soundProbeNear(soundProbe.broadcasts[i],around,radius))++n;
    return n;
}
