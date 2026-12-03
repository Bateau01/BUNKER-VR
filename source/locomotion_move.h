// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_geometry.h"
#include <algorithm>
#include <cstdint>
namespace bvr {
// Value-only owner-thread input. Stick XY is right/forward. Publish world body
// heading and native camera yaw from the same rendered sample (radians).
// Keep their relative angle: native movement applies the current body yaw,
// including turns occurring between XR samples. Native speed units remain.
class LocomotionMove {
    uint64_t epoch=0,world=0,generation=0,stamp=0,lastStep=0;
    int64_t prediction=0;
    float x=0,y=0,heading=0;
    bool valid=false,neutralRequired=true;
    void invalidate(){x=y=0;valid=false;neutralRequired=true;}
public:
    void clear(){*this=LocomotionMove{};}
    void context(uint64_t e,uint64_t w,uint64_t g){
        if(e!=epoch||w!=world||g!=generation){clear();epoch=e;world=w;generation=g;}
    }
    bool publish(uint64_t now,int64_t frame,bool active,float rawX,float rawY,float worldYaw,float nativeYaw=0){
        if(!epoch||!world||!generation||!active||frame<=0||frame<prediction||now<stamp||
            !std::isfinite(rawX)||!std::isfinite(rawY)||!std::isfinite(worldYaw)||!std::isfinite(nativeYaw)||
            std::fabs(rawX)>1||std::fabs(rawY)>1){invalidate();return false;}
        if(frame==prediction)return false; // Never refresh age from a second eye.
        if(prediction&&now-stamp>100)invalidate();
        prediction=frame;stamp=now;heading=worldYaw-nativeYaw;
        const float radius=std::sqrt(rawX*rawX+rawY*rawY);
        if(neutralRequired){if(radius>.18f)return false;neutralRequired=false;}
        x=y=0;
        if(radius>.18f){const float scale=(std::min(radius,1.f)-.18f)/(.82f*radius);x=rawX*scale;y=rawY*scale;}
        valid=true;return true;
    }
    bool read(uint64_t e,uint64_t w,uint64_t g,uint64_t now,uint64_t step,float playerYaw,Vec3& out){
        out={};
        if(e!=epoch||w!=world||g!=generation||!std::isfinite(playerYaw)||now<stamp||now-stamp>100){invalidate();return false;}
        if(!valid||neutralRequired||!step||step<=lastStep)return false;
        lastStep=step;
        const float angle=heading,c=std::cos(angle),s=std::sin(angle);
        out={c*x-s*y,s*x+c*y,0};return finite(out);
    }
    // Same freshness/neutral/once-per-step rules; stick XY unrotated.
    bool readRaw(uint64_t e,uint64_t w,uint64_t g,uint64_t now,uint64_t step,Vec3& out){
        out={};
        if(e!=epoch||w!=world||g!=generation||now<stamp||now-stamp>100){invalidate();return false;}
        if(!valid||neutralRequired||!step||step<=lastStep)return false;
        lastStep=step;out={x,y,0};return finite(out);
    }
};
}
