// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cmath>
namespace bvr {
// Explicit administrative recovery, never an acquisition or throw gesture.
// Prediction time is in OpenXR nanoseconds. Duplicate viewports cannot advance
// the hold. A lost context requires release before another deliberate hold.
class HandResetHold {
public:
    void clear(){*this=HandResetHold{};}
    bool sample(uint64_t e,uint64_t g,int64_t prediction,uint64_t now,
                bool eligible,int button,float x,float y){
        if(!eligible||!e||!g||prediction<=0||button<0||!std::isfinite(x)||!std::isfinite(y)){
            clear();return false;
        }
        if(e!=epoch||g!=generation||prediction<last||now<stamp||(last&&now-stamp>150)){
            clear();epoch=e;generation=g;
        }
        if(prediction==last)return false;
        last=prediction;stamp=now;
        if(button==0){armed=true;start=0;return false;}
        if(!armed)return false;
        if(std::fabs(x)>=.25f||std::fabs(y)>=.25f){start=0;return false;}
        if(!start){start=prediction;return false;}
        if(prediction-start<1000000000ll)return false;
        armed=false;start=0;return true;
    }
private:
    uint64_t epoch=0,generation=0,stamp=0;int64_t last=0,start=0;bool armed=false;
};
}
