// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
namespace bvr {
// Inputs are current WORLD-space frames, not displaced rendered/physical hands.
// The body's horizontal estimate is shared with holsters. Other modes require
// the chosen tracked frame; loss must not silently change movement direction.
inline bool movementHeading(unsigned mode,const Matrix* body,const Matrix* head,
                            const Matrix* left,const Matrix* right,float& yaw,const Matrix* waist=nullptr) {
    yaw=0;
    const Matrix* frames[]{body,head,left,right,waist};
    if(mode>=5||!frames[mode]||!rigidMatrix(*frames[mode]))return false;
    const auto& m=*frames[mode];
    const float horizontal=std::sqrt(m.m[2]*m.m[2]+m.m[10]*m.m[10]);
    if(horizontal<.25f)return false;
    yaw=std::atan2(m.m[2],m.m[10]);
    return std::isfinite(yaw);
}
}
