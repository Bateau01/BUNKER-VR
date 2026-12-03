// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_animation.h"

namespace bvr {
// A value-only animation blend. No engine references survive a callback.
// Bunker 1404e2ec0/1403168e0: positive-W quaternion hemisphere, weighted
// translation in parent units; normalize accumulated orientation on apply.
struct CameraPoseBlend {
    Vec3 translation{};
    Quat rotation{0,0,0,0};
    float weight=0;
    bool add(AnimationSample sample,float amount) {
        if(!finite(sample.translation)||!std::isfinite(amount)||amount<0||amount>1||
           !normalizeAnimationQuat(sample.rotation))return false;
        if(amount==0)return true;
        auto q=sample.rotation;
        if(q.w<0){q.x=-q.x;q.y=-q.y;q.z=-q.z;q.w=-q.w;}
        if(rotation.x*q.x+rotation.y*q.y+rotation.z*q.z+rotation.w*q.w<0){
            q.x=-q.x;q.y=-q.y;q.z=-q.z;q.w=-q.w;
        }
        translation.x+=amount*sample.translation.x;
        translation.y+=amount*sample.translation.y;
        translation.z+=amount*sample.translation.z;
        rotation.x+=amount*q.x;rotation.y+=amount*q.y;
        rotation.z+=amount*q.z;rotation.w+=amount*q.w;weight+=amount;
        return std::isfinite(weight)&&finite(translation);
    }
    bool local(const Matrix& bind,const Matrix& pre,Matrix& result,bool uniformNeutral=false) const {
        if(!std::isfinite(weight)||weight<=.0001f||weight>1.0002f)return false;
        if(!uniformNeutral&&std::fabs(weight-1.f)>.0002f)return false;
        Vec3 position=translation;
        // A counterfactual made solely from one neutral pose must remain that
        // pose when a native fade temporarily sums below one. This is NOT a
        // replacement for native partial-layer blending of actual animation.
        if(uniformNeutral){position.x/=weight;position.y/=weight;position.z/=weight;}
        // Native pre-transform precedes animation, and does not rotate the
        // parent-space animated translation. See bob907-native-order.json.
        return applyNativeAnimation(multiply(bind,pre),{position,rotation},result);
    }
};
}
