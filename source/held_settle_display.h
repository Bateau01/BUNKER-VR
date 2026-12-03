// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R37 fix pass 3 (row 19 / group D; display only). While a picked-up loose round aligns into
// Henri's pinch, the hand is drawn on its PHYSICAL body (R32: a lock onto the round darted the
// drawn hand). When that hold begins on a hand resting on the shell/floor, the physical body
// settles: it drops 4.7-13.6 mm in single physics steps once the held shell no longer supports it,
// and moves 7-11 mm per render while the pinch shape stages (r37v / r37g2 "Loose round hold step",
// "Hand present jump ... held=1 tool=4"), with the controller still. Drawn at 2 renders per step
// these solver settle steps are visible hand jumps that the player did not make.
// This presentation follows the CONTROLLER's own motion every render (rigidly, so real hand
// motion is never delayed) and approaches the physical body's settle at a bounded rate
// (`maxStep` per render, about 0.6 m/s at 120 Hz), so the drawn root converges onto the physical
// body (and, after Ready, onto the held presentation) without a step. It is not a filter on the
// player's motion: with the physical body still, it reaches it within a few renders and is then
// exactly the input presentation. A settle starts from the root drawn on the previous render (the
// hold's anchor presentation or the free hand before the alignment began: r37p3a 11.1 mm at that
// switch). Bounded: after the settle ends it hands back to the input pose as soon as that is within
// one bounded step, or after `convergeNs` at the latest.
#include "rotation_vector.h"
#include <cstdint>
namespace bvr {
class HeldSettleDisplay {
public:
    static constexpr float maxStep=.005f;                 // m per render beyond the controller's motion
    static constexpr float maxTurn=.07f;                  // rad per render (4 deg)
    static constexpr float convergedStep=.0005f;           // m
    static constexpr float convergedTurn=.0087f;           // rad (0.5 deg)
    static constexpr int64_t convergeNs=600000000;         // after the settle: at most 0.6 s
    static constexpr int64_t gapNs=100000000;              // a render gap longer than this restarts
    void reset(){active_=false;}
    bool active()const{return active_;}
    // `settling`: this render's input presentation is the physical body of an aligning/staged
    // loose round. `hold`/`ticket`: the hold and hand identity (a change restarts). Returns the
    // root to draw; `limited` (optional) is set when the bounded approach changed it this render.
    // `previous` (optional): the root this hand was drawn at on the previous render; a settle starts
    // from it (the first settling render can follow a differently drawn one: the hold's anchor
    // presentation before the alignment, or the free hand), else from the input.
    Matrix apply(uint64_t ticket,uint64_t hold,bool settling,int64_t displayTime,
                 const Matrix& controller,const Matrix& input,bool* limited=nullptr,const Matrix* previous=nullptr,
                 const Matrix* previousController=nullptr){
        if(limited)*limited=false;
        if(!rigidMatrix(controller)||!rigidMatrix(input)||displayTime<=0){active_=false;return input;}
        const bool same=active_&&ticket==ticket_&&hold==hold_&&displayTime>=time_&&displayTime-time_<=gapNs;
        if(!same){
            active_=false;
            if(!settling)return input;
            active_=true;ticket_=ticket;hold_=hold;controller_=controller;endedAt_=0;
            if(!previous||!rigidMatrix(*previous)){drawn_=input;time_=displayTime;return input;}
            drawn_=*previous;time_=displayTime-1;
            // Preserve the controller-relative pose at the acquisition edge.
            // A previous world-space root belongs to the previous controller.
            if(previousController&&rigidMatrix(*previousController))controller_=*previousController;
        }
        if(displayTime==time_)return drawn_;                // the same render asked again
        // The controller's motion since the last render carries the drawn root rigidly.
        Matrix carried=multiply(multiply(controller,inverseRigid(controller_)),drawn_);
        Vec3 d{input.m[3]-carried.m[3],input.m[7]-carried.m[7],input.m[11]-carried.m[11]};
        const float distance=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
        Vec3 turn=worldRotationVector(carried,input);
        const float angle=std::sqrt(turn.x*turn.x+turn.y*turn.y+turn.z*turn.z);
        const bool cut=distance>maxStep||angle>maxTurn;
        if(!settling){
            // After the settle: hand back as soon as the input is within one bounded step (so the held
            // presentation's own rigid relations are never disturbed longer than needed), or at the cap.
            if(!endedAt_)endedAt_=displayTime;
            if(!cut||displayTime-endedAt_>convergeNs){active_=false;return input;}
        }else endedAt_=0;
        Matrix out=input;
        if(cut){
            const float ts=distance>maxStep?maxStep/distance:1.f,ta=angle>maxTurn?maxTurn/angle:1.f;
            out=multiply(rotationVectorMatrix({turn.x*ta,turn.y*ta,turn.z*ta}),carried);
            out.m[3]=carried.m[3]+d.x*ts;out.m[7]=carried.m[7]+d.y*ts;out.m[11]=carried.m[11]+d.z*ts;
            if(limited)*limited=true;
        }
        if(!rigidMatrix(out)){active_=false;return input;}
        drawn_=out;controller_=controller;time_=displayTime;
        return out;
    }
private:
    bool active_=false;uint64_t ticket_=0,hold_=0;Matrix drawn_{},controller_{};int64_t time_=0,endedAt_=0;
};
}
