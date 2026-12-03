// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "health_lid_surface.generated.h"
#include "health_tin_contact.generated.h"
#include "grenade_ring.h"
#include "pin_gesture.h"
#include "grip_tuning.h"
#include "hand_points.h"
namespace bvr {
struct HealthLidPullSample {
    PinSample gesture{};
    Matrix local{},world{};
    bool valid=false,touching=false;
    float distance=-1;   // nearest hand point to the lid centre (diagnostics)
    Vec3 point{};int pointIndex=-1;   // the hand point that drives the pull
};
// Geometry and input continuity only. No item acquisition, permission callback,
// inventory consumption or healing is authorized by this class.
class HealthLidPull {
    PinGesture gesture_{.025f};
    uint64_t epoch_=0,generation_=0;
    EntityIdentity owner_{};
    Vec3 rest_{};
    int latched_=-1;   // the hand point holding the lid (R17)
public:
    // R37 U1 row 14: the owning frame of this part's grip zone (GripZoneFrame; display only).
    unsigned zoneFrame=GripZoneWorld;
    void cancelInput(){gesture_.cancelInput();rest_={};latched_=-1;}
    void clear(){gesture_.clear();epoch_=generation_=0;owner_={};rest_={};latched_=-1;}
    PinSample snapshot()const{return gesture_.snapshot();}
    int latched()const{return gesture_.snapshot().held?latched_:-1;}
    bool restore(uint64_t epoch,EntityIdentity owner,float progress) {
        if(!gesture_.restore(epoch,owner,progress,healthLidExtractionTravel))return false;
        epoch_=epoch;owner_=owner;generation_=0;rest_={};latched_=-1;return true;
    }
    static bool pose(float progress,Matrix& out) {
        if(!std::isfinite(progress)||progress<0||progress>1)return false;
        out=healthTinLidBind;out.m[3]-=progress*healthLidExtractionTravel;return true;
    }
    HealthLidPullSample sample(uint64_t epoch,uint64_t generation,EntityIdentity owner,
        uint64_t frame,uint64_t now,bool eligible,float pinch,const HandPoints& hand,const Matrix& tin) {
        HealthLidPullSample out;
        if(!epoch||!generation||!frame||!hand.any()||!rigidMatrix(tin)||
           !std::isfinite(pinch)||pinch<0||pinch>1){cancelInput();return out;}
        if(epoch_!=epoch||owner_!=owner) {
            clear();epoch_=epoch;owner_=owner;
        }
        if(generation_!=generation){
            const float progress=gesture_.snapshot().distance/healthLidExtractionTravel;
            if(!gesture_.restore(epoch,owner,progress,healthLidExtractionTravel))return out;
            rest_={};generation_=generation;
        }
        const auto prior=gesture_.snapshot();
        Matrix local;
        if(!pose(prior.distance/healthLidExtractionTravel,local))return out;
        const Matrix part=multiply(tin,local),inverse=inverseRigid(tin);
        // R17: one zone, a sphere around the lid (its origin is the lid centre,
        // 4.5 cm radius) where it currently is. The palm or any fingertip inside
        // it at the press takes the lid; the pull follows that same point. The
        // physical fingertip stays off the lid by its collision radius plus the
        // lid's hand-contact proxy (1.5-2.2 cm, health 1093 trace), so the zone
        // extends past the rim. A fresh grip press is still required.
        const float zone=gripTune(GripTune::HealthCapZone);
        const Vec3 centre{part.m[3],part.m[7],part.m[11]};
        const int chosen=hand.select(centre,prior.held?latched_:-1,out.distance);
        gripZones().publishFramed(GripTune::HealthCapZone,centre,zone,now,0,zoneFrame);   // R37 U1 row 14
        noteWorkPartZone(centre,zone,now);                               // R38 A3 two-hand hold exclusion
        if(chosen<0){cancelInput();return out;}
        const Vec3 contactPoint=hand.point[chosen];
        out.touching=out.distance<=zone;
        // Freeze the grabbed spot, not the cap centre: lateral drift is measured
        // from where the hand took it (target = that spot at this travel).
        if(!prior.held&&out.touching) {
            rest_=transform(inverse,contactPoint);
            rest_.x+=prior.distance;
        }
        // The gesture's own capture check compares this same point with that
        // spot (offset 0), so the zone above is the whole decision.
        out.gesture=gesture_.sample(epoch,owner,frame,now,eligible,out.touching,pinch,
            transform(inverse,contactPoint),rest_,{-1,0,0},healthLidExtractionTravel);
        latched_=out.gesture.held?chosen:-1;
        out.point=contactPoint;out.pointIndex=chosen;
        out.valid=pose(out.gesture.distance/healthLidExtractionTravel,out.local);
        if(out.valid)out.world=multiply(tin,out.local);
        return out;
    }
    // One point (the index fingertip): unit histories.
    HealthLidPullSample sample(uint64_t epoch,uint64_t generation,EntityIdentity owner,
        uint64_t frame,uint64_t now,bool eligible,float pinch,Vec3 contactPoint,const Matrix& tin) {
        if(!finite(contactPoint)){cancelInput();return {};}
        return sample(epoch,generation,owner,frame,now,eligible,pinch,HandPoints::single(HandPoints::indexTip,contactPoint),tin);
    }
};
}
