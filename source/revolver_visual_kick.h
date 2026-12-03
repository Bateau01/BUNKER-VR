#pragma once
#include "vr_math.h"

namespace bvr {
// Cosmetic movement relative to the firing grip. Time is seconds after a
// committed shot. The two endpoints meet at zero velocity.
inline Matrix revolverVisualKick(float seconds,Vec3 forward,Vec3 up) {
    if(!(seconds>=0.f && seconds<.16f))return identity();
    const float t=seconds<.024f?seconds/.024f:(.16f-seconds)/.136f;
    const float amount=t*t*(3.f-2.f*t);
    Vec3 axis={forward.y*up.z-forward.z*up.y,forward.z*up.x-forward.x*up.z,forward.x*up.y-forward.y*up.x};
    const float halfAngle=.055f*amount;
    const float s=std::sin(halfAngle);
    Matrix pose;
    if(!poseMatrix({axis.x*s,axis.y*s,axis.z*s,std::cos(halfAngle)},
        {-forward.x*.018f*amount,-forward.y*.018f*amount,-forward.z*.018f*amount},pose))return identity();
    return pose;
}
}
