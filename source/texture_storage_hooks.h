// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Game-side hooks for textureStorage (SOMA CPU4/5/8/51 port; see texture_storage.h).
// Scope: the main thread, inside the TextureManager update (streaming "Upload to
// GPU"/"CHECK MIPS" stages), one compressed 2D bitmap at a time. Every guard
// failure leaves the native calls unchanged. Test-only A/B switch:
// BUNKER_VR_TEXTURE_STORAGE=0 with BUNKER_VR_BACKGROUND_TEST=1.
#include "bunker_native_addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "texture_storage.h"
#include "perf_profile.h"
namespace bvr::textureStorage {
using Manager=void(*)(void*,float);
using Bitmap=uint64_t(*)(void*,uint32_t,void*,int,int*,int,int,char,char);
using GetProc=PROC(WINAPI*)(LPCSTR);
using CurrentContext=HGLRC(WINAPI*)();
inline Manager originalManager=nullptr;
inline Bitmap originalBitmap=nullptr;
inline Compressed* exported=nullptr;     // glew32 __glewCompressedTexImage2D (the variable)
inline Compressed shimPointer=nullptr;   // what the redirected import slot points at
inline CurrentContext currentContext=nullptr;
inline GetProc wglProc=nullptr;
inline Api api;
inline DWORD mainThread=0;
inline HGLRC mainContext=nullptr;
inline bool resolved=false,usable=false,latc=false,disabled=false;
inline unsigned managerDepth=0;
struct Collect {unsigned depth=0,count=0;uint32_t name=0;bool collecting=false,reject=false,single=false;Upload q[16];};
inline Collect state;
inline std::atomic<uint64_t> reasons[unsigned(Reason::Count_)]{};
inline std::atomic<uint64_t> bitmaps{0},managerCalls{0},managerTicks{0},managerPeak{0};
inline void (*log)(const char*,...)=nullptr;
inline unsigned decisionsLogged=0;

inline Compressed live(){return exported?*exported:nullptr;}
inline void replayPending(){
    if(state.count){Api a=api;a.original=live();replay(a,state.name,state.q,state.count);state.count=0;}
}
inline void __stdcall shim(uint32_t target,int32_t level,uint32_t format,int32_t w,int32_t h,int32_t border,int32_t bytes,const void* data){
    if(state.collecting&&GetCurrentThreadId()==mainThread){
        if(!state.reject&&target==texture2D&&state.count<16&&currentContext()==mainContext){
            int32_t bound=0,unpack=0;api.getInteger(bindingTexture2D,&bound);api.getInteger(unpackBinding,&unpack);
            if(uint32_t(bound)==state.name&&!unpack){state.q[state.count++]=Upload{target,format,level,w,h,border,bytes,data};return;}
        }
        replayPending();state.reject=true;
    }
    live()(target,level,format,w,h,border,bytes,data);
}
inline void resolve(){
    HMODULE ogl=GetModuleHandleW(L"opengl32.dll");if(!ogl){resolved=true;return;}
    wglProc=reinterpret_cast<GetProc>(reinterpret_cast<void*>(GetProcAddress(ogl,"wglGetProcAddress")));
    currentContext=reinterpret_cast<CurrentContext>(reinterpret_cast<void*>(GetProcAddress(ogl,"wglGetCurrentContext")));
    if(!wglProc||!currentContext){resolved=true;return;}
    if(!(mainContext=currentContext()))return; // retried on the next update until the game's context is current
    resolved=true;
    auto gl=[&](const char* name)->void*{PROC p=wglProc(name);const auto v=reinterpret_cast<uintptr_t>(p);
        return v>3&&v!=uintptr_t(-1)?reinterpret_cast<void*>(p):nullptr;};
    api.storage=reinterpret_cast<Storage>(gl("glTexStorage2D"));
    api.sub=reinterpret_cast<CompressedSub>(gl("glCompressedTexSubImage2D"));
    api.bindBuffer=reinterpret_cast<BindBuffer>(gl("glBindBuffer"));
    api.getInteger=reinterpret_cast<GetInteger>(reinterpret_cast<void*>(GetProcAddress(ogl,"glGetIntegerv")));
    api.level=reinterpret_cast<LevelParameter>(reinterpret_cast<void*>(GetProcAddress(ogl,"glGetTexLevelParameteriv")));
    api.bind=reinterpret_cast<BindTexture>(reinterpret_cast<void*>(GetProcAddress(ogl,"glBindTexture")));
    if(!api.storage||!api.sub||!api.bindBuffer||!api.getInteger||!api.level||!api.bind||!live())return;
    // SOMA CPU5: LATC only when the driver both lists the extension and reports
    // the internal format supported (GL 4.3 internalformat query).
    int32_t major=0,minor=0;api.getInteger(0x821b,&major);api.getInteger(0x821c,&minor);
    using Stringi=const unsigned char*(WINAPI*)(uint32_t,uint32_t);using Query=void(WINAPI*)(uint32_t,uint32_t,uint32_t,int32_t,int32_t*);
    auto stringi=reinterpret_cast<Stringi>(gl("glGetStringi"));auto query=reinterpret_cast<Query>(gl("glGetInternalformativ"));
    if((major>4||(major==4&&minor>=3))&&stringi&&query){
        int32_t count=0;api.getInteger(0x821d,&count);bool listed=false;
        for(int32_t i=0;i<count&&i<4096&&!listed;++i){const auto* s=stringi(0x1f03,uint32_t(i));
            listed=s&&!std::strcmp(reinterpret_cast<const char*>(s),"GL_EXT_texture_compression_latc");}
        if(listed){int32_t supported=0;query(texture2D,0x8c72,0x826f,1,&supported);latc=supported==1;}
    }
    usable=true;
    if(log)log("Texture storage (SOMA CPU4/5/8/51 port): immutable compressed 2D allocation enabled in streamed uploads; GL %d.%d, LATC %d; native fallback kept",major,minor,int(latc));
}
inline void manager(void* textureManager,float dt){
    const bool main=GetCurrentThreadId()==mainThread||!mainThread;
    if(main&&!mainThread)mainThread=GetCurrentThreadId();
    if(main&&!resolved&&!disabled)resolve();
    const uint64_t start=perfNow();
    {PerfScope scope(Perf::TextureStream);
     if(main)++managerDepth;
     originalManager(textureManager,dt);
     if(main)--managerDepth;}
    const uint64_t ticks=perfNow()-start;
    managerCalls.fetch_add(1,std::memory_order_relaxed);managerTicks.fetch_add(ticks,std::memory_order_relaxed);
    uint64_t old=managerPeak.load(std::memory_order_relaxed);
    while(old<ticks&&!managerPeak.compare_exchange_weak(old,ticks,std::memory_order_relaxed)){}
}
inline uint64_t bitmap(void* texture,uint32_t name,void* levels,int count,int* dims,int format,int face,char keepMips,char flag){
    const bool active=usable&&!disabled&&managerDepth&&GetCurrentThreadId()==mainThread;
    if(active){
        if(state.depth++){replayPending();state.collecting=false;}
        else{
            int type=0;std::memcpy(&type,static_cast<char*>(texture)+0x9c,sizeof(type));
            // keepMips with one bitmap level is followed by FUN_140626fd0 mipmap
            // generation inside this call: it must see the data, so stay native.
            state.collecting=type==1&&!(keepMips&&count<2)&&currentContext()==mainContext;
            state.count=0;state.reject=false;state.name=name;state.single=!keepMips;
        }
    }
    const uint64_t result=originalBitmap(texture,name,levels,count,dims,format,face,keepMips,flag);
    if(active&&!--state.depth&&state.collecting){
        state.collecting=false;bitmaps.fetch_add(1,std::memory_order_relaxed);
        Reason r=Reason::Rejected;const unsigned collected=state.count;
        // texture+0xd0: the level count FUN_140626a50 recorded (FUN_140627d40 sets
        // MAX_LEVEL to it minus one); read after the native call returned.
        int nativeLevels=0;std::memcpy(&nativeLevels,static_cast<char*>(texture)+0xd0,sizeof(nativeLevels));
        if(!state.reject){Api a=api;a.original=live();
            r=apply(a,name,state.q,state.count,latc,state.single,nativeLevels>0?unsigned(nativeLevels):0u);}
        state.count=0;
        reasons[unsigned(r)].fetch_add(1,std::memory_order_relaxed);
        if(log&&decisionsLogged<12&&r!=Reason::Empty){++decisionsLogged;
            char levelsText[256]{};int at=0;
            for(unsigned i=0;i<collected&&at<200;++i)at+=std::snprintf(levelsText+at,sizeof(levelsText)-at," %d:%dx%d/%d",state.q[i].level,state.q[i].w,state.q[i].h,state.q[i].bytes);
            log("Texture storage decision: %s format=%x bitmapLevels=%d collected=%u keepMips=%d single=%d levels=%s",reasonName(r),
                state.q[0].format,count,collected,int(keepMips),int(state.single),levelsText);}
    }
    return result;
}
// Hook preparation only (applied with the runtime's other queued hooks).
inline bool prepare(uintptr_t base,void (*logger)(const char*,...)){
    log=logger;
    wchar_t test[4]{},option[4]{};
    disabled=GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1&&test[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_TEXTURE_STORAGE",option,4)==1&&option[0]==L'0';
#if defined(BUNKER_VR_PRIVATE_STREAM_PROFILE)
    log("Texture storage: not installed in the private stream-profile build (same TextureManager hook)");return true;
#endif
#if defined(BUNKER_VR_EPIC)
    constexpr unsigned char managerBytes[]{0x40,0x53,0x55,0x57,0x41,0x54,0x41,0x55,0x41,0x57,0x48,0x83,0xec,0x78,0x48,0x8b,0xd9,0x0f,0x29,0x74,0x24,0x60,0x48,0x8b,0x0d,0x9b,0x02,0x59,0x00,0x0f,0x57,0xf6};
#else
    const unsigned char managerBytes[]{0x40,0x53,0x55,0x57,0x41,0x54,0x41,0x55,0x41,0x57,0x48,0x83,0xec,0x78,0x48,0x8b,0xd9,0x0f,0x29,0x74,0x24,0x60,0x48,0x8b,0x0d,0x0b,0xff,0x5b,0x00,0x0f,0x57,0xf6};
#endif
    const unsigned char bitmapBytes[]{0x44,0x89,0x4c,0x24,0x20,0x4c,0x89,0x44,0x24,0x18,0x89,0x54,0x24,0x10,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x83,0xec,0x68,0x4c,0x8b};
    // The only reader of the slot: 0x140625f00 mov rax,[0x1407fd428]; call [rax].
#if defined(BUNKER_VR_EPIC)
    constexpr unsigned char readerBytes[]{0x48,0x8b,0x05,0x49,0x81,0x1c,0x00,0xff,0x10};
#else
    const unsigned char readerBytes[]{0x48,0x8b,0x05,0x21,0x75,0x1d,0x00,0xff,0x10};
#endif
    HMODULE glew=GetModuleHandleW(L"glew32.dll");
    exported=glew?reinterpret_cast<Compressed*>(reinterpret_cast<void*>(GetProcAddress(glew,"__glewCompressedTexImage2D"))):nullptr;
    auto** slot=reinterpret_cast<Compressed**>(base+bvr::retail::compressed_texture_import);
    if(std::memcmp(reinterpret_cast<void*>(base+bvr::retail::texture_upload_manager),managerBytes,sizeof(managerBytes))||
       std::memcmp(reinterpret_cast<void*>(base+bvr::retail::texture_bitmap),bitmapBytes,sizeof(bitmapBytes))||
       std::memcmp(reinterpret_cast<void*>(base+bvr::retail::compressed_texture_reader),readerBytes,sizeof(readerBytes))||!exported||*slot!=exported){
        log("Texture storage: unverified texture upload layout; native uploads kept");return true;
    }
    if(MH_CreateHook(reinterpret_cast<void*>(base+bvr::retail::texture_upload_manager),reinterpret_cast<void*>(manager),reinterpret_cast<void**>(&originalManager))!=MH_OK||
       MH_CreateHook(reinterpret_cast<void*>(base+bvr::retail::texture_bitmap),reinterpret_cast<void*>(bitmap),reinterpret_cast<void**>(&originalBitmap))!=MH_OK)return false;
    if(MH_QueueEnableHook(reinterpret_cast<void*>(base+bvr::retail::texture_upload_manager))!=MH_OK||MH_QueueEnableHook(reinterpret_cast<void*>(base+bvr::retail::texture_bitmap))!=MH_OK)return false;
    shimPointer=shim;DWORD old=0,unused=0;
    if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old))return false;
    *slot=&shimPointer;VirtualProtect(slot,sizeof(void*),old,&unused);
    if(disabled)log("Texture storage: disabled for this test run (A/B baseline); hooks pass through");
    return true;
}
inline void report(){
    if(!log||!originalManager)return;
    LARGE_INTEGER f{};QueryPerformanceFrequency(&f);const double ms=1000.0/double(f.QuadPart?f.QuadPart:1);
    log("Texture storage1134: enabled=%d usable=%d bitmaps=%llu accepted=%llu rejectedCall=%llu format=%llu chain=%llu levels=%llu allocated=%llu binding=%llu context=%llu manager calls=%llu totalMs=%.3f peakMs=%.3f",
        int(!disabled),int(usable),(unsigned long long)bitmaps.load(),(unsigned long long)reasons[unsigned(Reason::Accepted)].load(),
        (unsigned long long)reasons[unsigned(Reason::Rejected)].load(),(unsigned long long)reasons[unsigned(Reason::Format)].load(),
        (unsigned long long)reasons[unsigned(Reason::Chain)].load(),(unsigned long long)reasons[unsigned(Reason::Count)].load(),
        (unsigned long long)reasons[unsigned(Reason::Allocated)].load(),(unsigned long long)reasons[unsigned(Reason::Binding)].load(),
        (unsigned long long)reasons[unsigned(Reason::Context)].load(),(unsigned long long)managerCalls.load(),
        double(managerTicks.load())*ms,double(managerPeak.load())*ms);
}
}
