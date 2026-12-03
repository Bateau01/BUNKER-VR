// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include "held_anchor.h"
namespace bvr {
struct RoundRecoveryIdentity {
    uint64_t epoch=0,world=0,hand=0,body=0,input=0;
    int64_t press=0;
    EntityIdentity owner{};
    unsigned kind=2;
    bool operator==(const RoundRecoveryIdentity& other)const {
        return epoch==other.epoch&&world==other.world&&hand==other.hand&&body==other.body&&
            input==other.input&&press==other.press&&owner==other.owner&&kind==other.kind;
    }
};
enum class RoundRecoveryPhase {Empty,Aligning,Staged,Ready};
struct RoundRecoveryMotion {
    Vec3 handCenter{},bodyCenter{},handVelocity{},bodyVelocity{},handOmega{},bodyOmega{};
};
inline bool roundRecoveryRelativeMotion(const RoundRecoveryMotion& in,Vec3& linear,Vec3& angular) {
    linear=angular={};
    if(!finite(in.handCenter)||!finite(in.bodyCenter)||!finite(in.handVelocity)||
       !finite(in.bodyVelocity)||!finite(in.handOmega)||!finite(in.bodyOmega))return false;
    // Newton velocities refer to each body's COM. Compare at the round COM,
    // so common rigid rotation is not mistaken for slip at an offset grip.
    const auto expected=heldAdd(in.handVelocity,cross(in.handOmega,subtract(in.bodyCenter,in.handCenter)));
    linear=subtract(in.bodyVelocity,expected);angular=subtract(in.bodyOmega,in.handOmega);
    return finite(linear)&&finite(angular);
}
// Value-only regrip of an ALREADY acquired native round. This class cannot
// select contacts, claim input, debit inventory, change a collider or move a
// body. Engine admission and the native held servo retain those responsibilities.
class RoundRecoveryGrip {
    RoundRecoveryIdentity id_{};
    RoundRecoveryPhase phase_=RoundRecoveryPhase::Empty;
    HeldAnchor previous_,target_;
    Matrix handToBody_=identity();
    uint64_t start_=0,observed_=0,lastStep_=0,stagedStep_=0,revision_=0;
    unsigned alignedSteps_=0;
    float lastDistance_=0,lastRotation_=0,lastLinear_=0,lastAngular_=0;
    uint64_t pauseStart_=0;
    bool paused_=false;
public:
    void clear(){*this={};}
    bool begin(const RoundRecoveryIdentity& id,uint64_t now,const HeldAnchor& previous,
               const Matrix& tracked,const Matrix& physicalHand,const Matrix& handToBody) {
        if(phase_!=RoundRecoveryPhase::Empty||!id.epoch||!id.world||!id.hand||!id.body||
           !id.input||id.press<=0||id.owner.isInvalid()||id.kind>=2||
           !rigidMatrix(tracked)||!rigidMatrix(physicalHand)||!rigidMatrix(handToBody))return false;
        HeldAnchor target;
        const Matrix desired=multiply(physicalHand,handToBody);
        Matrix previousHand;
        if(!previous.currentHand(id.epoch,id.body,desired,previousHand))return false;
        if(!target.capture(id.epoch,id.body,tracked,physicalHand,desired,heldPosition(physicalHand)))return false;
        id_=id;start_=observed_=now;previous_=previous;target_=target;
        handToBody_=handToBody;phase_=RoundRecoveryPhase::Aligning;return true;
    }
    bool live(const RoundRecoveryIdentity& id,uint64_t now,bool holding)const {
        return !paused_&&phase_!=RoundRecoveryPhase::Empty&&id==id_&&holding&&now>=start_&&now>=observed_&&
            now-observed_<=100;
    }
    // Only the native owner may call this after proving a NEW fresh sample of
    // the same consumed press and a later successful physics step. A processing
    // gap discards settling evidence, not the already accepted physical hold.
    bool resumeObservation(const RoundRecoveryIdentity& id,uint64_t now,uint64_t step,bool holding) {
        if(paused_||phase_!=RoundRecoveryPhase::Aligning||!(id==id_)||!holding||
           now<observed_||now-observed_<=100||!step||step<=lastStep_)return false;
        observed_=now;alignedSteps_=0;lastStep_=0;return true;
    }
    // Native pause observation is separate from input authority. Never revive
    // a stale observation or manufacture alignment steps. This is an already
    // owned item: contact may postpone its authored pose for any duration.
    // Fresh observations, identity and actual grip remain mandatory.
    bool observePause(const RoundRecoveryIdentity& id,uint64_t now,bool pause) {
        if(!(id==id_)||(phase_!=RoundRecoveryPhase::Aligning&&phase_!=RoundRecoveryPhase::Staged))return false;
        if(paused_){
            if(now<pauseStart_)return false;
            if(!pause){const auto elapsed=now-pauseStart_;start_+=elapsed;observed_+=elapsed;paused_=false;pauseStart_=0;}
            return true;
        }
        if(!pause)return true;
        if(!live(id,now,true))return false;
        paused_=true;pauseStart_=now;return true;
    }
    bool paused()const{return paused_;}
    // R29 (user on 1327: a picked-up ejected round "didn't use my authored
    // shell/bullet hand pose"): a LOOSE ROUND (`looseRound`) is a 12 g body the
    // hand servo carries; held by a moving hand it trails its grip target by more
    // than 1.5 mm / 0.025 rad, so the authored pinch formed only with the hand
    // held still. A loose round aligns within 1 cm / 0.2 rad; the relative-motion
    // gates (the recorded false-readiness sequences) are unchanged, and weapons
    // keep their exact tolerances. The authored presentation then draws the
    // round on the pinch target.
    float lastDistance()const{return lastDistance_;}
    float lastRotation()const{return lastRotation_;}
    float lastLinear()const{return lastLinear_;}
    float lastAngular()const{return lastAngular_;}
    // R37 U3 row 8 / L2: moving-hand weapon alignment (see observe). Metres, radians, m/s, rad/s.
    // Fitted to the measured trail of a servo-carried gun in a hand swaying at ~0.4 m/s (r37u3a,
    // production "Weapon grip aligning" log, headset cadence): 20-40 mm, 0.02-0.13 rad, slip
    // 0.09-0.33 m/s, 0.13-0.67 rad/s for 0.9 s; with the old 1.5 mm rule it staged after ~0.9 s
    // only when the sway passed through the pose (1421 headset: 3-50 s).
    static constexpr uint64_t weaponSettleMs=120;
    struct Tolerance {float distance,rotation,linear,angular;};
    static constexpr Tolerance weaponMovingTolerance{.045f,.30f,.60f,4.0f};
    bool observe(const RoundRecoveryIdentity& id,uint64_t now,uint64_t step,bool holding,
                 const Matrix& physicalHand,const Matrix& actualBody,const RoundRecoveryMotion& motion,
                 bool caughtShotgunHandle=false,bool looseRound=false) {
        if(!live(id,now,holding)||!step||!rigidMatrix(physicalHand)||!rigidMatrix(actualBody))return false;
        Vec3 linear,angular;
        if(!roundRecoveryRelativeMotion(motion,linear,angular))return false;
        if(step<lastStep_)return false;
        if(step==lastStep_)return true; // Neither freshness nor stability renews.
        const Matrix desired=multiply(physicalHand,handToBody_);
        const Vec3 delta=subtract(heldPosition(actualBody),heldPosition(desired));
        const Vec3 rotation=worldRotationVector(actualBody,desired);
        const float distance=looseRound?.010f:(caughtShotgunHandle?.002f:.0015f);
        const float turn=looseRound?.2f:.025f;
        lastDistance_=std::sqrt(dot(delta,delta));lastRotation_=std::sqrt(dot(rotation,rotation));
        bool close=dot(delta,delta)<=distance*distance&&dot(rotation,rotation)<=turn*turn&&
            dot(linear,linear)<=.020f*.020f&&dot(angular,angular)<=.1f*.1f;
        lastLinear_=std::sqrt(dot(linear,linear));lastAngular_=std::sqrt(dot(angular,angular));
        // R37 U3 row 8 / L2 (1421 headset: guns took 3-50 s to finish aligning into Henri's grip;
        // revolver grabbed 136.6 s, staged 165.3 s; shotgun 195.0 -> 245.6 s; every dry fire before):
        // the exact rule above (1.5 mm, 0.025 rad, 2 cm/s and 0.1 rad/s of slip, two steps) is met
        // only by a motionless hand: a hand that moves (median physical lag 39 mm, p90 106 mm) keeps
        // a servo-carried gun a few mm and a few cm/s off it. Since R36 the gun and hand are drawn in
        // the authored grip on the controller from the grab's first render, and the held gun never
        // collides with its own hand, so staging changes no drawn pose. A WEAPON (not a loose round)
        // that has been aligning for weaponSettleMs is therefore accepted within weaponMovingTolerance
        // (the gun in the hand, moving with it) for the same two consecutive steps. Contact that holds
        // the gun 2.5 cm away still never becomes readiness (unit test `deadline`), and a body crossing
        // the pose in the first settle window still needs the exact rule (`crossing`).
        // A loose round (R29 tolerances 1 cm / 0.2 rad) gets the same moving-hand slip allowance
        // after the settle window, keeping its own distance and turn (row 19: floor shells).
        if(!close&&now>=start_&&now-start_>=weaponSettleMs){
            const auto& t=weaponMovingTolerance;
            const float d=looseRound?distance:t.distance,r=looseRound?turn:t.rotation;
            close=dot(delta,delta)<=d*d&&dot(rotation,rotation)<=r*r&&
                dot(linear,linear)<=t.linear*t.linear&&dot(angular,angular)<=t.angular*t.angular;
        }
        const bool consecutive=lastStep_&&step==lastStep_+1;
        alignedSteps_=close?(consecutive?std::min(alignedSteps_+1,2u):1u):0u;
        lastStep_=step;observed_=now;return true;
    }
    bool aligned()const{return alignedSteps_>=2;}
    bool staged(uint64_t revision,uint64_t step) {
        if(phase_!=RoundRecoveryPhase::Aligning||!aligned()||!revision||!step||step!=lastStep_)return false;
        revision_=revision;stagedStep_=step;phase_=RoundRecoveryPhase::Staged;return true;
    }
    // The owner must separately prove the exact native lease, current input
    // and held graph. This exception permits continuity for one warm step only.
    bool warmStep(uint64_t hand,uint64_t revision,uint64_t step)const {
        return phase_==RoundRecoveryPhase::Staged&&hand==id_.hand&&revision==revision_&&
            stagedStep_!=UINT64_MAX&&step==stagedStep_+1;
    }
    bool warmed(uint64_t hand,uint64_t revision,uint64_t step,bool successful) {
        if(phase_!=RoundRecoveryPhase::Staged||hand!=id_.hand||revision!=revision_||
           step<=stagedStep_||!successful||!aligned())return false;
        phase_=RoundRecoveryPhase::Ready;return true;
    }
    RoundRecoveryPhase phase()const{return phase_;}
    // Tick at which this alignment began (pause time excluded); display only.
    uint64_t startedAt()const{return start_;}
    // Authored recovered ammo follows the actual collision-resolved hand,
    // including after contact ends. A frozen controller/acquisition offset
    // cannot describe a physical hand that subsequently recovers from contact.
    bool physicalTarget()const{return phase_!=RoundRecoveryPhase::Empty;}
    const RoundRecoveryIdentity& binding()const{return id_;}
    const Matrix& handToBody()const{return handToBody_;} // Immutable authored body-origin frame.
    const HeldAnchor& target()const{return target_;}
    const HeldAnchor& presentation()const{return phase_==RoundRecoveryPhase::Ready?target_:previous_;}
};
}
