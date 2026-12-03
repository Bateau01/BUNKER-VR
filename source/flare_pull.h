// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "flare_mechanism.h"
#include "flare_plug.generated.h"
#include "grenade_ring.h"
#include "pin_gesture.h"
#include "grip_tuning.h"
#include "hand_points.h"
#include "weapon_geometry.h"
namespace bvr {
inline bool flareIdleFrames(const Matrix& placement,Matrix (&local)[9],Matrix (&world)[9]){
    Matrix chain=placement;
    for(unsigned i=0;i<9;++i){
        if(!authoredFlareBone(0,0,i,local[i]))return false;
        chain=multiply(chain,local[i]);
        if(!weaponSocketFrame(chain,world[i]))return false;
    }
    return true;
}
inline float flareExtractionTravel(){
    Matrix local[9],world[9];
    if(!flareIdleFrames(identity(),local,world))return -1;
    const Vec3 start=transform(inverseRigid(world[0]),{world[1].m[3],world[1].m[7],world[1].m[11]});
    const float travel=start.y-flareHousingBottom+.002f;
    return std::isfinite(travel)&&travel>.05f&&travel<.4f?travel:-1;
}
// point/pointIndex: the hand point that drives the pull (HandPoints index).
struct FlarePullSample {Matrix local[9]{};PinSample gesture{};bool valid=false;Vec3 point{};int pointIndex=-1;};
class FlarePull {
    PinGesture gesture_{.4f};
    int latched_=-1;   // the hand point holding the cap (R17)
public:
    // R88u: the flare's cord is flexible (pin_gesture.h setFlexibleCord); grenade pins keep the rigid rule.
    FlarePull(){gesture_.setFlexibleCord();}
    unsigned lastCancel()const{return gesture_.lastCancel();}
    // R37 U1 row 14: the owning frame of this part's grip zone (GripZoneFrame; display only).
    unsigned zoneFrame=GripZoneWorld;
    static bool pose(float progress,Matrix (&out)[9]){
        if(!std::isfinite(progress)||progress<0||progress>1)return false;
        Matrix local[9],world[9];const float travel=flareExtractionTravel();
        if(travel<=0||!flareIdleFrames(identity(),local,world))return false;
        local[1].m[7]-=progress*travel*100.f;
        for(unsigned i=0;i<9;++i)out[i]=local[i];
        return true;
    }
    bool restore(uint64_t epoch,EntityIdentity owner,float progress){latched_=-1;return gesture_.restore(epoch,owner,progress,flareExtractionTravel());}
    void cancelInput(){gesture_.cancelInput();latched_=-1;}
    // The mechanism hold grace for an already-held cord (as the grenade pin).
    void setHeldGap(uint64_t gap){gesture_.setHeldGap(gap);}
    void clear(){gesture_.clear();latched_=-1;}
    PinSample snapshot()const{return gesture_.snapshot();}
    int latched()const{return gesture_.snapshot().held?latched_:-1;}
    FlarePullSample sample(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
        bool eligible,float pinch,const HandPoints& hand,const Matrix& placement){
        FlarePullSample out;Matrix idle[9],world[9];
        const float travel=flareExtractionTravel();
        if(travel<=0||!flareIdleFrames(placement,idle,world)){cancelInput();return out;}
        Matrix plug=world[8];const float distance=gesture_.snapshot().distance;
        for(unsigned r=0;r<3;++r)plug.m[r*4+3]-=world[0].m[r*4+1]*distance;
        // R17: one zone, a sphere around the cap where it currently is; the palm
        // or any fingertip inside it at the press takes it, and the pull follows
        // that same point.
        const float zone=gripTune(GripTune::FlareCapZone);
        const Vec3 centre=transform(plug,flarePlugCentre);
        float nearest=-1.f;
        const int chosen=hand.select(centre,gesture_.snapshot().held?latched_:-1,nearest);
        gripZones().publishFramed(GripTune::FlareCapZone,centre,zone,now,0,zoneFrame);   // R37 U1 row 14
        noteWorkPartZone(centre,zone,now);                               // R38 A3 two-hand hold exclusion
        if(chosen<0){cancelInput();return out;}
        gesture_.setReach(zone,gripTune(GripTune::PinLateral));
        const auto inverse=inverseRigid(world[0]);
        const Vec3 rest=transform(inverse,transform(world[8],flarePlugCentre));
        out.gesture=gesture_.sample(epoch,owner,frame,now,eligible,nearest<=zone,pinch,
            transform(inverse,hand.point[chosen]),rest,{0,-1,0},travel);
        latched_=out.gesture.held?chosen:-1;
        out.point=hand.point[chosen];out.pointIndex=chosen;
        // Native cord bones use centimetres; housing root carries .01 scale.
        out.valid=pose(out.gesture.distance/travel,out.local);return out;
    }
    // One point (the index fingertip): unit histories and the private input probe.
    FlarePullSample sample(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
        bool eligible,float pinch,Vec3 fingertip,const Matrix& placement){
        return sample(epoch,owner,frame,now,eligible,pinch,HandPoints::single(HandPoints::indexTip,fingertip),placement);
    }
};
}
