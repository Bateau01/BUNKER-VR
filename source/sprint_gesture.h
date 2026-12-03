// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
namespace bvr {
// SOMA S26DB gesture, scoped to Bunker's world/input lifetime. All timestamps
// are OpenXR nanoseconds except the separate freshness stamp (milliseconds).
// Read returns intent only: the native movement script still decides CanRun.
class SprintGesture {
    uint64_t epoch=0,world=0,generation=0,stamp=0;
    int64_t last=0,first=0;
    bool ready=false,forward=false,running=false;
public:
    void clear(){*this=SprintGesture{};}
    void sample(uint64_t e,uint64_t w,uint64_t g,int64_t frame,uint64_t now,
                bool eligible,float x,float y){
        if(!e||!w||!g||!eligible||frame<=0||!std::isfinite(x)||!std::isfinite(y)||
           std::fabs(x)>1.f||std::fabs(y)>1.f){clear();return;}
        if(e!=epoch||w!=world||g!=generation||frame<last||now<stamp||
           (last&&(frame-last>250000000LL||now-stamp>250))){
            clear();epoch=e;world=w;generation=g;
        }
        if(frame==last)return; // A second eye cannot add a tap or refresh age.
        last=frame;stamp=now;
        if(x*x+y*y<=.04f){running=false;forward=false;ready=true;}
        if(first&&frame-first>350000000LL)first=0;
        if(ready&&!forward&&y>=.70f&&std::fabs(x)<=.50f){
            forward=true;ready=false;
            if(first){running=true;first=0;}else first=frame;
        }
    }
    bool read(uint64_t e,uint64_t w,uint64_t g,uint64_t now){
        if(e!=epoch||w!=world||g!=generation||now<stamp||now-stamp>100){clear();return false;}
        return last&&running;
    }
};
}
