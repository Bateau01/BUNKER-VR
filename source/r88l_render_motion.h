// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R88l (finding 3): the hand target is written once per RENDER (native_physics setNativeHandTarget) but the
// one-hand fore-end model (pump_inertia.h) took a second difference of it every PHYSICS step with a fixed dt.
// With 90 Hz renders and 60/120 Hz steps the target is a staircase (some steps repeat it, some skip a render),
// and the second difference of a staircase is a train of fake accelerations (at 120 Hz about
// +-160 m/s^2 per m/s of hand speed): a hand carried toward the body, or a player walking backward, twitched
// the closed slide open and shut.
//
// This history keeps the per-render samples with their real (QPC) timestamps and evaluates the hand motion on
// a fixed 1/60 s baseline by interpolation: v = (p(t) - p(t-h)) / h, a = (p(t) - 2 p(t-h) + p(t-2h)) / h^2 at
// the newest sample t. That is exactly the 60 Hz second difference the PumpInertia tuning (stiction 30 m/s^2,
// gain 2.2) was made for, now independent of the physics rate and of how renders fall between steps: a
// repeated target never creates a spike, and 60 and 120 Hz physics read the same motion.
// Values only: no engine references. Reset on a new hand/epoch, a sample gap over 100 ms, or a jump over
// 25 cm (recentre, teleport: never a jerk, as HandTargetHistory).
#include "vr_math.h"
#include <cmath>
#include <cstdint>
namespace bvr {
class RenderMotionHistory {
public:
    static constexpr unsigned capacity=16;
    void reset(){count=0;head=0;hand=0;epoch=0;}
    void push(uint64_t handTicket,uint64_t generation,const Vec3& p,double seconds){
        if(!handTicket||!generation||!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||!std::isfinite(seconds)){reset();return;}
        if(handTicket!=hand||generation!=epoch){reset();hand=handTicket;epoch=generation;}
        if(count){
            const Sample& last=at(0);
            const double gap=seconds-last.t;
            const float dx=p.x-last.p.x,dy=p.y-last.p.y,dz=p.z-last.p.z;
            if(gap<0||gap>.1||dx*dx+dy*dy+dz*dz>.25f*.25f){count=0;head=0;}
            // A second write inside one render (< 2 ms) refines that render's sample, never a new interval.
            else if(gap<.002){Sample& s=slot(0);s.p=p;return;}
        }
        head=(head+1)%capacity;samples[head]={p,seconds};if(count<capacity)++count;
    }
    // Motion at the newest sample on baseline h (seconds). False until the samples span 2h, or when the newest
    // sample is older than `maxAge` at `now` (a stalled or lost target is no motion).
    bool estimate(uint64_t handTicket,uint64_t generation,double now,double h,double maxAge,Vec3& velocity,Vec3& acceleration)const{
        velocity={};acceleration={};
        if(!count||handTicket!=hand||generation!=epoch||!(h>0)||!std::isfinite(now))return false;
        const Sample& newest=at(0);
        if(now<newest.t-.001||now-newest.t>maxAge)return false;
        Vec3 p1{},p2{};
        if(!positionAt(newest.t-h,p1)||!positionAt(newest.t-2*h,p2))return false;
        const float inv=float(1.0/h),inv2=float(1.0/(h*h));
        velocity={(newest.p.x-p1.x)*inv,(newest.p.y-p1.y)*inv,(newest.p.z-p1.z)*inv};
        acceleration={(newest.p.x-2*p1.x+p2.x)*inv2,(newest.p.y-2*p1.y+p2.y)*inv2,(newest.p.z-2*p1.z+p2.z)*inv2};
        return std::isfinite(acceleration.x)&&std::isfinite(acceleration.y)&&std::isfinite(acceleration.z)&&
            std::isfinite(velocity.x)&&std::isfinite(velocity.y)&&std::isfinite(velocity.z);
    }
    unsigned size()const{return count;}
private:
    struct Sample {Vec3 p{};double t=0;};
    const Sample& at(unsigned back)const{return samples[(head+capacity-back)%capacity];}
    Sample& slot(unsigned back){return samples[(head+capacity-back)%capacity];}
    // Linear interpolation between the two samples bracketing t (newest first).
    bool positionAt(double t,Vec3& out)const{
        for(unsigned i=0;i+1<count;++i){
            const Sample& later=at(i);const Sample& earlier=at(i+1);
            if(earlier.t<=t&&t<=later.t){
                const double span=later.t-earlier.t;
                const float w=span>1e-9?float((t-earlier.t)/span):1.f;
                out={earlier.p.x+(later.p.x-earlier.p.x)*w,earlier.p.y+(later.p.y-earlier.p.y)*w,earlier.p.z+(later.p.z-earlier.p.z)*w};
                return true;
            }
        }
        return false;
    }
    Sample samples[capacity]{};
    unsigned count=0,head=0;
    uint64_t hand=0,epoch=0;
};
}
