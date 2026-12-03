// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_servo.h"
namespace bvr {
struct HandIdleInput {
    Matrix target=identity(),physical=identity();
    Vec3 velocity{},omega{};
    float curl[5]{};
    uint64_t skeleton[5]{}; // SOMA's valid bit plus four 12-bit flexion values
    bool tracked=false,contact=false,interactive=false;
    // A native-owned immutable last-safe target is a physics source, never
    // tracked input or permission. Exactly one source must be active.
    bool retainedSafe=false;
    Vec3 trackedOmega{};
    bool trackedOmegaValid=false;
};
struct HandIdleDecision {bool valid=false,parked=false,sleep=false,wake=false;};
inline bool idleFingerChanged(uint64_t a,uint64_t b) {
    constexpr uint64_t valid=uint64_t{1}<<63;
    if((a^b)&valid)return true;
    if(!(a&valid))return false;
    for(unsigned d=0;d<4;++d) {
        int delta=int((a>>(12*d))&4095)-int((b>>(12*d))&4095);
        if(delta>12||delta<-12)return true;
    }
    return false;
}
inline float idleRotationDistance(const Matrix& a,const Matrix& b) {
    float trace=0;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)trace+=a.m[r*4+c]*b.m[r*4+c];
    // The reference's sin-angle measure is appropriate near rest, but is also
    // zero at 180 degrees. A large tracking jump must always wake the hand.
    if(trace<1)return 1;
    auto v=handRotationError(a,b);return std::sqrt(dot(v,v));
}
class HandIdle {
public:
    HandIdleDecision sample(uint64_t ticket,uint64_t step,const HandIdleInput& in) {
        bool valid=ticket&&step&&(in.tracked!=in.retainedSafe)&&rigidMatrix(in.target)&&rigidMatrix(in.physical)&&finite(in.velocity)&&finite(in.omega);
        for(float c:in.curl)valid=valid&&std::isfinite(c)&&c>=0&&c<=1;
        if(!valid){bool wake=parked;reset();return {false,false,false,wake};}
        if(ticket==generation&&step<=lastStep)return {};
        bool wasParked=parked;
        if(ticket!=generation){reset();wasParked=false;}
        else if(step!=lastStep+1)reset();
        generation=ticket;lastStep=step;
        Vec3 delta{in.target.m[3]-anchor.target.m[3],in.target.m[7]-anchor.target.m[7],in.target.m[11]-anchor.target.m[11]};
        bool changed=!haveAnchor||dot(delta,delta)>.0012f*.0012f||idleRotationDistance(anchor.target,in.target)>.007f;
        for(unsigned f=0;f<5;++f)changed=changed||std::fabs(in.curl[f]-anchor.curl[f])>.002f||idleFingerChanged(in.skeleton[f],anchor.skeleton[f]);
        if(changed||in.contact||in.interactive){parked=false;stable=0;}
        // Preserve the anchor while parked. Incremental motion must accumulate
        // against the last active target, not disappear into per-step noise.
        if(parked)return {true,true,false,false};
        anchor=in;haveAnchor=true;
        Vec3 error{in.target.m[3]-in.physical.m[3],in.target.m[7]-in.physical.m[7],in.target.m[11]-in.physical.m[11]};
        const bool settled=!changed&&!in.contact&&!in.interactive&&dot(error,error)<.0025f*.0025f&&
            idleRotationDistance(in.physical,in.target)<.025f&&dot(in.velocity,in.velocity)<.035f*.035f&&dot(in.omega,in.omega)<.2f*.2f;
        if(settled){if(++stable>=15){parked=true;stable=0;}}else stable=0;
        return {true,parked,!wasParked&&parked,wasParked&&!parked};
    }
    void reset(){generation=lastStep=0;stable=0;parked=haveAnchor=false;anchor={};}
private:
    uint64_t generation=0,lastStep=0;
    unsigned stable=0;
    bool parked=false,haveAnchor=false;
    HandIdleInput anchor{};
};
}
