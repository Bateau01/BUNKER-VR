// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "grenade_pin.h"
#include "grenade_ring.h"
#include "pin_gesture.h"
#include "grip_tuning.h"
#include "hand_points.h"
namespace bvr {
// point/pointIndex: the hand point that drives the pull (HandPoints index).
struct GrenadePinSample {Matrix local[2]{identity(),identity()};PinSample gesture{};bool valid=false;Vec3 point{};int pointIndex=-1;};
class GrenadePinMechanism {
    PinGesture gesture_;
    uint64_t epoch_=0;EntityIdentity owner_{};
    unsigned kind_=0;
    int latched_=-1;   // the hand point holding the pin (R17)
    static bool translatedPose(const Matrix (&idle)[2],float distance,Matrix (&out)[2],unsigned kind) {
        if(kind>1||!std::isfinite(distance)||distance<0||distance>pinShaftLength(kind)+.0021f)return false;
        out[0]=idle[0];out[1]=idle[1];
        // Shaft-local +X. Output is native centimetre bone-local space.
        for(unsigned row=0;row<3;++row)out[0].m[row*4+3]+=idle[0].m[row*4]*distance*100.f;
        return true;
    }
public:
    // R37 U1 row 14: the owning frame of this part's grip zone (GripZoneFrame; display only).
    unsigned zoneFrame=GripZoneWorld;
    float lastContact=-1.f;
    static bool pose(float progress,Matrix (&out)[2],unsigned kind=0) {
        Matrix idle[2];
        return std::isfinite(progress)&&progress>=0&&progress<=1&&
            pinProfilePose(kind,0,0,idle)&&translatedPose(idle,progress*(pinShaftLength(kind)+.002f),out,kind);
    }
    void clear(){gesture_.clear();epoch_=0;owner_={};latched_=-1;}
    void cancelInput(){gesture_.cancelInput();latched_=-1;}
    bool held()const{return gesture_.snapshot().held;}
    int latched()const{return held()?latched_:-1;}
    // Native inventory is authoritative. Call on acquisition/reload, never on
    // every render frame; restoring deliberately cancels the previous grip.
    bool restore(uint64_t epoch,EntityIdentity owner,float progress,unsigned kind=0) {
        if(kind>1||!gesture_.restore(epoch,owner,progress,pinShaftLength(kind)+.002f))return false;
        gesture_.setHeldGap(500);   // a held pin survives a host stall (pin history 1106)
        epoch_=epoch;owner_=owner;kind_=kind;latched_=-1;return true;
    }
    GrenadePinSample sample(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
        bool eligible,float pinch,const HandPoints& hand,const Matrix& parent) {
        if(epoch_!=epoch||owner_!=owner){clear();epoch_=epoch;owner_=owner;}
        GrenadePinSample out;Matrix idle[2],current[2],pin,ring,idlePin,idleRing;
        if(!pinProfilePose(kind_,0,0,idle)||!translatedPose(idle,gesture_.snapshot().distance,current,kind_)||
           !grenadePinFrames(parent,idle,idlePin,idleRing)||!grenadePinFrames(parent,current,pin,ring)){
            cancelInput();return out;
        }
        // R17: one zone, a sphere around the ring where it currently is. The palm
        // or any fingertip inside it at the press takes the pin; the pull then
        // follows that same point (a held pin never switches fingers).
        const GripTune zoneId=kind_==0?GripTune::GrenadePinZone:GripTune::GasPinZone;
        const float zone=gripTune(zoneId);
        const Vec3 centre=transform(ring,pinRingCentre(kind_));
        float distance=-1.f;
        const int chosen=hand.select(centre,gesture_.snapshot().held?latched_:-1,distance);
        lastContact=distance;      // read-only troubleshooting: nearest hand point to the ring centre
        gripZones().publishFramed(zoneId,centre,zone,now,0,zoneFrame);   // R37 U1 row 14
        noteWorkPartZone(centre,zone,now);                               // R38 A3 two-hand hold exclusion
        if(chosen<0){cancelInput();return out;}
        gesture_.setReach(zone,gripTune(GripTune::PinLateral));
        const Matrix inverse=inverseRigid(idlePin);
        const Vec3 rest=transform(inverse,transform(idleRing,pinRingCentre(kind_)));
        // Conservative clearance is this family's full measured shaft plus 2 mm.
        // The zone is input tolerance only; it adds no solid collider.
        out.gesture=gesture_.sample(epoch,owner,frame,now,eligible,distance<=zone,pinch,
            transform(inverse,hand.point[chosen]),rest,{1,0,0},pinShaftLength(kind_)+.002f);
        latched_=out.gesture.held?chosen:-1;
        out.point=hand.point[chosen];out.pointIndex=chosen;
        out.valid=translatedPose(idle,out.gesture.distance,out.local,kind_);
        return out;
    }
    // One point (the index fingertip): unit histories and the private input probe.
    GrenadePinSample sample(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
        bool eligible,float pinch,Vec3 tip,const Matrix& parent) {
        return sample(epoch,owner,frame,now,eligible,pinch,HandPoints::single(HandPoints::indexTip,tip),parent);
    }
};
}
