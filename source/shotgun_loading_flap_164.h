// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace bvr {
// A new VR loading stroke about the original carrier hinge. Native pump
// articulation remains a separate base pose. These values own no engine data.
class ShotgunLoadingFlap164 {
    uint64_t epoch_=0,clock_=0,step_=0;
    EntityIdentity gun_{};
    float angle_=0;
public:
    static constexpr float limit=.06981317008f; // Four degrees, radians.
    static constexpr float rate=.7f; // radians per actual native second
    static constexpr float pressureTorque=.00005f; // N m, real contact reaction
    void clear(){*this={};}
    bool repeated(uint64_t epoch,const EntityIdentity& gun,uint64_t clock,uint64_t step,float current) const {
        return epoch_==epoch&&gun_==gun&&clock_==clock&&step_==step&&std::isfinite(current)&&std::fabs(current-angle_)<=1e-6f;
    }
    template<class Admissible>
    bool sample(uint64_t epoch,const EntityIdentity& gun,uint64_t clock,uint64_t step,float dt,
                bool permitted,float current,bool pressing,Admissible&& admissible,float& result){
        result=current;
        if(!epoch||gun.isInvalid()||!clock||!step||!std::isfinite(current)||current<0||current>limit)return false;
        if(epoch_&&epoch<epoch_)return false;
        if(epoch_!=epoch||gun_!=gun||clock_!=clock){clear();epoch_=epoch;gun_=gun;clock_=clock;angle_=current;}
        if(std::fabs(current-angle_)>1e-6f||step<step_)return false;
        if(step==step_)return true;
        step_=step;
        if(!permitted||!std::isfinite(dt)||dt<=0||dt>.1f)return true;
        const float target=pressing?std::min(limit,current+rate*dt):std::max(0.f,current-rate*dt);
        if(target==current)return true;
        // Bound each geometric interval to .125 degrees (~.28mm at the
        // furthest lip), including the endpoint. Every interval is checked.
        const unsigned count=std::max(1u,static_cast<unsigned>(std::ceil(std::fabs(target-current)/.002181661565f)));
        for(unsigned i=1;i<=count;++i){
            // End at the exact bounded target that will be collision checked.
            // Rounded multiply/divide at i==count can undershoot zero and
            // poison the next sample's valid [0,limit] state domain.
            const float next=i==count?target:std::clamp(current+(target-current)*float(i)/count,
                std::min(current,target),std::max(current,target));
            if(!admissible(next,pressing))break;
            angle_=next;
        }
        result=angle_;return true;
    }
};
}
