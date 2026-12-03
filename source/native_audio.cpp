// SPDX-License-Identifier: GPL-3.0-or-later
#include "bunker_native_addresses.h"
#include "native_audio.h"
#include "audio_head.h"
#include "render_state.h"
#include "script_bridge.h"
#include "win_util.h"
#include <MinHook.h>
#include <cstring>
namespace bvr {
namespace {
using Setter=void (*)(void*,const Vec3*,const Vec3*,const Vec3*,const Vec3*);
using Update=void (*)(void*,float);
using Destroy=void* (*)(void*,unsigned);
using Tick=int (*)(void*,const float*,int);
using End=void (*)(void*);
using Format=int (*)(void*,int*,int*,int*,int*,int*,int*);
Setter originalSetter=nullptr;Update originalUpdate=nullptr;Destroy originalDestroy=nullptr;
Tick tick=nullptr;End end=nullptr;Format format=nullptr;
AudioFrames frames;LogFunction logger=nullptr;
DWORD ownerThread=0;unsigned mode=1,logCount=0;int voices=0,lastRate=0,lastOutputs=0;
bool prepared=false,attempted=false,headActive=false;
bool probe=false;uint64_t listenerChecks=0,listenerFailures=0,applied=0;
using GetListener=int (*)(void*,int,Vec3*,Vec3*,Vec3*,Vec3*);
GetListener getListener=nullptr;
bool owner(){return ownerThread&&GetCurrentThreadId()==ownerThread;}
bool frameAllowed(){
    if(!owner())return false;
    const auto* s=scriptLifecycle();
    return mode&&s&&bvr_world_ready(s)&&!s->pause&&!s->cinematic&&!s->inventory;
}
void loadAdapter(){
    if(attempted)return;attempted=true;
    HMODULE self=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&loadAdapter),&self))return;
    const auto path=parentPath(modulePath(self))+L"\\vr_audio_s\\hpl3vr_audio_s.dll";
    HMODULE dll=LoadLibraryExW(path.c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);
    if(dll){
        tick=reinterpret_cast<Tick>(reinterpret_cast<void*>(GetProcAddress(dll,"S26AudioTick")));
        end=reinterpret_cast<End>(reinterpret_cast<void*>(GetProcAddress(dll,"S26AudioEnd")));
        format=reinterpret_cast<Format>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"fmodex64.dll"),"FMOD_System_GetSoftwareFormat")));
    }
    if(!tick||!end||!format){tick=nullptr;end=nullptr;format=nullptr;logger("Binaural adapter unavailable; head-tracked native sound retained");}
    // Keep module loaded: a failed DSP lock can leave callbacks mixer-owned.
}
void setter(void* self,const Vec3* position,const Vec3* velocity,const Vec3* back,const Vec3* up){
    if(!owner()){originalSetter(self,position,velocity,back,up);return;}
    // Native game-thread listener consumers and FMOD see the same transform.
    const auto* s=scriptLifecycle();
    headActive=frames.accept(frameAllowed(),s?s->epoch:0,s?s->world:0,GetTickCount64());
    if(headActive){const auto p=frames.listener.position(),b=frames.listener.back(),u=frames.listener.up();originalSetter(self,&p,velocity,&b,&u);++applied;}
    else originalSetter(self,position,velocity,back,up);
}
void update(void* self,float delta){
    // Preserve native events, timing, device polling and device switching.
    originalUpdate(self,delta);
    if(!owner())return;
    const bool active=nativeAudioHeadActive();
    if(probe&&active&&getListener){
        Vec3 p{},v{},f{},u{};const auto expected=frames.listener.position(),back=frames.listener.back(),up=frames.listener.up();
        const bool got=getListener(nativeRead<void*>(self,0xd0),0,&p,&v,&f,&u)==0;
        auto close=[](Vec3 a,Vec3 b){return std::fabs(a.x-b.x)<.0001f&&std::fabs(a.y-b.y)<.0001f&&std::fabs(a.z-b.z)<.0001f;};
        const bool match=got&&close(p,expected)&&close(f,{-back.x,-back.y,-back.z})&&close(u,{-up.x,-up.y,-up.z});
        ++listenerChecks;if(!match)++listenerFailures;
        if(listenerChecks<=4)logger("Audio listener probe: match=%u mode=%u",unsigned(match),mode);
    }
    if(mode==2&&active)loadAdapter();
    if(!tick)return;
    void* system=nativeRead<void*>(self,0xd0);
    if(!system)return;
    if(mode!=2||!active){voices=tick(system,nullptr,0);return;}
    int rate=0,outputs=0,sampleFormat=0;
    if(format(system,&rate,&sampleFormat,&outputs,nullptr,nullptr,nullptr)!=0){voices=tick(system,nullptr,0);return;}
    if(lastRate&&(rate!=lastRate||outputs!=lastOutputs))end(system);
    float frame[12]{};frames.listener.adapter(frame);
    voices=tick(system,frame,1);
    // If End failed its mixer lock, Tick rejects the old rate; retry next update.
    if(voices>=0){lastRate=rate;lastOutputs=outputs;}
    if(logCount<8&&(logCount==0||voices!=0)){
        ++logCount;logger("VR audio: mode=%u voices=%d rate=%d outputs=%d; original native update retained",mode,voices,rate,outputs);
    }
}
void* destroy(void* self,unsigned flags){
    // Destructor argument is live here; never retain/dereference it afterwards.
    if(end)end(nativeRead<void*>(self,0xd0));
    frames.clear();headActive=false;voices=0;lastRate=lastOutputs=0;
    return originalDestroy(self,flags);
}
}
bool prepareNativeAudio(uintptr_t base,LogFunction log){
    logger=log;
    wchar_t value[8]{};
    probe=GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",value,8)==1&&value[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_AUDIO_PROBE",value,8)==1&&value[0]==L'1';
    if(probe)getListener=reinterpret_cast<GetListener>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"fmodex64.dll"),"FMOD_System_Get3DListenerAttributes")));
    logger("Audio hooks preparing: probe=%u readback=%u",unsigned(probe),unsigned(getListener!=nullptr));
    const unsigned char signatures[3][12]={
        {0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x68,0x10,0x48},
        {0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0xf3,0x0f,0x11,0x48,0x10},
        {0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8d}};
    const uintptr_t offsets[]{bvr::retail::listener_set,bvr::retail::listener_update,bvr::retail::sound_destroy};
    void* replacements[]{reinterpret_cast<void*>(setter),reinterpret_cast<void*>(update),reinterpret_cast<void*>(destroy)};
    void** originals[]{reinterpret_cast<void**>(&originalSetter),reinterpret_cast<void**>(&originalUpdate),reinterpret_cast<void**>(&originalDestroy)};
    for(unsigned i=0;i<3;++i)if(std::memcmp(reinterpret_cast<void*>(base+offsets[i]),signatures[i],12))return false;
    for(unsigned i=0;i<3;++i){auto* target=reinterpret_cast<void*>(base+offsets[i]);
        if(MH_CreateHook(target,replacements[i],originals[i])!=MH_OK||MH_QueueEnableHook(target)!=MH_OK)return false;
    }
    prepared=true;return true;
}
bool configureNativeAudio(unsigned next){if(!prepared||next>2||!scriptLifecycle())return false;mode=next;return true;}
unsigned nativeAudioMode(){return mode;}
bool nativeAudioHeadActive(){
    if(!frameAllowed()||!headActive)return false;
    const auto* s=scriptLifecycle();
    return s&&frames.listenerCurrent(s->epoch,s->world,GetTickCount64());
}
void reportNativeAudio(){if(probe)logger("Audio listener summary: applied=%llu checked=%llu failures=%llu",static_cast<unsigned long long>(applied),static_cast<unsigned long long>(listenerChecks),static_cast<unsigned long long>(listenerFailures));}
void clearNativeAudioHead(){if(owner()){frames.clear();headActive=false;}}
void beginNativeAudioFrame(){if(owner())frames.begin();}
void finishNativeAudioFrame(bool success,uint64_t epoch,uint64_t generation){
    if(!owner())return;
    const auto* s=scriptLifecycle();
    if(!s||s->epoch!=epoch){clearNativeAudioHead();return;}
    if(!frames.commit(success,epoch,s->world,generation,GetTickCount64()))headActive=false;
}
void publishNativeAudioHead(const Matrix& pose,uint64_t epoch,uint64_t world,uint64_t generation){
    if(!scriptLifecycle())return;
    if(!ownerThread)ownerThread=GetCurrentThreadId();
    if(owner())frames.pending.publish(pose,epoch,world,generation,GetTickCount64());
}
}
