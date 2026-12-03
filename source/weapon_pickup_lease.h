// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "grab_intent.h"
#include "camera_lease.h"
namespace bvr {
// Source destruction is expected after native inventory acceptance. Carry only
// value identities through that callback; never relax ordinary GrabIntent's
// same-body rules or retain a borrowed source/body pointer for later use.
class WeaponPickupLease {
public:
    struct Identity {
        uint64_t epoch=0,hand=0,input=0,scope=0,stamp=0;
        uintptr_t world=0;
        int64_t press=0;
        unsigned side=2;
        EntityIdentity source{};
        Vec3 point{};
        EntityIdentity body{};
        Matrix pose{};
        unsigned kind=2;
        bool inventoryDraw=false;
    };
private:
    uint64_t serial=0,token=0;
    Identity value{};
    bool parked=false;
    uint64_t sampleStamp=0;
public:
    uint64_t begin(const GrabIntentIdentity& source,const EntityIdentity& body,unsigned side,uint64_t now) {
        if(token||serial==UINT64_MAX||side>1||!source.epoch||!source.hand||
           !source.world||!source.inputEpoch||!source.scriptScope||source.press<=0||
           !finite(source.point))return 0;
        value={source.epoch,source.hand,source.inputEpoch,source.scriptScope,now,
            source.world,source.press,side,source.ownerID,source.point,body,source.interactionPose};
        return token=++serial;
    }
    const Identity* read(uint64_t requested,uint64_t scope,uint64_t now)const {
        return !parked&&token&&requested==token&&scope&&value.scope==scope&&now>=value.stamp&&
            now-value.stamp<=500?&value:nullptr;
    }
    uint64_t beginDraw(const Identity& draw,uint64_t now) {
        if(token||serial==UINT64_MAX||draw.side>1||draw.kind>1||!draw.inventoryDraw||
           !draw.epoch||!draw.hand||!draw.world||!draw.input||!draw.scope||draw.press<=0||
           draw.source.isInvalid()||!finite(draw.point)||!rigidMatrix(draw.pose))return 0;
        value=draw;value.stamp=now;return token=++serial;
    }
    bool park(uint64_t requested,uint64_t scope,uint64_t now,uint64_t sample) {
        if(!read(requested,scope,now)||!value.inventoryDraw||!sample)return false;
        parked=true;sampleStamp=sample;value.scope=0;return true;
    }
    // Caller separately proves native inventory acceptance of this exact
    // existing carrier. Never available to an unaccepted world nomination.
    bool parkRecovery(uint64_t requested,uint64_t scope,uint64_t now,uint64_t sample,unsigned kind) {
        if(!read(requested,scope,now)||value.inventoryDraw||!sample||kind>1)return false;
        value.kind=kind;parked=true;sampleStamp=sample;value.scope=0;return true;
    }
    bool resumeRecovery(uint64_t requested,uint64_t scope,uint64_t now,uint64_t sample,
                        const EntityIdentity& body,const Matrix& pose,const Vec3& point) {
        if(value.inventoryDraw||body.isInvalid()||!rigidMatrix(pose)||!finite(point)||
           !resume(requested,scope,now,sample))return false;
        value.body=body;value.pose=pose;value.point=point;return true;
    }
    const Identity* pending(uint64_t requested,uint64_t now)const {
        return parked&&requested==token&&now>=value.stamp&&now-value.stamp<=500?&value:nullptr;
    }
    bool newerSample(uint64_t requested,uint64_t now,uint64_t sample)const {
        return pending(requested,now)&&sample>sampleStamp&&sample<=now&&now-sample<=100;
    }
    bool resume(uint64_t requested,uint64_t scope,uint64_t now,uint64_t sample) {
        if(!scope||!newerSample(requested,now,sample))return false;
        parked=false;sampleStamp=0;value.scope=scope;return true;
    }
    void finish(uint64_t requested){if(token&&requested==token){token=0;value={};parked=false;sampleStamp=0;}}
    void finishScope(uint64_t scope){if(token&&value.scope==scope)finish(token);}
    void retireWorld(uintptr_t world){if(token&&value.world==world)finish(token);}
};
}
