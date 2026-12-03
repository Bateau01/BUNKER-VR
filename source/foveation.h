// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bunker_native_addresses.h"
#include "foveation_gl.h"
#include "foveation_timing.h"
#include "perf_profile.h"
#include "eye_geometry.h"
#include "stereo_frame.h"
#include <MinHook.h>
#include <atomic>
namespace bvr::foveation {
inline std::atomic<uint32_t> preference{25u|(45u<<8)};
inline std::atomic<unsigned> status{0}; // off, waiting gaze, unsupported, applied, scope/setup fallback
inline FoveationGL graphics;
inline FoveationTiming timing;
inline std::atomic<bool> measure{false};
inline GazeMotionGuard motion;
inline LogFunction log=nullptr;
using Pass=void(*)(void*);
inline Pass originals[2]{};
inline uint64_t epoch=0,generation=0;
inline unsigned reports=0;
#if defined(BUNKER_VR_PRIVATE_RENDER_PROFILE)
inline bool syntheticGaze=false;
#endif
inline bool configure(bool enabled,unsigned inner,unsigned outer,bool coarse,bool protection){
    FoveationConfig config{inner,outer,coarse,protection};if(!config.valid())return false;
    preference.store(config.packed()|(unsigned(enabled)<<18),std::memory_order_release);return true;
}
inline bool enabled(){return (preference.load(std::memory_order_acquire)&(1u<<18))!=0;}
struct Borrowed {
    void* renderer=nullptr;void* settings=nullptr;void* frustum=nullptr;
    HGLRC context=nullptr;int width=0,height=0;float tangentX=0,tangentY=0,guard=0;
    Vec3 gaze{};FoveationConfig config{};bool valid=false,requested=false,measure=false;
};
inline thread_local const Borrowed* current=nullptr;
inline thread_local unsigned depth=0;
template<class T>T field(void* p,size_t at){T result;std::memcpy(&result,static_cast<unsigned char*>(p)+at,sizeof(result));return result;}
struct Frame {
    uint32_t settings=0;
    bool measuring=false;
    GazeSample gaze{};
    float guard=0;
    explicit Frame(const StereoFrame& xr,uint64_t worldEpoch){
        settings=preference.load(std::memory_order_acquire);
#if defined(BUNKER_VR_PRIVATE_RENDER_PROFILE)
        if(syntheticGaze)settings|=1u<<18;
#endif
        measuring=measure.load(std::memory_order_acquire)||perfEnabled();
        if(worldEpoch!=epoch||xr.inputGeneration()!=generation){motion.reset();epoch=worldEpoch;generation=xr.inputGeneration();}
        if(!(settings&(1u<<18))){status=0;motion.reset();return;}
        status=1;
#if defined(BUNKER_VR_PRIVATE_RENDER_PROFILE)
        if(syntheticGaze&&xr.headValid()) {gaze={xr.headPose(),xr.headPose(),1,true,false};return;}
#endif
        if(!xr.input||!xr.input->focused()) {motion.reset();return;}
        gaze=xr.input->gaze();
        // Producer already checks runtime clock freshness. Both eyes borrow
        // this same frame's value-only sample; no cross-frame gaze reuse.
        if(!gaze.valid){motion.reset();return;}
        Vec3 direction{};
        if(!gazeEyeDirection(gaze,gaze.head,gaze.head,direction)){gaze={};motion.reset();return;}
        guard=motion.sample(gaze.evaluatedAt?gaze.evaluatedAt:xr.input->displayTime(),gaze.time,direction,true);
    }
};
struct EyeScope {
    const Borrowed* previous=current;
    Borrowed value;
    EyeScope(void* renderer,void* nativeSettings,void* frustum,int width,int height,const EyeGeometry& geometry,
             const StereoFrame& xr,unsigned eye,const Frame& frame){
        current=nullptr;
        if(!(frame.settings&(1u<<18))&&!frame.measuring)return;
        value.renderer=renderer;value.settings=nativeSettings;value.frustum=frustum;value.context=wglGetCurrentContext();
        value.width=width;value.height=height;value.tangentY=std::tan(geometry.fovY*.5f);value.tangentX=value.tangentY*geometry.aspect;
        value.config={frame.settings&255u,(frame.settings>>8)&255u,bool(frame.settings&(1u<<16)),bool(frame.settings&(1u<<17))};
        value.guard=frame.guard;value.requested=(frame.settings&(1u<<18))!=0;value.measure=frame.measuring;
        value.valid=gazeEyeDirection(frame.gaze,xr.headPose(),xr.view(eye).pose,value.gaze);
        current=&value;
    }
    ~EyeScope(){current=previous;}
};
inline void draw(unsigned index,void* renderer){
    const auto* scope=current;
    if(!scope||depth){originals[index](renderer);return;}
    GLint vp[4]{},fbo=0;glGetIntegerv(GL_VIEWPORT,vp);glGetIntegerv(0x8ca6,&fbo);
    const bool eligible=renderer==scope->renderer&&wglGetCurrentContext()==scope->context&&
        field<void*>(renderer,0x20)==scope->frustum&&field<void*>(renderer,0x440)==scope->settings&&
        field<int>(renderer,0x40)==scope->width&&field<int>(renderer,0x44)==scope->height&&
        vp[0]==0&&vp[1]==0&&vp[2]==scope->width&&vp[3]==scope->height&&fbo;
    bool applied=false;
    if(eligible&&scope->requested&&scope->valid)applied=graphics.begin(scope->width,scope->height,scope->tangentX,scope->tangentY,scope->gaze,scope->config,scope->guard,log);
    if(scope->requested)status=!scope->valid?1:applied?3:4;
    const int ticket=eligible&&index==0?timing.begin(scope->measure,scope->requested?(applied?1:2):0,scope->width,scope->height,scope->config.packed(),epoch,log):-1;
    ++depth;originals[index](renderer);--depth;timing.end(ticket);
    if(applied)graphics.end();
    if(reports<4){++reports;log("Foveation native material pass=%u eligible=%d applied=%d; pass result is not a performance measurement",index,eligible,applied);}
}
inline void material(void* renderer){draw(0,renderer);}inline void terrain(void* renderer){draw(1,renderer);}
inline bool prepare(uintptr_t base,LogFunction logger){
    // Executable SHA is verified by runtime before this function. Signatures
    // are Bunker Steam native functions, not SOMA offsets.
    const unsigned char a[]{0x48,0x89,0x4c,0x24,0x08,0x55,0x56,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0xa8,0,0,0};
    const unsigned char b[]{0x4c,0x8b,0xdc,0x56,0x48,0x81,0xec,0x80,0,0,0,0x48,0x8b,0x81,0x40,0x04,0,0};
    if(std::memcmp((void*)(base+bvr::retail::foveation_pass_one),a,sizeof(a))||std::memcmp((void*)(base+bvr::retail::foveation_pass_two),b,sizeof(b)))return false;
    log=logger;
#if defined(BUNKER_VR_PRIVATE_RENDER_PROFILE)
    wchar_t flag[4]{};
    syntheticGaze=GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_FOVEATION_TEST",flag,4)==1&&flag[0]==L'1';
    if(syntheticGaze){configure(true,25,45,false,false);log("PRIVATE foveation fixture: fixed forward gaze; no physical eye-tracking validation");}
#endif
    return MH_CreateHook((void*)(base+bvr::retail::foveation_pass_one),(void*)material,(void**)&originals[0])==MH_OK&&
        MH_CreateHook((void*)(base+bvr::retail::foveation_pass_two),(void*)terrain,(void**)&originals[1])==MH_OK&&
        MH_QueueEnableHook((void*)(base+bvr::retail::foveation_pass_one))==MH_OK&&MH_QueueEnableHook((void*)(base+bvr::retail::foveation_pass_two))==MH_OK;
}
inline void shutdown(){graphics.shutdown();timing.shutdown();motion.reset();current=nullptr;epoch=generation=0;status=0;reports=0;}
}
