// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_geometry.h"
#include "throw_release.h"
#include <cstdint>
namespace bvr {
struct ControllerFrame {
    Matrix grip=identity();
    Vec3 velocity{},angularVelocity{};
    float trigger=0,squeeze=0;
    uint64_t ticket=0;
    // Accepted OpenXR predicted display time, not the publication serial above.
    // Native physical grip press identities use this time domain. Neither value
    // grants an action; obtain snapshots through read's current context checks.
    int64_t prediction=0;
    bool motionValid=false;
};
// Continuing an independently proven owned item is distinct from a new action.
// No trigger, velocity or edge is exposed here. This publication serial is
// separate from ControllerFrame.ticket and OpenXR predicted display time.
struct OwnedControllerPose {
    Matrix grip=identity();float squeeze=0;uint64_t ticket=0;int64_t prediction=0;
};
// All inputs are world-space: metres, metres/second and radians/second.
// Translate the measured controller-origin velocity to the released body's
// point exactly once. Do not use camera direction or add a throwing impulse.
inline bool controllerPointMotion(const ControllerFrame& frame,uint64_t ticket,Vec3 point,Vec3& velocity,Vec3& angular) {
    if(!ticket||frame.ticket!=ticket||!frame.motionValid||!rigidMatrix(frame.grip)||
       !finite(point)||!finite(frame.velocity)||!finite(frame.angularVelocity))return false;
    const Vec3 offset{point.x-frame.grip.m[3],point.y-frame.grip.m[7],point.z-frame.grip.m[11]};
    const Vec3 turn=cross(frame.angularVelocity,offset);
    const Vec3 result{frame.velocity.x+turn.x,frame.velocity.y+turn.y,frame.velocity.z+turn.z};
    if(!finite(result))return false;
    velocity=result;angular=frame.angularVelocity;return true;
}
// Engine-thread snapshot. A pose is never an action by itself. Each loss of
// authority requires neutral analog input before publishing again.
class ControllerFrames {
    struct Slot {
        ControllerFrame frame{};
        OwnedControllerPose owned{};
        uint64_t milliseconds=0;
        int64_t prediction=0;
        bool neutralRequired=true;
        // Release-velocity inputs of the accepted sample (tracking space).
        Matrix origin=identity();Vec3 rawVelocity{},rawAngular{};bool rawVelocityValid=false,rawAngularValid=false;
    } slots[2];
    ThrowHistory throws[2];
    // R87 S1 (audit of 1787): the last owned (held-hand) grip pose, and a release-only pose
    // published from it while the pose is missing but the analog input is live. Only the deposit
    // routes read it (readReleasePose); no action, trigger, velocity or ordinary frame comes from it.
    struct PoseGap {Matrix last=identity();bool lastValid=false;OwnedControllerPose pose{};uint64_t milliseconds=0,heldUntil=0;} gaps[2];
    uint64_t epoch=0,world=0,generation=0,serial=0,ownedSerial=0;
public:
    // Whether the hand holds something at a sample (native hold or readied
    // item). SOMA's finite-difference peak counts held samples only.
    static inline bool (*heldQuery)(unsigned side)=nullptr;
    void resetThrow(unsigned side){if(side<2)throws[side].clear();}
    // SOMA H31 release velocity for the accepted sample `ticket`, at the
    // world point released (throw_release.h).
    bool releaseMotion(uint64_t e,uint64_t w,uint64_t g,unsigned side,uint64_t now,uint64_t ticket,Vec3 point,
                       float linearCap,float angularCap,Vec3& velocity,Vec3& angular,ThrowReport* report=nullptr)const{
        velocity={};angular={};ControllerFrame frame;
        if(side>=2||!ticket||!readWithin(e,w,g,side,now,100,frame)||frame.ticket!=ticket||!finite(point))return false;
        const auto& slot=slots[side];
        const Vec3 offset{point.x-frame.grip.m[3],point.y-frame.grip.m[7],point.z-frame.grip.m[11]};
        return throws[side].release(slot.rawVelocityValid?&slot.rawVelocity:nullptr,slot.rawAngularValid?&slot.rawAngular:nullptr,
            slot.origin,offset,linearCap,angularCap,velocity,angular,report);
    }
    struct Observation {bool context=false,neutralRequired=true;uint64_t ticket=0,milliseconds=0;int64_t prediction=0;};
    Observation observe(uint64_t e,uint64_t w,uint64_t g,unsigned side)const {
        if(side>=2)return {};
        const auto& slot=slots[side];
        return {e==epoch&&w==world&&g==generation,slot.neutralRequired,slot.frame.ticket,slot.milliseconds,slot.prediction};
    }
    void clear(){for(auto& slot:slots)slot=Slot{};for(auto& t:throws)t.clear();for(auto& g:gaps)g=PoseGap{};epoch=world=generation=0;}
    // R87 S1: this hand's pose is missing while its analog input is live and it still holds an item
    // (the caller proves both). Publish a release-only pose at the last owned grip pose with the
    // current squeeze. The ordinary frame stays discarded and neutral input is required on resume.
    // r87g60b (1789, tr-stallshoulder): the grip opened in the gap releases the native hold in the next
    // physics step, and the following render (renders outnumber updates at 90 fps / 60 Hz) ended the gap
    // pose before the script's deposit route had read the release, so nothing was stored. `holding` keeps
    // the gap pose going for releaseGraceMs after the hold ends, while the pose is still missing.
    static constexpr uint64_t releaseGraceMs=150;
    bool notePoseGap(unsigned side,uint64_t now,int64_t prediction,float squeeze,bool holding=true){
        if(side>=2||!epoch||!world||!generation||!std::isfinite(squeeze)||squeeze<0||squeeze>1)return false;
        auto& gap=gaps[side];
        if(holding)gap.heldUntil=now+releaseGraceMs;
        else if(!gap.heldUntil||now>gap.heldUntil){gap=PoseGap{};return false;}
        if(!gap.lastValid||prediction<=0||now<gap.milliseconds||ownedSerial==UINT64_MAX){gap.pose={};return false;}
        slots[side].frame={};slots[side].owned={};slots[side].neutralRequired=true;
        gap.pose={gap.last,squeeze,++ownedSerial,prediction};gap.milliseconds=now;return true;
    }
    void endPoseGap(unsigned side){if(side<2)gaps[side]=PoseGap{};}
    // Deposit routes only: the owned pose, or the release-only gap pose (<= 100 ms old).
    bool readReleasePose(uint64_t e,uint64_t w,uint64_t g,unsigned side,uint64_t now,OwnedControllerPose& out)const{
        if(readOwnedPose(e,w,g,side,now,out))return true;
        if(side>=2||e!=epoch||w!=world||g!=generation)return false;
        const auto& gap=gaps[side];
        if(!gap.pose.ticket||now<gap.milliseconds||now-gap.milliseconds>100)return false;
        out=gap.pose;return true;
    }
    void discard(unsigned side){if(side<2){slots[side]=Slot{};throws[side].clear();}}
    void context(uint64_t e,uint64_t w,uint64_t g) {
        if(e!=epoch||w!=world||g!=generation){clear();epoch=e;world=w;generation=g;}
    }
    bool publish(unsigned side,uint64_t now,int64_t prediction,const Matrix& origin,
                 const Matrix& grip,float trigger,float squeeze,const Vec3* velocity,const Vec3* angular,bool captureOwned=false,bool restoreGrip325=false,bool pendingGunAim950=false) {
        if(side>=2)return false;
        auto& slot=slots[side];
        if(!epoch||!world||!generation||prediction<=0||prediction<slot.prediction||
           now<slot.milliseconds||!rigidMatrix(origin)||!rigidMatrix(grip)||
           !std::isfinite(trigger)||!std::isfinite(squeeze)||trigger<0||trigger>1||squeeze<0||squeeze>1) {
            discard(side);return false;
        }
        // A second viewport must neither republish nor extend a sample's age.
        if(prediction==slot.prediction)return false;
        const bool pendingContinuation950=pendingGunAim950&&!slot.neutralRequired&&slot.frame.ticket&&
            slot.frame.trigger>=.72f&&slot.frame.squeeze>=.72f&&
            slot.prediction&&now-slot.milliseconds>100&&trigger>=.72f&&squeeze>=.72f;
        if(slot.prediction&&now-slot.milliseconds>100)slot.neutralRequired=true;
        slot.prediction=prediction;slot.milliseconds=now;slot.frame={};
        if(captureOwned){
            const Matrix pose=multiply(origin,grip);
            if(!rigidMatrix(pose)){discard(side);return false;}
            if(ownedSerial==UINT64_MAX){clear();return false;}
            slot.owned={pose,squeeze,++ownedSerial,prediction};
            gaps[side].last=pose;gaps[side].lastValid=true;gaps[side].pose={};   // R87 S1: pose present again
        } else {if(slot.owned.ticket)slot.owned={};gaps[side]=PoseGap{};}
        if(slot.neutralRequired) {
            // R12 #6 (journal/menu while holding a gun -> no action at all):
            // pause clears the snapshots, and a hand that still owns a hold
            // (native held grip or authored hand tool) keeps its grip closed,
            // so demanding an open grip blocked that hand forever. SOMA H5742
            // gates resume on neutral sticks/buttons, never on a held grip.
            // A neutral trigger is still required: no shot on resume.
            const bool ownedHold=heldQuery&&heldQuery(side);
            if(!pendingContinuation950&&(trigger>=.28f||(squeeze>=.28f&&!restoreGrip325&&!ownedHold)))return false;
            slot.neutralRequired=false;
        }
        if(serial==UINT64_MAX){clear();return false;}
        slot.frame.grip=captureOwned?slot.owned.grip:multiply(origin,grip);
        if(!rigidMatrix(slot.frame.grip)){discard(side);return false;}
        slot.frame.ticket=++serial;slot.frame.prediction=prediction;
        slot.frame.trigger=trigger;slot.frame.squeeze=squeeze;
        slot.frame.motionValid=velocity&&angular&&finite(*velocity)&&finite(*angular);
        if(slot.frame.motionValid) {
            slot.frame.velocity=rotateVector(origin,*velocity);
            slot.frame.angularVelocity=rotateVector(origin,*angular);
            slot.frame.motionValid=finite(slot.frame.velocity)&&finite(slot.frame.angularVelocity);
        }
        slot.origin=origin;
        slot.rawVelocityValid=velocity&&finite(*velocity);slot.rawVelocity=slot.rawVelocityValid?*velocity:Vec3{};
        slot.rawAngularValid=angular&&finite(*angular);slot.rawAngular=slot.rawAngularValid?*angular:Vec3{};
        throws[side].record(slot.rawVelocityValid?velocity:nullptr,slot.rawAngularValid?angular:nullptr,grip,prediction,
            heldQuery&&heldQuery(side));
        return true;
    }
    bool read(uint64_t e,uint64_t w,uint64_t g,unsigned side,uint64_t now,ControllerFrame& out) const {
        return readWithin(e,w,g,side,now,100,out);
    }
    // Continuation of an already accepted hold only (callers prove the hold):
    // the last accepted sample may be older than one frame across a host stall.
    bool readWithin(uint64_t e,uint64_t w,uint64_t g,unsigned side,uint64_t now,uint64_t maxAge,ControllerFrame& out) const {
        if(side>=2||e!=epoch||w!=world||g!=generation)return false;
        const auto& slot=slots[side];
        if(!slot.frame.ticket||slot.neutralRequired||now<slot.milliseconds||now-slot.milliseconds>maxAge)return false;
        out=slot.frame;return true;
    }
    // The caller separately proves a current native owned-body capability.
    // New acquisition/button/fire callers must continue to use read().
    bool readOwnedPose(uint64_t e,uint64_t w,uint64_t g,unsigned side,uint64_t now,OwnedControllerPose& out)const{
        if(side>=2||e!=epoch||w!=world||g!=generation)return false;
        const auto& slot=slots[side];
        if(!slot.owned.ticket||now<slot.milliseconds||now-slot.milliseconds>100)return false;
        out=slot.owned;return true;
    }
};
}
