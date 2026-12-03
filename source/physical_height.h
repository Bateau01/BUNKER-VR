// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>

namespace bvr {
// XR-local metres; independent of game-world height, simulation frequency and
// camera animation. A menu does not defer calibration to a different head pose.
class PhysicalHeight {
public:
    void sample(uint64_t input,int64_t frame,uint64_t now,float y,bool valid) {
        if(!input||frame<=0||!valid||!std::isfinite(y)||std::fabs(y)>=100.f){fresh=false;return;}
        if(input!=generation){*this=PhysicalHeight{};generation=input;}
        if(frame<prediction||now<stamp){fresh=false;return;}
        if(frame==prediction)return;
        prediction=frame;stamp=now;height=y;fresh=true;
        // Capture the first valid session pose, even before gameplay. A later
        // explicit calibration replaces it immediately, never after unpause.
        if(!calibrated){standing=y;calibrated=true;low=false;}
    }
    bool calibrate(uint64_t input,uint64_t now){
        if(!available(input,now))return false;
        standing=height;calibrated=true;explicitStanding=true;low=false;return true;
    }
    // R88l: the standing reference for the room anchor's eye height (same XR
    // space). anyCalibration accepts the first-session-pose capture; otherwise
    // only an explicit or restored (saved) calibration qualifies.
    bool standingReference(uint64_t input,bool anyCalibration,float& y)const{
        if(!input||input!=generation||!calibrated||(!anyCalibration&&!explicitStanding)||
           !std::isfinite(standing)||std::fabs(standing)>=100.f)return false;
        y=standing;return true;
    }
    bool read(uint64_t input,uint64_t now,bool& lowered){
        lowered=false;if(!available(input,now)||!calibrated)return false;
        const float drop=standing-height;
        if(drop>=.30f)low=true;
        else if(drop<=.18f)low=false;
        lowered=low;return true;
    }
    void invalidate(){fresh=false;}
    float standingY()const{return standing;}
    void restoreStanding(float y){if(std::isfinite(y)){standing=y;calibrated=true;explicitStanding=true;}}
    bool available(uint64_t input,uint64_t now)const{
        return input&&input==generation&&fresh&&now>=stamp&&now-stamp<=100;
    }
private:
    uint64_t generation=0,stamp=0;int64_t prediction=0;
    float height=0,standing=0;bool fresh=false,calibrated=false,low=false,explicitStanding=false;
};
}
