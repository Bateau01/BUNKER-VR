// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include "entity_identity.h"
#include "hand_press_identity.h"
#include "hand_frame.h"
#include "grip_tuning.h"
#include "rotation_vector.h"
#include "weapon_geometry.h"
namespace bvr {
struct PumpGripIdentity136 {
    uint64_t epoch=0,world=0,hand=0,inputGeneration=0;int64_t press=0;
    EntityIdentity gun{};
    bool operator==(const PumpGripIdentity136& b)const{return epoch==b.epoch&&world==b.world&&hand==b.hand&&inputGeneration==b.inputGeneration&&press==b.press&&gun==b.gun;}
};
enum class PumpGripPhase136 {Empty,Aligning,Active,Releasing};
enum class PumpTargetReason138 {Accepted,Phase,Frame,Tracking,Lateral,Axial};
struct PumpTargetObservation138 {
    PumpTargetReason138 reason=PumpTargetReason138::Phase;
    Vec3 start{},local{},delta{},travel{};float initial=0,axial=0,proposed=0,lateralSquare=0;
};
// Value-only mechanism ownership. Caller proves current native permissions,
// exact surface contact and consumed original input, and retains engine life.
// Tracking proposes only a servo target. motion() reads the physical hand.
class PumpGrip136 {
    PumpGripIdentity136 identity_{};PumpGripPhase136 phase_=PumpGripPhase136::Empty;
    uint64_t began_=0,revision_=0,releaseStep_=0,releaseStamp_=0,warmStagedStep_=0,progressStamp_=0;
    unsigned releasePlanProbe_=0;
    bool progressing(uint64_t start,uint64_t now)const{
        const auto progress=std::max(start,progressStamp_);
        return now>=progress&&now-progress<=750&&now-start<=6000;
    }
    Vec3 trackingStart_{};float position_=0;Matrix attachment_=bvr::identity();
    // R88l (finding 4): this Active grip has pushed the slide to its front stop (value only; target() is the
    // one place it is set, so it is mutable; cleared with every new grip, activation or clear()).
    mutable bool frontReached_=false;
    static Vec3 position(const Matrix& a){return {a.m[3],a.m[7],a.m[11]};}
public:
    // R24 r24aa: closed and the accepted attachment each pass rigidMatrix (basis
    // dots within .001), but the animated pump bone keeps a small shear that
    // weaponSocketFrame does not remove, so their product failed it and the
    // stroke released the slide ("drive refused ... originRigid=0"). Rebuild a
    // near-rigid composed frame with Gram-Schmidt (rows, keeping row 0 and the
    // determinant +1). Anything further than .01 from rigid is still refused.
    static bool rigidified(Matrix& m){return rigidifyNearRigid(m);}
private:
    static bool frame(const Matrix& closed,const Matrix& rear,Vec3& travel,float& square){
        if(!rigidMatrix(closed)||!rigidMatrix(rear))return false;
        travel=subtract(position(rear),position(closed));square=dot(travel,travel);
        if(!std::isfinite(square)||square<.0001f||square>.04f)return false;
        const auto turn=worldRotationVector(closed,rear);return dot(turn,turn)<1e-8f;
    }
public:
    const PumpGripIdentity136& identity()const{return identity_;}
    PumpGripPhase136 phase()const{return phase_;}
    uint64_t revision()const{return revision_;}
    const Matrix& attachment()const{return attachment_;}
    void clear(){identity_={};phase_=PumpGripPhase136::Empty;began_=revision_=releaseStep_=releaseStamp_=warmStagedStep_=0;trackingStart_={};position_=0;attachment_=bvr::identity();frontReached_=false;}
    bool begin(const PumpGripIdentity136& identity,const NativeHandPressIdentity& consumed,
               uint64_t revision,uint64_t now,const Matrix& closed,const Matrix& rear,
               const Matrix& tracked,float current){
        Vec3 travel;float square=0;
        if(phase_!=PumpGripPhase136::Empty||identity.gun.isInvalid()||!identity.epoch||!identity.world||!identity.hand||!identity.inputGeneration||identity.press<=0||!revision||
           consumed.epoch!=identity.epoch||consumed.world!=identity.world||consumed.hand!=identity.hand||consumed.inputGeneration!=identity.inputGeneration||
           consumed.press!=identity.press||!consumed.step||!consumed.consumed||consumed.processedPrediction<identity.press||
           !rigidMatrix(tracked)||!frame(closed,rear,travel,square)||!std::isfinite(current)||current<0||current>1)return false;
        identity_=identity;revision_=revision;began_=now;progressStamp_=0;phase_=PumpGripPhase136::Aligning;position_=current;frontReached_=false;
        trackingStart_=transform(inverseRigid(closed),position(tracked));return true;
    }
    bool live(const PumpGripIdentity136& identity,uint64_t now,bool originalPressHeld)const{
        return identity_==identity&&originalPressHeld&&now>=began_&&
            (phase_==PumpGripPhase136::Active||(phase_==PumpGripPhase136::Aligning&&progressing(began_,now)));
    }
    bool acknowledgePose(uint64_t before,uint64_t after,uint64_t now=0){
        if((phase_!=PumpGripPhase136::Aligning&&phase_!=PumpGripPhase136::Releasing)||before!=revision_||after<=before)return false;
        if(now){
            if(!progressing(phase_==PumpGripPhase136::Aligning?began_:releaseStamp_,now))return false;
            progressStamp_=now;
        }
        revision_=after;return true;
    }
    bool acknowledgeApproach(uint64_t now){
        if(phase_!=PumpGripPhase136::Aligning||!progressing(began_,now))return false;
        progressStamp_=now;return true;
    }
    bool expectWarmStep(uint64_t hand,uint64_t revision,uint64_t stagedStep){
        if(phase_!=PumpGripPhase136::Aligning||hand!=identity_.hand||revision!=revision_||!stagedStep||stagedStep==UINT64_MAX)return false;
        warmStagedStep_=stagedStep;return true;
    }
    // Geometry adoption never creates another press. Native owner separately
    // proves the same fresh consumed input and successful subsequent step.
    bool warmStep(uint64_t hand,uint64_t revision,uint64_t step)const{
        return phase_==PumpGripPhase136::Aligning&&hand==identity_.hand&&revision==revision_&&
            warmStagedStep_&&warmStagedStep_!=UINT64_MAX&&step==warmStagedStep_+1;
    }
    bool target(const Matrix& closed,const Matrix& rear,const Matrix& tracked,Matrix& output,
                PumpTargetObservation138* observation=nullptr)const{
        PumpTargetObservation138 note;note.start=trackingStart_;note.initial=position_;
        const auto finish=[&](PumpTargetReason138 reason){note.reason=reason;if(observation)*observation=note;return reason==PumpTargetReason138::Accepted;};
        Vec3 travel;float square=0;
        if(phase_!=PumpGripPhase136::Aligning&&phase_!=PumpGripPhase136::Active)return finish(PumpTargetReason138::Phase);
        if(!frame(closed,rear,travel,square))return finish(PumpTargetReason138::Frame);
        if(!rigidMatrix(tracked))return finish(PumpTargetReason138::Tracking);
        const Vec3 at=transform(inverseRigid(closed),position(tracked)),delta=subtract(at,trackingStart_);
        const Vec3 localTravel=rotateVector(inverseRigid(closed),travel);
        const float axial=dot(delta,localTravel)/square;
        const Vec3 lateral=subtract(delta,{localTravel.x*axial,localTravel.y*axial,localTravel.z*axial});
        note.local=at;note.delta=delta;note.travel=localTravel;note.axial=axial;note.proposed=position_+axial;note.lateralSquare=dot(lateral,lateral);
        // Reach guards the uncommitted approach. After admission, project
        // controller travel onto the rail and clamp at both mechanical stops.
        const float onRail=dot(at,localTravel)/square;
        const Vec3 offRail=subtract(at,{localTravel.x*onRail,localTravel.y*onRail,localTravel.z*onRail});
        note.lateralSquare=dot(offRail,offRail);
        const float slack=gripTune(GripTune::PumpRailSlack);
        if(phase_==PumpGripPhase136::Aligning&&note.lateralSquare>slack*slack)
            return finish(PumpTargetReason138::Lateral);
        (void)lateral;
        const float beyond=.20f/std::sqrt(square);
        if(phase_==PumpGripPhase136::Aligning&&(note.proposed<-beyond||note.proposed>1.f+beyond))
            return finish(PumpTargetReason138::Axial);
        // When acquired at the front stop, small changes in hand spacing
        // during aim should not start a stroke. Recover the lost travel
        // gradually, reaching the original position at half travel.
        // R88l (finding 4): a slide gripped mid-stroke and pushed closed had no slack, so a hand-spacing drift
        // of 4% of the stroke reopened it past the stop and _Global_BunkerVRMechanicalReady silently refused
        // the shot. Once the slide has reached the front stop in this grip (proposed <= 0, latched), the same
        // slack applies whatever the grip point. For a front grip (position_ == 0, proposed == axial) the
        // mapping is exactly the original one; it is continuous at 0 and at half travel.
        // (.005 of the stroke: a push that lands exactly on the stop must latch despite float rounding.)
        if(phase_==PumpGripPhase136::Active && note.proposed<=.005f)frontReached_=true;
        if(phase_==PumpGripPhase136::Active && (position_<=.001f||frontReached_) && note.proposed>0 && note.proposed<.50f) {
            constexpr float slack=.10f;
            note.proposed=std::max(0.f,note.proposed-slack)*(.50f/(.50f-slack));
        }
        const float p=phase_==PumpGripPhase136::Aligning?position_:std::clamp(note.proposed,0.f,1.f);
        Matrix result=phase_==PumpGripPhase136::Active?multiply(closed,attachment_):closed;
        const float displacement=phase_==PumpGripPhase136::Active?p-position_:p;
        result.m[3]+=travel.x*displacement;result.m[7]+=travel.y*displacement;result.m[11]+=travel.z*displacement;
        if(!rigidified(result))return finish(PumpTargetReason138::Frame);
        output=result;return finish(PumpTargetReason138::Accepted);
    }
    bool displayTravel(const Matrix& closed,const Matrix& rear,const Matrix& tracked,float& output,
                       PumpTargetObservation138* observation=nullptr)const{
        PumpTargetObservation138 sample;
        Matrix unused;
        const bool accepted=phase_==PumpGripPhase136::Active&&target(closed,rear,tracked,unused,&sample);
        if(observation)*observation=sample;
        if(!accepted)return false;
        output=std::clamp(sample.proposed,0.f,1.f);
        return true;
    }
    bool activate(uint64_t revision,uint64_t now,const Matrix& closed,const Matrix& rear,
                  const Matrix& tracked,const Matrix& physical){
        Matrix wanted;if(phase_!=PumpGripPhase136::Aligning||revision!=revision_||!progressing(began_,now)||
           !rigidMatrix(physical)||!target(closed,rear,tracked,wanted))return false;
        const auto delta=subtract(position(physical),position(wanted)),angle=worldRotationVector(physical,wanted);
        if(dot(delta,delta)>.008f*.008f||dot(angle,angle)>.12f*.12f)return false;
        // Discard all controller travel during alignment. The pump stayed at
        // its actual native position; no delayed input stroke may catch up.
        trackingStart_=transform(inverseRigid(closed),position(tracked));
        attachment_=multiply(inverseRigid(closed),physical);phase_=PumpGripPhase136::Active;frontReached_=false;return true;
    }
    // R35 (user on 1395: "When I grip the slide, it should instantly teleport my
    // hand to the authored grip zone, not 'animate' or lerp slowly to it"): the
    // slide grip is display-only. The grant becomes Active at once, attached at
    // the authored grip at the slide's current travel; tracking starts from the
    // controller now, on the same rail every later target()/motion() uses.
    bool activateDisplay(const Matrix& closed,const Matrix& rear,const Matrix& tracked){
        Vec3 travel;float square=0;
        if(phase_!=PumpGripPhase136::Aligning||!frame(closed,rear,travel,square)||!rigidMatrix(tracked))return false;
        Matrix at=closed;at.m[3]+=travel.x*position_;at.m[7]+=travel.y*position_;at.m[11]+=travel.z*position_;
        trackingStart_=transform(inverseRigid(closed),position(tracked));
        attachment_=multiply(inverseRigid(closed),at);phase_=PumpGripPhase136::Active;frontReached_=false;return true;
    }
    bool motion(const Matrix& closed,const Matrix& rear,const Matrix& physical,float current,float& output)const{
        Vec3 travel;float square=0;
        if(phase_!=PumpGripPhase136::Active||!frame(closed,rear,travel,square)||!rigidMatrix(physical)||!std::isfinite(current)||current<0||current>1)return false;
        const Matrix origin=multiply(closed,attachment_);
        const Vec3 delta=subtract(position(physical),position(origin));const float displacement=dot(delta,travel)/square;
        const float p=position_+displacement;
        const Vec3 lateral=subtract(delta,{travel.x*displacement,travel.y*displacement,travel.z*displacement});const auto angle=worldRotationVector(origin,physical);
        if(dot(lateral,lateral)>.015f*.015f||dot(angle,angle)>.35f*.35f||std::fabs(p-current)>.5f)return false;
        output=std::fmax(0.f,std::fmin(1.f,p));return true;
    }
    // A physical weapon supplies its measured slide travel. Retain the exact
    // accepted hand attachment while following that body, rather than moving
    // the rendered/physical hand ahead to the raw controller's request.
    bool physicalTarget(const Matrix& closed,const Matrix& rear,float measured,Matrix& output)const{
        Vec3 travel;float square=0;
        if(phase_!=PumpGripPhase136::Active||!frame(closed,rear,travel,square)||
           !std::isfinite(measured)||measured<0||measured>1)return false;
        Matrix result=multiply(closed,attachment_);
        result.m[3]+=travel.x*(measured-position_);
        result.m[7]+=travel.y*(measured-position_);
        result.m[11]+=travel.z*(measured-position_);
        if(!rigidified(result))return false;
        output=result;return true;
    }
    void release(uint64_t step,uint64_t now){if(phase_==PumpGripPhase136::Aligning||phase_==PumpGripPhase136::Active){phase_=PumpGripPhase136::Releasing;releaseStep_=step;releaseStamp_=now;releasePlanProbe_=0;}}
    bool acknowledgeReleasePlan(unsigned completed,uint64_t now){
        if(phase_!=PumpGripPhase136::Releasing||completed<=releasePlanProbe_||completed>21||!progressing(releaseStamp_,now))return false;
        releasePlanProbe_=completed;progressStamp_=now;return true;
    }
    bool releaseExpired(uint64_t now)const{return phase_==PumpGripPhase136::Releasing&&!progressing(releaseStamp_,now);}
    bool attached(uint64_t hand,uint64_t step)const{
        if(hand!=identity_.hand)return false;
        if(phase_==PumpGripPhase136::Aligning||phase_==PumpGripPhase136::Active)return true;
        // Do not let a timer re-enable an overlapping pair. The idle owner
        // must finish a proven clear restoration, or retire only this hand
        // before clearing an expired750ms restoration lease. A stalled owner
        // cannot run another joined native step before doing that cleanup.
        return phase_==PumpGripPhase136::Releasing&&releaseStep_&&step>=releaseStep_;
    }
};
}
