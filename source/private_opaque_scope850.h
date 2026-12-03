// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#if defined(BUNKER_VR_PRIVATE_RENDER_PROFILE)
#include "bunker_native_addresses.h"
#include <windows.h>
#include <GL/gl.h>
#include <MinHook.h>
#include <cstring>
#include <cstdint>
#include <cmath>
#include "xr_runtime.h"
namespace bvr::opaque850 {
using Pass=void(*)(void*);
inline Pass originals[2]{};
inline LogFunction logger=nullptr;
inline bool enabled=false;
struct Expected {void* renderer=nullptr;void* settings=nullptr;void* frustum=nullptr;HGLRC context=nullptr;int width=0,height=0;unsigned eye=0;};
inline thread_local Expected expected;
inline thread_local unsigned depth=0;
inline unsigned matched[2][2]{},outside[2]{},mismatch[2]{};
inline unsigned lightSamples[2]{},lightFailures[2]{};
struct Scope {
 Expected old;
 Scope(void* renderer,void* settings,void* frustum,int width,int height,unsigned eye):old(expected){
    if(enabled)expected={renderer,settings,frustum,wglGetCurrentContext(),width,height,eye};
 }
 ~Scope(){expected=old;}
};
template<class T>T field(void* p,size_t at){T value;std::memcpy(&value,static_cast<unsigned char*>(p)+at,sizeof(value));return value;}
inline void invoke(unsigned pass,void* renderer) {
    if(!expected.renderer||depth){++outside[pass];originals[pass](renderer);return;}
    GLint vp[4]{},fbo=0;glGetIntegerv(GL_VIEWPORT,vp);glGetIntegerv(0x8ca6,&fbo);
    const bool okay=renderer==expected.renderer&&wglGetCurrentContext()==expected.context&&
        field<void*>(renderer,0x20)==expected.frustum&&field<void*>(renderer,0x440)==expected.settings&&
        field<int>(renderer,0x40)==expected.width&&field<int>(renderer,0x44)==expected.height&&
        vp[0]==0&&vp[1]==0&&vp[2]==expected.width&&vp[3]==expected.height&&fbo;
    if(okay)++matched[pass][expected.eye];else ++mismatch[pass];
    // Read-only audit of Bunker's native deferred-light UBO. The surrounding
    // scope already qualifies the main eye, owner context and native dimensions.
    // Do not repair values here: establish whether SOMA's correction is needed.
    if(okay&&pass==0&&lightSamples[expected.eye]<240) {
        const float farPlane=field<float>(renderer,0xc14);
        const float px=field<float>(renderer,0xad4),py=field<float>(renderer,0xad4+5*4);
        const float ox=field<float>(renderer,0xad4+8*4),oy=field<float>(renderer,0xad4+9*4);
        float want[4]{2*farPlane/(px*expected.width),2*farPlane/(py*expected.height),
                      farPlane*(ox-1)/px,farPlane*(oy-1)/py};
        float actual[4]{};bool agree=std::isfinite(farPlane)&&farPlane>0&&px>0&&py>0;
        for(unsigned i=0;i<4;++i){actual[i]=field<float>(renderer,0xc24+i*4);
            agree=agree&&std::isfinite(want[i])&&std::isfinite(actual[i])&&
                std::fabs(actual[i]-want[i])<=.0001f*std::fmax(1.f,std::fabs(want[i]));}
        ++lightSamples[expected.eye];if(!agree)++lightFailures[expected.eye];
        if(lightSamples[expected.eye]==1||lightSamples[expected.eye]==240||(!agree&&lightFailures[expected.eye]<=3))
            logger("Light reconstruction861: eye=%u samples=%u failures=%u agree=%d native=%g,%g,%g,%g projection=%g,%g,%g,%g farPlane=%g size=%dx%d readOnly=1",
                expected.eye,lightSamples[expected.eye],lightFailures[expected.eye],agree,
                actual[0],actual[1],actual[2],actual[3],want[0],want[1],want[2],want[3],farPlane,expected.width,expected.height);
    }
    if((okay&&matched[pass][expected.eye]==1)||(!okay&&mismatch[pass]<=4))
        logger("Opaque scope850: pass=%u eye=%u matched=%d renderer=%d settings=%d frustum=%d native=%dx%d viewport=%d,%d,%d,%d fbo=%d context=%d",
            pass,expected.eye,okay,renderer==expected.renderer,field<void*>(renderer,0x440)==expected.settings,
            field<void*>(renderer,0x20)==expected.frustum,field<int>(renderer,0x40),field<int>(renderer,0x44),
            vp[0],vp[1],vp[2],vp[3],fbo,wglGetCurrentContext()==expected.context);
    ++depth;originals[pass](renderer);--depth;
    if(okay&&matched[pass][expected.eye]%120==0)
        logger("Opaque totals850: pass=%u eyes=%u/%u mismatch=%u outside=%u originalsPreserved=1",
            pass,matched[pass][0],matched[pass][1],mismatch[pass],outside[pass]);
}
inline void material(void* r){invoke(0,r);}inline void terrain(void* r){invoke(1,r);}
inline bool prepare(uintptr_t base,LogFunction log){
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)!=1||flag[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_OPAQUE_SCOPE",flag,4)!=1||flag[0]!=L'1')return true;
    const unsigned char a[]{0x48,0x89,0x4c,0x24,0x08,0x55,0x56,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0xa8,0,0,0};
    const unsigned char b[]{0x4c,0x8b,0xdc,0x56,0x48,0x81,0xec,0x80,0,0,0,0x48,0x8b,0x81,0x40,0x04,0,0};
    if(std::memcmp((void*)(base+bvr::retail::foveation_pass_one),a,sizeof(a))||std::memcmp((void*)(base+bvr::retail::foveation_pass_two),b,sizeof(b)))return false;
    logger=log;
    if(MH_CreateHook((void*)(base+bvr::retail::foveation_pass_one),(void*)material,(void**)&originals[0])!=MH_OK||
       MH_CreateHook((void*)(base+bvr::retail::foveation_pass_two),(void*)terrain,(void**)&originals[1])!=MH_OK||
       MH_QueueEnableHook((void*)(base+bvr::retail::foveation_pass_one))!=MH_OK||MH_QueueEnableHook((void*)(base+bvr::retail::foveation_pass_two))!=MH_OK)return false;
    enabled=true;return true;
}
}
#endif
