// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include "hand_frame.h"
#include <algorithm>
#include <cmath>
namespace bvr {
// R27 (user 2026-11-14: "The one-handed pump should still use the animated
// bone ... If I perform the quick up-down motion while one-hand holding the
// slide, it should perform the pump. The collision and physics used for the
// slide causes too many issues.")
//
// One hand holds the shotgun by its fore-end. The gun follows that hand as one
// rigid assembly; the only thing that moves on it is the slide's travel, one
// number, as an animated bone's would be. The travel follows the receiver's
// inertia: the hand accelerates the fore-end, the receiver (the rest of the
// gun) lags behind along the rail. In the fore-end's frame the receiver
// accelerates by (gravity - hand acceleration) along the rail, so the
// fore-end's travel on the receiver accelerates by (hand acceleration -
// gravity) along the rail axis.
//
// Friction makes it a deliberate action: below `stiction` (more than 1 g, so
// neither gravity in any orientation nor ordinary carrying moves the slide)
// nothing happens; a sharp jerk breaks it free and it runs to a stop. Not a
// Newton body: no joint, no contacts, nothing to displace.
struct PumpInertiaTuning {
    // m/s^2 along the rail needed to start the slide. Gravity (9.8) plus a
    // walking bob along the rail (5 cm at 2 Hz: 7.9) must stay below it; a
    // deliberate flick is 30-60 (15 cm in 0.12 s peaks at 62).
    float stiction=30.f;       // (with `gain` 2.2: 9.8 + 2.2 * 7.9 = 27.2 stays below)
    float friction=6.f;        // m/s^2 lost as the closed slide breaks free
    // Hand acceleration counts this much (true inertia is 1): with 1, a 15 cm
    // flick moves the slide about 5 cm in its accelerating half, short of the
    // rear stop; a controller flick is shorter than a real two-armed rack.
    float gain=2.2f;
    // m/s^2 toward closed while the slide is open: more than gravity, so an
    // open slide closes in every orientation.
    float returnBias=11.f;
    float maximum=250.f;       // m/s^2 clamp on a tracking spike
    float restSpeed=.03f;      // m/s below which the closed slide sticks again
    // R28 (tr-pumpflick r28g-i, per-frame trace: every down-up flick racked
    // twice, the second time in the middle of a slow return, when the gun body
    // stalled for a step while moving toward the muzzle; a stall reads as a
    // jerk toward the stock). The closed slide opens only while the fore-end
    // is actually MOVING toward the stock at this speed or more: the down-stroke
    // of the user's flick. Braking a muzzle-ward motion never opens it, so one
    // down-up is one rack however sharp the return.
    float openSpeed=.25f;
};
class PumpInertia {
public:
    void reset(){samples=0;speed=0;valid=false;lastStep=0;motion={};}
    // R88l (finding 3): the hand's motion for the NEXT step() call, measured from its per-render samples with
    // real timestamps (r88l_render_motion.h) instead of this model's per-step second difference of a target
    // that only changes per render. `available` false (history too short, stale) is "no motion yet", as the
    // first two samples of the per-step path. One-shot: consumed by the next step(); without it step() keeps
    // its original per-step behaviour (unit tests, an untracked hand reading the fore-end body).
    void renderMotion(const Vec3& velocity,const Vec3& acceleration,bool available){
        motion.velocity=velocity;motion.acceleration=acceleration;motion.available=available;motion.armed=true;
    }
    void clearRenderMotion(){motion={};}
    // R30: call once per physics step before step(). A step the model did not
    // see (the hold was not driven) breaks the hand's motion history: the next
    // sample is a new start, never a jerk across the gap (1335 trace: a flick
    // across six skipped steps read as one 80 mm jump).
    void continuity(uint64_t physicsStep){if(!lastStep||physicsStep!=lastStep+1)samples=0;lastStep=physicsStep;}
    bool initialised()const{return valid;}
    float travel()const{return position;}
    void seat(float travel){position=travel;speed=0;valid=true;}
    // axis: unit world direction of increasing travel (closed -> rear) of the
    // fore-end on the receiver. hand: the fore-end's world position this step.
    // Returns the new travel in [0, length] metres.
    float step(const Vec3& axis,float length,const Vec3& hand,float dt,const PumpInertiaTuning& tune=PumpInertiaTuning{}) {
        const RenderMotion supplied=motion;motion={};   // R88l: one-shot
        if(!valid||!finite(axis)||!finite(hand)||!std::isfinite(length)||length<=0||!std::isfinite(dt)||dt<=.0005f||dt>.1f){
            samples=0;speed=0;return position;
        }
        Vec3 acceleration{};
        float along=samples>=1?dot(Vec3{hand.x-last.x,hand.y-last.y,hand.z-last.z},axis)/dt:0.f;
        if(supplied.armed){
            // R88l (finding 3): per-render motion on its real timeline; the same teleport rejection and clamp.
            along=0.f;
            if(supplied.available&&finite(supplied.acceleration)&&finite(supplied.velocity)){
                along=dot(supplied.velocity,axis);
                acceleration=supplied.acceleration;
                const float magnitude=std::sqrt(dot(acceleration,acceleration));
                if(!std::isfinite(magnitude)||magnitude>4*tune.maximum){speed=0;acceleration={};along=0.f;}
                else if(magnitude>tune.maximum){const float s=tune.maximum/magnitude;acceleration={acceleration.x*s,acceleration.y*s,acceleration.z*s};}
            }
        }
        else if(samples>=2){
            acceleration={(hand.x-2*last.x+previous.x)/(dt*dt),(hand.y-2*last.y+previous.y)/(dt*dt),(hand.z-2*last.z+previous.z)/(dt*dt)};
            const float magnitude=std::sqrt(dot(acceleration,acceleration));
            // A teleport (recentre, snap turn, tracking loss) is not a jerk.
            if(!std::isfinite(magnitude)||magnitude>4*tune.maximum){samples=0;speed=0;acceleration={};}
            else if(magnitude>tune.maximum){const float s=tune.maximum/magnitude;acceleration={acceleration.x*s,acceleration.y*s,acceleration.z*s};}
        }
        previous=last;last=hand;if(samples<2)++samples;
        const Vec3 gravity{0,-9.81f,0};
        const float drive=dot(Vec3{tune.gain*acceleration.x-gravity.x,tune.gain*acceleration.y-gravity.y,tune.gain*acceleration.z-gravity.z},axis);
        if(position<=0&&std::fabs(speed)<=tune.restSpeed){
            // Closed and at rest: only a jerk beyond stiction opens it.
            if(drive<tune.stiction||!(along>=tune.openSpeed)){speed=0;return position;}
            speed=(drive-tune.friction)*dt;
        }else{
            // Open or moving: the slide always comes back to closed (the
            // receiver's weight does that in the usual muzzle-up hold; the
            // bias makes it so in any orientation), unless the hand's motion
            // is still carrying it rearward.
            speed+=(drive-tune.returnBias)*dt;
        }
        position+=speed*dt;
        if(position<=0){position=0;speed=0;}
        if(position>=length){position=length;speed=0;}
        return position;
    }
private:
    struct RenderMotion {Vec3 velocity{},acceleration{};bool available=false,armed=false;};
    RenderMotion motion{};   // R88l
    Vec3 last{},previous{};
    float position=0,speed=0;
    unsigned samples=0;
    uint64_t lastStep=0;
    bool valid=false;
};
}
