// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
namespace bvr {
struct AnalogPair {
    float trigger=0,grip=0;
    bool triggerValid=false,gripValid=false;
};
// SOMA S26Q: change roles only on a fresh, valid neutral sample with no
// ownership. Invalid tracking is not release. Reconnect retains applied roles.
class AnalogRoles {
    unsigned requested_=0,applied_=0;
    uint64_t generation_[2]{};
    int64_t sample_[2]{};
public:
    bool request(unsigned mask){if(mask>3)return false;requested_=mask;return true;}
    unsigned requested()const{return requested_;}
    unsigned applied()const{return applied_;}
    AnalogPair sample(unsigned side,uint64_t generation,int64_t time,AnalogPair physical,bool idle){
        const auto valid=[](bool active,float value){return active&&std::isfinite(value)&&value>=0&&value<=1;};
        physical.triggerValid=valid(physical.triggerValid,physical.trigger);
        physical.gripValid=valid(physical.gripValid,physical.grip);
        if(!physical.triggerValid)physical.trigger=0;
        if(!physical.gripValid)physical.grip=0;
        if(side>1)return {};
        const bool fresh=generation&&time>0&&(generation_[side]!=generation||time>sample_[side]);
        if(fresh){generation_[side]=generation;sample_[side]=time;}
        else if(generation==generation_[side]&&time>0&&time<sample_[side])sample_[side]=time;
        const unsigned bit=1u<<side;
        if(fresh&&idle&&physical.triggerValid&&physical.gripValid&&physical.trigger<.05f&&physical.grip<.05f)
            applied_=(applied_&~bit)|(requested_&bit);
        if(applied_&bit)return {physical.grip,physical.trigger,physical.gripValid,physical.triggerValid};
        return physical;
    }
};
}
