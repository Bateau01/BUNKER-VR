// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cstdint>
#include <algorithm>

namespace bvr {
// Value-only request/ack policy. It neither moves a native body nor grants
// permission to do so. The caller must fit/commit synchronously on the engine
// owner thread and rebase tracking by the returned acceptedLocal exactly once.
// Input positions are metres in one XR reference space; basis is a unit yaw
// rotation from that space to game space, and scale is game units per metre.
class RoomscaleRequest {
public:
    struct Ticket {uint64_t world=0,input=0,sample=0,serial=0;};
    bool sample(uint64_t world,uint64_t input,uint64_t frame,uint64_t now,
                Vec3 head,Vec3 reference,const Matrix& basis,float scale,
                bool permitted,Ticket& ticket,Vec3& requested,bool* headJump=nullptr) {
        ticket={};requested={};
        if(headJump)*headJump=false;
        if(!world||!input||!frame||!finite(head)||!finite(reference)||
           !validBasis(basis)||!std::isfinite(scale)||scale<.25f||scale>4.f) {
            suspend();return false;
        }
        // A duplicate sample must not invalidate an outstanding request or
        // move the suspended baseline. Multiple physics steps share one pose.
        if(haveSample&&world==epoch&&input==generation&&frame<=lastSample) {
            if(!permitted)suspend();
            return false;
        }
        bool changed=!haveSample||world!=epoch||input!=generation;
        const bool jumped=!changed&&horizontal(head,lastHead)>.5f;
        if(headJump)*headJump=jumped;
        bool discontinuity=changed||now<lastTime||now-lastTime>100||jumped||(!changed&&scale!=lastScale);
        pending=false;epoch=world;generation=input;lastSample=frame;
        lastTime=now;lastHead=head;lastScale=scale;haveSample=true;
        Vec3 residual{head.x-reference.x,0,head.z-reference.z};
        if(!permitted||suspended||discontinuity) {
            neutral=residual;suspended=!permitted;return false;
        }
        Vec3 local{residual.x-neutral.x,0,residual.z-neutral.z};
        float distance=horizontal(local,{});
        if(!std::isfinite(distance)||distance<=.00001f)return false;
        float factor=std::min(scale,.10f/distance);
        requested={factor*(basis.m[0]*local.x+basis.m[2]*local.z),0,
                   factor*(basis.m[8]*local.x+basis.m[10]*local.z)};
        pending=true;pendingBasis=basis;pendingScale=scale;pendingRequest=requested;
        ++serial;if(!serial)++serial;
        ticket={world,input,frame,serial};return true;
    }
    bool acknowledge(Ticket ticket,Vec3 accepted,Vec3& acceptedLocal) {
        acceptedLocal={};
        if(!pending||ticket.world!=epoch||ticket.input!=generation||
           ticket.sample!=lastSample||ticket.serial!=serial)return false;
        // Consume before validation: a failed commit receipt cannot be retried
        // with a different displacement or replayed by another simulation step.
        pending=false;
        if(!finite(accepted)||std::fabs(accepted.y)>.000001f)return false;
        float requestedLength=horizontal(pendingRequest,{});
        if(horizontal(accepted,{})>requestedLength+.00001f||
           accepted.x*pendingRequest.x+accepted.z*pendingRequest.z<-.000001f)return false;
        acceptedLocal={(pendingBasis.m[0]*accepted.x+pendingBasis.m[8]*accepted.z)/pendingScale,0,
                       (pendingBasis.m[2]*accepted.x+pendingBasis.m[10]*accepted.z)/pendingScale};
        return finite(acceptedLocal);
    }
    void suspend() {pending=false;suspended=true;}
    void reset() {const auto sequence=serial;*this=RoomscaleRequest{};serial=sequence;}
private:
    static float horizontal(Vec3 a,Vec3 b) {return std::hypot(a.x-b.x,a.z-b.z);}
    static bool validBasis(const Matrix& a) {
        for(float v:a.m)if(!std::isfinite(v))return false;
        constexpr float e=.0001f;
        return std::fabs(a.m[0]*a.m[0]+a.m[8]*a.m[8]-1)<e&&
            std::fabs(a.m[2]*a.m[2]+a.m[10]*a.m[10]-1)<e&&
            std::fabs(a.m[0]*a.m[2]+a.m[8]*a.m[10])<e&&
            std::fabs(a.m[0]*a.m[10]-a.m[2]*a.m[8]-1)<e&&
            std::fabs(a.m[1])<e&&std::fabs(a.m[4])<e&&std::fabs(a.m[5]-1)<e&&
            std::fabs(a.m[6])<e&&std::fabs(a.m[9])<e&&
            std::fabs(a.m[3])<e&&std::fabs(a.m[7])<e&&std::fabs(a.m[11])<e&&
            std::fabs(a.m[12])<e&&std::fabs(a.m[13])<e&&std::fabs(a.m[14])<e&&std::fabs(a.m[15]-1)<e;
    }
    bool haveSample=false,pending=false,suspended=true;
    uint64_t epoch=0,generation=0,lastSample=0,lastTime=0,serial=0;
    float lastScale=1,pendingScale=1;
    Vec3 lastHead{},neutral{},pendingRequest{};Matrix pendingBasis{};
};
}
