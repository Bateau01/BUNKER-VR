// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_geometry.h"
#include "grip_tuning.h"
#include <cmath>
#include <cstdint>
namespace bvr {
// Geometric admission only. The script must still validate the exact held
// weapon, its open mechanism, empty chamber, and reservation before debit.
//
// 1134 headset report / user design (reload redesign): the old admission
// required a physically guided insertion (within 20 degrees and 1 cm, then
// two-thirds of the cartridge travelled into the socket by contact), which
// players could not complete and whose cylinder contact cost frame time. A
// held cartridge is now CAPTURED once it is near the target and roughly
// pointing in:
//  - revolver: the cartridge base within 4 cm of the top (firing-position)
//    chamber axis anywhere over the open cylinder face, from 1 cm inside the
//    mouth to 5 cm in front of a seated base, nose within 65 degrees;
//  - shotgun: the base in front of the loading port only (0.5 cm inside to
//    6 cm out, within 3 cm of the magazine axis, so not from the sides), nose
//    within 55 degrees.
// Two consecutive in-zone samples of the same continuous approach are needed,
// so a tracking spike cannot load. The script then plays the seating travel
// as a graphics-only cartridge along the socket axis; no insertion physics.
//
// R13 (user design, headset report on 1142 #13): "when it gets to the loading
// port, it should teleport/align itself with the loading port, and my
// controller movement would smoothly move that animated bone shell into the
// shotgun, and after a certain point, then it'd perform its reload". The
// shotgun capture no longer commits: it starts an ALIGNED TRAVEL. The shell
// is shown on the port axis with its nose at the mouth; the shell hand's
// controller motion along that axis (in the gun's live frame) moves it in or
// back. The native load commits at the selected fraction of insertion. Pulling it
// back out past the capture point, or 7 cm off the axis, cancels it back to
// the hand. The zone is wider than the timed capture (5 cm, nose within 80
// degrees, base up to 8 cm out): the alignment shows what was taken and is
// cancellable. The revolver keeps the timed capture.
class RoundInsertion {
    struct Approach {uint64_t frame=0,stamp=0;Vec3 previous{};unsigned inZone=0;bool observed=false;};
    struct Travel {bool active=false;uint64_t epoch=0,round=0,stamp=0;Vec3 start{};float startDepth=0,depth=0;};
    Approach slots[6];
    uint64_t epoch_=0,round_=0;unsigned kind_=0;bool consumed_=false;
    // R88l (audit finding 2): the last sample of this round (ms). A capture never begins its travel only as the
    // script's deferred alignment, during which the script stops sampling and then begins the travel or cancels
    // it (1 s bound there). A capture still unbegun when this round is sampled again after a gap of more than
    // staleCaptureMs belongs to a weapon that was put away or destroyed meanwhile (the redraw takes longer), and
    // must not keep the round uncapturable. A continuously sampled approach is never released (no replay).
    uint64_t lastSample_=0;
    static constexpr uint64_t staleCaptureMs=300;
    Matrix captured_=identity();float capturedBase_=0;
    Travel travel_{};
public:
    void clear(){for(auto& s:slots)s={};epoch_=round_=0;kind_=0;consumed_=false;lastSample_=0;captured_=identity();capturedBase_=0;travel_={};}
    static float cartridgeLength(unsigned kind){return kind==0?.0493561514f:.0454105921f;}
    static constexpr float travelLateralLimit=.07f,travelPullOut=.05f;
    // Read-only diagnostics of the last travel sample (controller motion in
    // the port frame since the capture: along the axis, off the axis).
    float lastLateral=0,lastAlong=0;
    // R37 U1 row 14: the owning frame of the socket's grip zone (GripZoneFrame; display only).
    unsigned zoneFrame=GripZoneWorld;
    // The base distance (socket x) at the configured seating depth.
    static float travelCommitDepth(){return travelCommitDepthFor(1);}
    // R24 #17 (user on 1269: the revolver should load "like the shotgun, where
    // it'd align itself and I'd have to move my controller to insert the
    // bullet"): the aligned travel serves both kinds, each with its own length.
    static float travelCommitDepthFor(unsigned kind){return cartridgeLength(kind)*(1.f-gripTune(GripTune::RoundSeatFraction));}
    unsigned kind()const{return kind_;}
    bool travelling()const{return travel_.active;}
    float travelDepth()const{return travel_.depth;}
    // Back to the hand: the same round can be captured again (two new samples).
    void cancelTravel(){travel_={};consumed_=false;for(auto& s:slots)s={};}
    // The captured shotgun shell starts its aligned travel at the port mouth
    // (nose at the mouth: base one cartridge length out), or deeper when it was
    // captured further in. `controller` is the shell hand's tracked grip point.
    bool beginTravel(uint64_t now,const Matrix& target,const Vec3& controller) {
        if(!consumed_||kind_>1||travel_.active||!rigidMatrix(target)||!finite(controller))return false;
        travel_.active=true;travel_.epoch=epoch_;travel_.round=round_;travel_.stamp=now;
        travel_.start=transform(inverseRigid(target),controller);
        travel_.startDepth=std::fmin(capturedBase_,cartridgeLength(kind_));
        travel_.depth=travel_.startDepth;
        return true;
    }
    // 0 = not travelling / cancelled (back to the hand), 1 = travelling,
    // 2 = configured depth reached: the caller commits the native load now.
    unsigned travelSample(uint64_t epoch,uint64_t round,uint64_t now,const Matrix& target,const Vec3& controller,float& depth) {
        depth=travel_.depth;
        if(!travel_.active)return 0;
        if(epoch!=travel_.epoch||round!=travel_.round||!rigidMatrix(target)||!finite(controller)){cancelTravel();return 0;}
        // A tracking gap holds the shell where it is (bounded by the caller's
        // grip ownership); the motion resumes from the same reference.
        if(now<travel_.stamp)return 1;
        travel_.stamp=now;
        const Vec3 local=transform(inverseRigid(target),controller);
        const Vec3 d{local.x-travel_.start.x,local.y-travel_.start.y,local.z-travel_.start.z};
        lastLateral=std::sqrt(d.y*d.y+d.z*d.z);lastAlong=d.x;
        // R16: slack and pull-out from the tuning registry (defaults = the old constants).
        if(lastLateral>gripTune(GripTune::RoundTravelLateral)||d.x>gripTune(GripTune::RoundPullOut)){cancelTravel();depth=0;return 0;}
        // A revolver round stops at its seat (base at the chamber mouth, 0); a
        // shell continues into the magazine.
        travel_.depth=std::fmax(kind_==0?0.f:-cartridgeLength(1),std::fmin(travel_.startDepth,travel_.startDepth+d.x));
        depth=travel_.depth;
        return travel_.depth<=travelCommitDepthFor(kind_)?2u:1u;
    }
    // After the commit the remaining travel is the timed seating visual.
    void finishTravel(){travel_={};}
    // The accepted cartridge, re-expressed on the socket axis (aligned) at the
    // captured base distance: the start of the scripted seating travel.
    bool capturedFrame(Matrix& frame,float& base)const{if(!consumed_)return false;frame=captured_;base=capturedBase_;return true;}
    static bool inCaptureZone(unsigned kind,const Matrix& relative,float& baseOut) {
        const float length=cartridgeLength(kind);
        const Vec3 base{relative.m[3],relative.m[7],relative.m[11]};
        const float lateral=std::sqrt(base.y*base.y+base.z*base.z);
        baseOut=base.x;
        // R16: sideways capture from the tuning registry (defaults 4 cm / 5 cm).
        if(kind==0)return relative.m[0]>.4226f&&base.x>=-.01f&&base.x<=length+.05f&&lateral<=gripTune(GripTune::RevolverChamberLateral);
        // R13: in front of the port, 5 cm of the magazine axis, nose within 80 degrees.
        return relative.m[0]>.1736f&&base.x>=-.005f&&base.x<=length+.08f&&lateral<=gripTune(GripTune::ShotgunPortLateral);
    }
    bool sample(uint64_t epoch,uint64_t round,unsigned kind,unsigned chamber,uint64_t frame,uint64_t now,
                bool eligible,const Matrix& cartridge,const Matrix& target) {
        if(!epoch||!round||kind>1||chamber>=(kind==0?6u:1u)||!frame)return false;
        if(epoch<epoch_||(epoch==epoch_&&round<round_)||
           (epoch==epoch_&&round==round_&&kind!=kind_))return false;
        if(epoch_!=epoch||round_!=round||kind_!=kind){clear();epoch_=epoch;round_=round;kind_=kind;}
        // R88l: release a stale unbegun capture (finishTravel leaves travel_ inactive only after a commit, whose
        // round ticket is retired and never sampled again).
        if(consumed_&&!travel_.active&&lastSample_&&now>=lastSample_&&now-lastSample_>staleCaptureMs){
            consumed_=false;for(auto& slot:slots)slot={};
        }
        lastSample_=now;
        auto& s=slots[chamber];
        if(!eligible||!rigidMatrix(cartridge)||!rigidMatrix(target)||now<s.stamp) {
            const auto previousFrame=s.frame;s={};s.frame=frame>previousFrame?frame:previousFrame;return false;
        }
        if(consumed_||frame<=s.frame)return false;
        const Matrix relative=multiply(inverseRigid(target),cartridge);
        const Vec3 base{relative.m[3],relative.m[7],relative.m[11]};
        bool continuous=s.observed&&now-s.stamp<=100;
        if(continuous) {
            const Vec3 delta{base.x-s.previous.x,base.y-s.previous.y,base.z-s.previous.z};
            continuous=dot(delta,delta)<=.075f*.075f;
        }
        float axial=0;
        const bool zone=inCaptureZone(kind,relative,axial);
        {const GripTune id=kind==0?GripTune::RevolverChamberLateral:GripTune::ShotgunPortLateral;
         // R37 U1 row 14: the socket is on the gun's unshifted bones; zoneFrame (set by the
         // caller: the gun hand's held frame) draws it on the gun as drawn each render.
         gripZones().publishFramed(id,{target.m[3],target.m[7],target.m[11]},gripTune(id),now,0,zoneFrame);}
        s.inZone=zone?(continuous?s.inZone+1:1):0;
        s.frame=frame;s.stamp=now;s.previous=base;s.observed=true;
        if(s.inZone<2)return false;
        consumed_=true;
        // Start the travel on the socket axis at the captured depth (never
        // deeper than seated, never further than the zone's outer edge).
        capturedBase_=std::fmax(kind==0?0.f:-.005f,std::fmin(axial,cartridgeLength(kind)+(kind==0?.05f:.08f)));
        captured_=target;
        const Vec3 at=transform(target,{capturedBase_,0,0});
        captured_.m[3]=at.x;captured_.m[7]=at.y;captured_.m[11]=at.z;
        return true;
    }
};
}
