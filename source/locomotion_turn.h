// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
namespace bvr {
class LocomotionTurn {
    uint64_t epoch=0,world=0,generation=0,stamp=0,lastStep=0;
    int64_t prediction=0;
    unsigned mode=0;
    float axis=0,pending=0;
    bool valid=false,armed=false;
    void invalidate(){axis=pending=0;valid=false;armed=false;}
public:
    unsigned setting()const{return mode;}
    void clear(){const auto saved=mode;*this=LocomotionTurn{};mode=saved;}
    bool configure(unsigned value){if(value>3)return false;if(mode!=value){mode=value;clear();}return true;}
    void context(uint64_t e,uint64_t w,uint64_t g){if(e!=epoch||w!=world||g!=generation){clear();epoch=e;world=w;generation=g;}}
    bool publish(uint64_t now,int64_t frame,bool active,float raw){
        if(mode==3){invalidate();return false;}
        if(!epoch||!world||!generation||!active||frame<=0||frame<prediction||now<stamp||
            !std::isfinite(raw)||std::fabs(raw)>1){invalidate();return false;}
        if(frame==prediction)return false;
        if(prediction&&now-stamp>100)invalidate();
        prediction=frame;stamp=now;
        const float magnitude=std::fabs(raw);
        if(magnitude<.25f)armed=true;
        if(!valid){if(!armed)return false;valid=true;}
        if(mode==0){axis=magnitude<=.18f?0:std::copysign((magnitude-.18f)/.82f,raw);return true;}
        axis=0;
        if(armed&&magnitude>.70f){armed=false;if(pending==0)pending=std::copysign(mode==1?.5235987756f:.7853981634f,raw);}
        return true;
    }
    bool take(uint64_t e,uint64_t w,uint64_t g,uint64_t now,uint64_t step,float dt,float& radians,bool& snap){
        radians=0;snap=false;
        if(e!=epoch||w!=world||g!=generation||now<stamp||now-stamp>100||
            !std::isfinite(dt)||dt<.0005f||dt>.1f){invalidate();return false;}
        if(mode==3||!valid||!step||step<=lastStep)return false;
        lastStep=step;snap=mode!=0;
        if(snap){radians=pending;pending=0;return radians!=0;}
        // SOMA's normal maximum: 0.08 radians at 60 updates/s. Bunker native
        // look consumes angular deltas. R88l: the native look speed multiplier
        // (mfLookSpeedMul) no longer scales VR turns (turn_patches.py); a zero
        // multiplier still blocks them as a native look restriction.
        radians=axis*4.8f*dt;return radians!=0;
    }
};
}
