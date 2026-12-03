// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <algorithm>
#include <cmath>

namespace bvr {
// Original combination_lock mesh, in metres in the stationary housing's
// local frame. The four digits rotate around X. Y and X are preserved.
inline float rollerPadClearance(Vec3 pad,float controllerZ) {
    constexpr float axisZ=.00982194f,radius=.026f;
    if(!finite(pad) || !std::isfinite(controllerZ) || controllerZ<=pad.z ||
       pad.x<-.0344f || pad.x>.0345f || pad.z<=axisZ || pad.z>=axisZ+radius || std::abs(pad.y)>=radius)return 0.f;
    const int index=int(std::round((pad.x+.025963f)/.017334f));
    if(index<0 || index>3 || std::abs(pad.x-(-.025963f+index*.017334f))>=.0084f)return 0.f;
    const float surface=axisZ+std::sqrt(radius*radius-pad.y*pad.y);
    return std::max(0.f,surface-pad.z);
}
}
