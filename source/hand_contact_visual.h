// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include "hand_frame.h"
#include <cmath>
#include <cstdint>
namespace bvr {
// Bridge one missing solver manifold while the tracked hands keep their
// mutual pose. World/lifetime checks and swept clearance are checked by the caller.
inline bool sameTouchingHandPair(uint64_t step,uint64_t lastContact,Vec3 previousGap,Vec3 currentGap){
    if(!lastContact || step<lastContact || step-lastContact>1)return false;
    const Vec3 delta{currentGap.x-previousGap.x,currentGap.y-previousGap.y,currentGap.z-previousGap.z};
    const float square=delta.x*delta.x+delta.y*delta.y+delta.z*delta.z;
    return std::isfinite(square)&&square<=.004f*.004f;
}
inline constexpr float handRecoveryTravelLimit=2.f;
// The pair corridor checks the whole swept volume of each hand. Clipping
// the display correction at 20 cm made both wrists jump when solver lag
// crossed that distance during locomotion.
inline bool validTouchingHandTranslation(Vec3 offset) {
    const float squared=offset.x*offset.x+offset.y*offset.y+offset.z*offset.z;
    return std::isfinite(squared) && squared>=.0002f*.0002f &&
           squared<handRecoveryTravelLimit*handRecoveryTravelLimit;
}
// SOMA H57.55DE: render-only translation from the previous physical root to
// the current physical root. Raw controller targets never enter this bridge.
class HandContactVisual {
public:
    bool arm(uint64_t ticket,int64_t time,float duration,const Matrix& before,const Matrix& after) {
        if(!ticket||time<=0||!rigidMatrix(before)||!rigidMatrix(after)||!std::isfinite(duration)) {reset();return false;}
        if(identity&&identity!=ticket)reset();
        const Vec3 change{before.m[3]-after.m[3],before.m[7]-after.m[7],before.m[11]-after.m[11]};
        const float lengthSquared=dot(change,change);
        if(lengthSquared>.060f*.060f){reset();return false;}
        if(lengthSquared<.00050f*.00050f)return false;
        identity=ticket;start=time;seconds=duration>=.005f&&duration<=.050f?duration:1.f/60;
        offset=change;active=true;return true;
    }
    bool apply(uint64_t ticket,int64_t time,Matrix& physicalCopy) {
        if(!active)return false;
        if(ticket!=identity||time<=0||!rigidMatrix(physicalCopy)){reset();return false;}
        const double elapsed=time>=start?double(time-start)*1e-9:0;
        if(elapsed>=seconds){active=false;return false;}
        const float weight=1-float(elapsed/seconds);
        physicalCopy.m[3]+=offset.x*weight;physicalCopy.m[7]+=offset.y*weight;physicalCopy.m[11]+=offset.z*weight;
        return true;
    }
    void reset(){identity=0;start=0;seconds=0;offset={};active=false;}
private:
    uint64_t identity=0;int64_t start=0;float seconds=0;Vec3 offset{};bool active=false;
};
}
