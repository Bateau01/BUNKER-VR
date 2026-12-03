// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "interaction_hints.h"

namespace bvr {
// Detect a failed withdrawal. Ordinary sustained contact with a wall is
// insufficient: the controller must retreat while the visible hand stays put.
struct RecoveryHint {
    Vec3 firstWrist{};
    float furthestGap=0;
    bool observing=false,withdrawn=false;
    bool sample(Vec3 wrist,Vec3 tracked,bool free){
        using namespace interaction_hint;
        const float gap=length(minus(wrist,tracked));
        if(!free||gap<.18f){*this={};return false;}
        if(!observing||length(minus(wrist,firstWrist))>.035f){
            firstWrist=wrist;furthestGap=length(minus(tracked,firstWrist));observing=true;withdrawn=false;
        }
        const float distance=length(minus(tracked,firstWrist));
        furthestGap=std::max(furthestGap,distance);
        if(furthestGap-distance>.035f)withdrawn=true;
        return withdrawn;
    }
};
}
