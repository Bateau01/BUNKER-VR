// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include <algorithm>
#include <cstdint>
#include <limits>
namespace bvr {
// Bounds of the placed mesh and eye centres share HPL world coordinates.
inline bool holsterGuideEyeClear(Vec3 eye,Vec3 lo,Vec3 hi,float clearance) {
    if(!finite(eye)||!finite(lo)||!finite(hi)||lo.x>hi.x||lo.y>hi.y||lo.z>hi.z||
       !std::isfinite(clearance)||clearance<=0)return false;
    const Vec3 d{eye.x-std::clamp(eye.x,lo.x,hi.x),eye.y-std::clamp(eye.y,lo.y,hi.y),
                 eye.z-std::clamp(eye.z,lo.z,hi.z)};
    return dot(d,d)>clearance*clearance;
}
// Adapted from S26HQ's tracked-wrist volume, not the displaced hand mesh.
// Input is shoulder-local physical metres; +Z is rearward. Callers must
// retain one snapshot for feedback and release and own native authorization.
inline float shoulderScore(Vec3 p,float radius,bool deposit) {
    if(!finite(p)||!std::isfinite(radius)||radius<.05f||radius>.34f)
        return std::numeric_limits<float>::infinity();
    const float x=p.x/(radius*1.5f),y=p.y/radius;
    const float z=p.z/(radius*.65f+(p.z>0?.08f:0.f));
    const float core=x*x+y*y+z*z;
    if(!deposit||p.z<=0)return core;
    const float ly=(p.y+.08f)/(radius+.025f),rz=radius*.65f+.04f;
    const float lz=(p.z-rz)/rz;
    return std::fmin(core,x*x+ly*ly+lz*lz);
}
// Backpack retrieval: extend the empty hand's reach over the shoulder and
// keep the lower rear stow lobe out of the draw window. Both use slot metres.
inline float backpackRetrievalScore(Vec3 p,float radius) {
    p.y/=p.y>=0.f?1.10f:.90f;
    return shoulderScore(p,radius,false);
}
struct ShoulderIdentity {
    // Native significant ID fields plus separately validated world epoch.
    uint32_t a=0,b=0,c=0;
    bool operator==(const ShoulderIdentity& o)const{return a==o.a&&b==o.b&&c==o.c;}
};
class ShoulderDeposit {
    ShoulderIdentity item_{};
    uint64_t epoch_=0,step_=0,now_=0,ready_=0;
    unsigned slot_=0;
    bool active_=false;
public:
    void clear(){*this={};}
    bool sample(ShoulderIdentity item,unsigned slot,uint64_t epoch,uint64_t step,uint64_t now,
                bool eligible,Vec3 wrist,float radius) {
        if(!eligible||slot>1||!epoch||!step||!std::isfinite(radius)||radius<.05f||radius>.30f) {clear();return false;}
        if(active_&&(epoch!=epoch_||!(item==item_)||step<step_||step-step_>1||now<now_))clear();
        if(active_&&slot!=slot_)return false;
        // Repeated calls in a simulation step cannot extend the grace clock.
        if(active_&&step==step_)return true;
        const bool inside=shoulderScore(wrist,radius,true)<=1.f;
        const bool exit=active_&&shoulderScore(wrist,radius+.02f,true)<=1.f;
        const bool grace=active_&&now-ready_<=120&&shoulderScore(wrist,radius+.04f,true)<=1.f;
        if(!inside&&!exit&&!grace){clear();return false;}
        item_=item;slot_=slot;epoch_=epoch;step_=step;now_=now;active_=true;
        if(inside||exit)ready_=now;
        return true;
    }
};
class ShoulderEntry {
    uint64_t epoch_=0,step_=0,start_=0,now_=0,ownership_=0;
    bool active_=false;
public:
    void clear(){*this={};}
    bool sample(uint64_t epoch,uint64_t step,uint64_t now,uint64_t ownership,
                bool valid,bool held,bool edge,bool busy) {
        if(!valid||!held||busy||!epoch||!step){clear();return false;}
        if(epoch_==epoch&&step_==step)return active_; // one edge per sample, including after take
        if(active_&&(epoch!=epoch_||ownership!=ownership_||step<step_||step-step_>1||now<now_))clear();
        if(edge&&(!active_||step!=step_)) {
            start_=now;epoch_=epoch;ownership_=ownership;active_=true;
        }
        if(!active_||now<start_||now-start_>250){clear();return false;}
        step_=step;now_=now;return true;
    }
    bool take(bool inside,bool eligible) {
        if(!active_||!inside||!eligible)return false;
        active_=false;return true; // consume before any engine callback
    }
};
}
