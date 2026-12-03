// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include "hand_frame.h"
#include "rotation_vector.h"
#include <algorithm>
#include <cstdint>

namespace bvr {
// SOMA 1.04 S26EB: H541 six-row root servo, H528 target feed-forward,
// H5756BU/BW split wrist authority at physical story controls. No permission to
// activate an item or button is implied by choosing a compliant servo mode.
enum class HandServoMode { Free, Contact, PhysicalControl };
struct ServoAxisLaw {float kp,kd,force,acceleration,stiffness;};
struct HandServoLaw {ServoAxisLaw linear,angular;};
inline HandServoLaw handServoLaw(HandServoMode mode) {
    const ServoAxisLaw freeLinear{324,38,72,220,.995f};
    const ServoAxisLaw freeAngular{260,32,1.60f,300,.995f};
    if(mode==HandServoMode::PhysicalControl)
        return {{36,12,6,22,.65f},freeAngular};
    if(mode==HandServoMode::Contact)
        return {{92,30,18,70,.90f},{100,24,.42f,120,.90f}};
    return {freeLinear,freeAngular};
}
// Preserve the original normal spring drive after shortening a wrist target.
// The remaining clearance also bounds how far this drive can close in one step.
inline float heldChairNormalSpeed(float normalSpeed,float shortened,float clearance,float dt,const ServoAxisLaw& law) {
    if(normalSpeed>0.f || clearance<=.0005f || !(dt>.0001f && dt<=.1f) || law.kd<=0.f)
        return std::max(0.f,normalSpeed);
    const float requested=-normalSpeed+std::max(0.f,shortened)*law.kp/law.kd;
    return -std::min(requested,clearance*.5f/dt);
}
inline Vec3 handRotationError(const Matrix& from,const Matrix& to) {
    // True shortest-angle error remains nonzero at a half turn. Limits on
    // acceleration and row force still bound the physical correction.
    return worldRotationVector(from,to);
}
inline Vec3 servoClampLength(Vec3 value,float maximum) {
    float length=std::sqrt(dot(value,value));
    if(length>maximum) {float scale=maximum/length;value={value.x*scale,value.y*scale,value.z*scale};}
    return value;
}
struct HandServoTarget {
    Matrix pose=identity();
    Vec3 velocity{},omega{};
};
// Reduce only relative closing drive between touching hands. Equal displacement
// and velocity from walking or turning remain common to the pair.
inline void limitPeerHandClosing(HandServoTarget& target,Vec3 towardPeer,float closingLead,float closingSpeed) {
    const float offset=.5f*std::max(0.f,closingLead-.003f);
    target.pose.m[3]-=towardPeer.x*offset;
    target.pose.m[7]-=towardPeer.y*offset;
    target.pose.m[11]-=towardPeer.z*offset;
    if(closingLead<=0.f)return;
    const float speed=.5f*std::max(0.f,closingSpeed);
    target.velocity.x-=towardPeer.x*speed;
    target.velocity.y-=towardPeer.y*speed;
    target.velocity.z-=towardPeer.z*speed;
}
// Newton velocities are at COM. The tracked/held target is the hand root.
// Express both linear drive points at COM without changing either body frame,
// its physical mass distribution, or the independently driven orientation.
inline bool handServoMassFrames(const Matrix& body,const HandServoTarget& root,Vec3 localCOM,
                                Matrix& massBody,HandServoTarget& massTarget) {
    if(!rigidMatrix(body)||!rigidMatrix(root.pose)||!finite(localCOM)||!finite(root.velocity)||!finite(root.omega))return false;
    const Vec3 current=transform(body,localCOM),desired=transform(root.pose,localCOM);
    const Vec3 arm{desired.x-root.pose.m[3],desired.y-root.pose.m[7],desired.z-root.pose.m[11]};
    const Vec3 extra=cross(root.omega,arm);
    HandServoTarget next=root;
    next.pose.m[3]=desired.x;next.pose.m[7]=desired.y;next.pose.m[11]=desired.z;
    next.velocity={root.velocity.x+extra.x,root.velocity.y+extra.y,root.velocity.z+extra.z};
    if(!finite(current)||!finite(desired)||!finite(next.velocity))return false;
    massBody=body;massBody.m[3]=current.x;massBody.m[7]=current.y;massBody.m[11]=current.z;
    massTarget=next;return true;
}
class HandTargetHistory {
public:
    bool sample(uint64_t epoch,uintptr_t body,uint64_t step,const Matrix& pose,float dt,HandServoTarget& out) {
        if(!epoch||!body||!rigidMatrix(pose)||!std::isfinite(dt)||dt<=0) {reset();return false;}
        // The physics owner calls once per step. Duplicate/out-of-order samples
        // cannot create a velocity impulse or advance a body generation.
        if(valid&&epoch==generation&&body==identity&&step<=lastStep)return false;
        if(dt<.001f||dt>.1f)dt=1.f/60.f;
        HandServoTarget next;next.pose=pose;
        // R88i (audit: the target is written per RENDER, sampled here per physics STEP; at 120 Hz physics on a 90 Hz
        // display about one step in four reuses the same target, so the feed-forward read 0 there and ~1.33x the real
        // speed on the next step, rippling the free hand): only when physics steps are shorter than a display frame
        // (dt < 1/80 s, the 120 Hz option), a single repeated target keeps the previous feed-forward and the next
        // fresh target's velocity is taken over the two steps since the last change. At 60 Hz physics (dt 1/60) a
        // repeated target is a stopped hand, and the native rule (velocity 0 on the repeat, per-step difference on
        // the next change) is kept exactly. (1843 kept the velocity for two steps at any rate.)
        if(valid&&epoch==generation&&body==identity&&step==lastStep+1) {
            const bool repeated=sameTarget(previous,pose);
            const bool renderGaps=dt<1.f/80.f;
            const uint64_t span=step>changed?step-changed:1;
            if(repeated&&renderGaps&&span<=1){next.velocity=lastVelocity;next.omega=lastOmega;}
            else if(!repeated){
                Vec3 delta{pose.m[3]-previous.m[3],pose.m[7]-previous.m[7],pose.m[11]-previous.m[11]};
                if(dot(delta,delta)<.25f*.25f) {
                    const float elapsed=dt*float(renderGaps&&span==2?2:1);
                    next.velocity=servoClampLength({delta.x/elapsed,delta.y/elapsed,delta.z/elapsed},6);
                    Vec3 rotation=handRotationError(previous,pose);
                    next.omega=servoClampLength({rotation.x/elapsed,rotation.y/elapsed,rotation.z/elapsed},16);
                }
            }
        }
        if(!valid||epoch!=generation||body!=identity||!sameTarget(previous,pose))changed=step;
        lastVelocity=next.velocity;lastOmega=next.omega;
        previous=pose;generation=epoch;identity=body;lastStep=step;valid=true;out=next;return true;
    }
    void reset(){valid=false;generation=0;identity=0;lastStep=0;changed=0;lastVelocity={};lastOmega={};}
    bool lastPose(Matrix& out)const {if(!valid)return false;out=previous;return true;}
private:
    static bool sameTarget(const Matrix& a,const Matrix& b){for(unsigned i=0;i<12;++i)if(a.m[i]!=b.m[i])return false;return true;}
    Matrix previous{};
    Vec3 lastVelocity{},lastOmega{};
    uint64_t generation=0,lastStep=0,changed=0;
    uintptr_t identity=0;
    bool valid=false;
};
struct HandServoRows {
    Vec3 linearAcceleration{},angularAcceleration{},rotationError{};
    HandServoLaw law{};
};
inline bool handServoRows(const Matrix& body,Vec3 velocity,Vec3 omega,
                          const HandServoTarget& target,HandServoMode mode,HandServoRows& result) {
    if(!rigidMatrix(body)||!rigidMatrix(target.pose)||!finite(velocity)||!finite(omega)||
       !finite(target.velocity)||!finite(target.omega))return false;
    HandServoRows next;next.law=handServoLaw(mode);
    next.rotationError=handRotationError(body,target.pose);
    const float translation[]{target.pose.m[3]-body.m[3],target.pose.m[7]-body.m[7],target.pose.m[11]-body.m[11]};
    const float rotation[]{next.rotationError.x,next.rotationError.y,next.rotationError.z};
    const float dv[]{target.velocity.x-velocity.x,target.velocity.y-velocity.y,target.velocity.z-velocity.z};
    const float dw[]{target.omega.x-omega.x,target.omega.y-omega.y,target.omega.z-omega.z};
    float linear[3]{},angular[3]{};
    for(unsigned a=0;a<3;++a) {
        const auto& l=next.law.linear;const auto& w=next.law.angular;
        linear[a]=std::clamp(l.kp*translation[a]+l.kd*dv[a],-l.acceleration,l.acceleration);
        angular[a]=std::clamp(w.kp*rotation[a]+w.kd*dw[a],-w.acceleration,w.acceleration);
    }
    next.linearAcceleration={linear[0],linear[1],linear[2]};
    next.angularAcceleration={angular[0],angular[1],angular[2]};
    result=next;return true;
}
}
