// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"

namespace bvr {
// The VR setting is apparent world size. OpenXR poses and calibrated body
// offsets are in physical metres; HPL entities remain in their authored units.
struct WorldMetric {
    float unitsPerMetre=1.f;
    static bool fromPercent(unsigned percent, WorldMetric& out) {
        if(percent<50 || percent>200)return false;
        out.unitsPerMetre=100.f/static_cast<float>(percent);
        return true;
    }
    Vec3 toWorldUnits(Vec3 physical) const {
        return {physical.x*unitsPerMetre,physical.y*unitsPerMetre,physical.z*unitsPerMetre};
    }
    Vec3 toPhysical(Vec3 worldOffset) const {
        return {worldOffset.x/unitsPerMetre,worldOffset.y/unitsPerMetre,worldOffset.z/unitsPerMetre};
    }
    Matrix trackingPose(Matrix pose) const {
        pose.m[3]*=unitsPerMetre;pose.m[7]*=unitsPerMetre;pose.m[11]*=unitsPerMetre;
        return pose;
    }
    float handGeometry(bool authoredGrip) const {return authoredGrip?1.f:unitsPerMetre;}
};
// Engine-thread-only. The requested size is committed after a native physics step.
inline WorldMetric gameplayMetric{};
inline WorldMetric requestedGameplayMetric{};
}
