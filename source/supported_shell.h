// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_servo.h"
#include "shotgun_thumb_grip.h"
namespace bvr {
// All points below are in the loading mouth's metre frame. This class owns
// a motor demand only. Newton owns the shell and the native game owns ammo.
struct SupportedShell {
    enum class Phase {Pinch, Supported, Pushing};
    Phase phase=Phase::Pinch;
    uint64_t contactStep=0,poseRevision=0,poseStep=0,stamp=0;
    EntityIdentity gun{};
    Matrix local=identity(),bodyDemand=identity();
    Vec3 padAtContact{},baseAtContact{},tipAtContact{};
    bool fingersReady=false;
    static constexpr float length=.0454105921f;
    static constexpr Vec3 brassRim{-.0001446831f,-.008203988f,0.f};

    bool support(const Matrix& shell,const EntityIdentity& owner){
        const auto base=heldPosition(shell),tip=transform(shell,{-length,0,0});
        if(phase!=Phase::Pinch||owner.isInvalid()||!rigidMatrix(shell)||shell.m[0]<.44f||
           base.x<length/3||base.x>length+.035f||base.y> .012f||base.y<-.060f||
           std::fabs(base.z)>.017f||std::fabs(tip.y)>.020f||std::fabs(tip.z)>.014f)return false;
        phase=Phase::Supported;gun=owner;local=shell;return true;
    }
    void drive(const Matrix& actual,Vec3 pad){
        if(phase==Phase::Pinch||!fingersReady||!finite(pad)||!rigidMatrix(actual))return;
        if(phase==Phase::Supported){
            const auto p=transform(inverseRigid(actual),pad);
            const float radius=std::sqrt(p.y*p.y+p.z*p.z);
            // The pad must arrive at the physical brass base. Allow any
            // clock position as the player's original pinch can roll freely.
            if(std::fabs(p.x)>.004f||radius>.011f)return;
            padAtContact=pad;baseAtContact=heldPosition(actual);
            tipAtContact=transform(actual,{-length,0,0});
            local=actual;phase=Phase::Pushing;return;
        }
        const auto base=heldAdd(baseAtContact,subtract(pad,padAtContact));
        const auto now=heldPosition(actual);
        if(heldLength(subtract(now,base))>.016f){
            // Withdrawal or a solid obstruction. Require fresh pad contact;
            // never build spring force from a distant tracked hand.
            local=actual;phase=Phase::Supported;return;
        }
        const float y=base.y-tipAtContact.y,z=base.z-tipAtContact.z;
        const float transverse=y*y+z*z;
        if(transverse>=length*length*.92f)return;
        Vec3 x{std::sqrt(length*length-transverse)/length,y/length,z/length};
        Vec3 previousY{local.m[1],local.m[5],local.m[9]};
        Vec3 forward=cross(x,previousY);if(!unit(forward))return;
        previousY=cross(forward,x);
        local={{x.x,previousY.x,forward.x,base.x,x.y,previousY.y,forward.y,base.y,
            x.z,previousY.z,forward.z,base.z,0,0,0,1}};
    }
};
}
