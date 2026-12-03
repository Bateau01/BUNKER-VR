// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include <algorithm>
#include <cstdint>

namespace bvr {
// Tracking-space metres relative to the headset. No locomotion transform,
// physics queries or allocation are involved in recognizing a controller stroke.
class FlourishStroke {
    Vec3 origin_{}, trackingOrigin_{};
    int64_t start_=0, last_=0;
    float remaining_=0;
public:
    Vec3 axis{};
    bool rolling() const { return remaining_>0; }

    void sample(int64_t time,Vec3 hand,Vec3 head,Vec3 right,Vec3 worldRight) {
        const auto relative=subtract(hand,head);
        if(time<=0 || !finite(hand) || !finite(head) || !finite(relative) || !unit(right) || !unit(worldRight)){start_=last_=0;return;}
        if(time==last_)return;
        const bool discontinuity=!last_ || time<last_ || time-last_>100000000;
        last_=time;
        if(discontinuity || rolling() || !start_ || time-start_>200000000){
            origin_=relative;trackingOrigin_=hand;start_=time;return;
        }
        const Vec3 motion=subtract(relative,origin_);
        const auto tracked=subtract(hand,trackingOrigin_);
        if(dot(motion,motion)>.25f*.25f || dot(tracked,tracked)>.25f*.25f){
            origin_=relative;trackingOrigin_=hand;start_=time;return;
        }
        const float across=dot(motion,right);
        const bool vertical=std::fabs(motion.y)>std::fabs(across);
        const float distance=vertical?motion.y:across;
        // A head-only lean also moves the controller relative to the headset.
        // Require the actual controller to travel in the chosen direction.
        const float handDistance=vertical?tracked.y:dot(tracked,right);
        if(std::fabs(distance)<.035f || handDistance*std::copysign(1.f,distance)<.035f)return;
        const float sign=std::copysign(1.f,distance);
        axis=vertical?Vec3{worldRight.x*sign,worldRight.y*sign,worldRight.z*sign}:Vec3{0,-sign,0};
        remaining_=6.2831853f;
        start_=0;
    }

    float advance(float dt,float lead) {
        if(!rolling() || !(dt>0) || !std::isfinite(dt) || !std::isfinite(lead))return 0;
        const float amount=std::min({remaining_,10.f*dt,std::max(0.f,.55f-lead)});
        remaining_-=amount;
        return amount;
    }
};
}
