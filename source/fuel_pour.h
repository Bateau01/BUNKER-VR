// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include "hand_frame.h"
#include <cmath>
namespace bvr {
// Values only. Caller resolves fresh native identities and permissions.
// World positions are metres; directions are normalized world-space vectors.
// Durations use fresh controller sample timestamps, never rendered-frame count.
// R24 (user: pouring was "too restrictive (nearly upside down)"; it should be
// an intuitive angle like Henri's native pour). `outward` is the unit direction
// from the container's centre (mesh bounds) to its opening. Liquid leaves once
// the opening is no more than this far above the centre, as a fraction of that
// distance: the canister (opening 37.8 deg off its axis) pours from ~40 deg
// tilted toward the spout (Henri's tool_fuel_use loop swings the can 30-50 deg
// from his hold), ~75 deg sideways, ~120 deg away; a bottle from ~78 deg.
inline constexpr float fuelDispenseMaxUp=.2f;
inline bool fuelDispensing(Vec3 outward,Vec3 up){return dot(outward,up)<=fuelDispenseMaxUp;}
// R86 (user on 1765: tipping the can or bottle over the generator "none of the
// fuel went into the generator"; "If I simply turn it after removing the cap or
// cork, it should go into the generator fuel deposit area"). The pour region is
// where the stream LANDS, not where the spout is: liquid leaves the opening at
// fuelStreamSpeed along `outward` and falls under gravity; it is accepted when
// it crosses the funnel mouth plane inside the radius, from up to
// fuelPourMaxHeight above it. Was: spout within 0-12 cm above and 7 cm of the
// axis, which only a spout steered onto the computed point met.
inline constexpr float fuelPourMaxHeight=.45f,fuelStreamSpeed=.6f,fuelGravity=9.81f;
inline bool fuelStreamLands(Vec3 spout,Vec3 outward,Vec3 mouth,Vec3 up,float radius){
    const Vec3 delta=subtract(spout,mouth);
    const float height=dot(delta,up);
    if(!(height>=0.f&&height<=fuelPourMaxHeight))return false;
    const float vUp=dot(outward,up)*fuelStreamSpeed;
    // Time to fall `height` with initial vertical speed vUp (positive = up).
    const float t=(vUp+std::sqrt(vUp*vUp+2.f*fuelGravity*height))/fuelGravity;
    const Vec3 across{outward.x-up.x*dot(outward,up),outward.y-up.y*dot(outward,up),outward.z-up.z*dot(outward,up)};
    const Vec3 radial=subtract(delta,{up.x*height,up.y*height,up.z*height});
    const float s=fuelStreamSpeed*t;
    const Vec3 landing{radial.x+across.x*s,radial.y+across.y*s,radial.z+across.z*s};
    return dot(landing,landing)<=radius*radius;
}
class FuelPour {
    uint64_t epoch_=0,generation_=0,frame_=0,stamp_=0,elapsed_=0;
    EntityIdentity item_{},target_{};bool committed_=false,inside_=false;
public:
    void clear(){*this=FuelPour{};}
    bool sample(uint64_t epoch,uint64_t generation,EntityIdentity item,EntityIdentity target,
        uint64_t frame,uint64_t now,bool permitted,Vec3 spout,Vec3 outward,Vec3 mouth,Vec3 up,float radius) {
        if(!epoch||!generation||!frame||!finite(spout)||!finite(outward)||!finite(mouth)||!finite(up)||
           !std::isfinite(radius)||radius<.02f||radius>.15f||
           std::fabs(dot(outward,outward)-1.f)>.002f||std::fabs(dot(up,up)-1.f)>.002f) {
            elapsed_=0;inside_=false;frame_=stamp_=0;return false;
        }
        if(epoch!=epoch_||generation!=generation_||item!=item_||target!=target_) {
            clear();epoch_=epoch;generation_=generation;item_=item;target_=target;
        }
        // Revocation must take effect even when a simulation step reuses a
        // controller sample. A committed item cannot be granted twice.
        if(!permitted){elapsed_=0;inside_=false;frame_=frame;stamp_=now;return false;}
        if(committed_||frame<=frame_)return false;
        const bool contiguous=frame_&&now>=stamp_&&now-stamp_<=100;
        const uint64_t dt=contiguous?now-stamp_:0;
        frame_=frame;stamp_=now;
        // The container must be dispensing and its stream must land inside
        // the funnel mouth (R86). This is a pour region, not a solid collider.
        const bool aligned=fuelDispensing(outward,up)&&fuelStreamLands(spout,outward,mouth,up,radius);
        if(!aligned){elapsed_=0;inside_=false;return false;}
        elapsed_=inside_&&contiguous?elapsed_+dt:0;inside_=true;
        if(elapsed_<1000)return false;
        committed_=true;return true;
    }
    float progress()const{return committed_?1.f:float(elapsed_)*.001f;}
};
}
