// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
namespace bvr {
// Private input fixture only: right-handed axis, radians, xyzw quaternion.
// It supplies tracking input; no engine object/hand/body pose is assigned.
inline bool sourceAxisRotation(Vec3 axis,float angle,Quat& rotation) {
    rotation={};
    if(!finite(axis)||!std::isfinite(angle)||std::fabs(angle)>3.141593f)return false;
    const double norm=double(axis.x)*axis.x+double(axis.y)*axis.y+double(axis.z)*axis.z;
    if(!std::isfinite(norm)||norm<1e-12)return false;
    const float scale=static_cast<float>(std::sin(double(angle)*.5)/std::sqrt(norm));
    rotation={axis.x*scale,axis.y*scale,axis.z*scale,static_cast<float>(std::cos(double(angle)*.5))};
    return true;
}
}
