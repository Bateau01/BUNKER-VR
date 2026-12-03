// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace bvr {
// SOMA S26FV/S26HQ shoulders_r.inc, with explicit Bunker world/input epochs.
// This estimates a reference heading only. It never writes camera or physics.
class TorsoHeading {
    float heading=0,inputYaw=0,turnRate=0,headReference=0,steady=0,beyond=0;
    int64_t time=0;
    uint64_t epoch=0,generation=0;
    int beyondSide=0,turnSide=0;
    bool valid=false,following=false,reaching=false,trackerSeen=false,headSeen=false,headVertical=false,turning=false;
    static float angle(float x){return std::remainder(x,6.2831853071795864769f);}
public:
    void reset(){*this=TorsoHeading{};}
    bool active()const{return valid;}
    bool reach()const{return reaching;}
    bool physicalTurn()const{return turning;}
    float yaw()const{return heading;}
    float stableHead(uint64_t worldEpoch,uint64_t inputGeneration,float yaw,float horizontal) {
        if(worldEpoch!=epoch||inputGeneration!=generation){reset();epoch=worldEpoch;generation=inputGeneration;}
        if(!std::isfinite(horizontal)||horizontal<0||horizontal>1.1f)horizontal=0;
        if(horizontal<.25f)headVertical=true;
        else if(horizontal>.35f)headVertical=false;
        if(!headVertical&&std::isfinite(yaw)){headReference=angle(yaw);headSeen=true;}
        return headSeen?headReference:0;
    }
    bool step(int64_t now,uint64_t worldEpoch,uint64_t inputGeneration,bool trackedHead,
              float head,bool reachGuard,float handsYaw=0,bool hands=false,bool trackedWaist=false,float waist=0) {
        if(worldEpoch!=epoch||inputGeneration!=generation){reset();epoch=worldEpoch;generation=inputGeneration;}
        if(!epoch||!generation||!trackedHead||now<=0||!std::isfinite(head)) {
            valid=following=reaching=headSeen=headVertical=trackerSeen=turning=false;turnRate=beyond=0;beyondSide=turnSide=0;return false;
        }
        head=angle(head);
        hands=hands&&std::isfinite(handsYaw);
        trackedWaist=trackedWaist&&std::isfinite(waist);
        float target=trackedWaist?angle(waist):head;
        const float corroboration=hands?angle(handsYaw-head):0;
        if(!trackedWaist&&hands&&std::fabs(corroboration)<.785398164f)target=angle(head+.20f*corroboration);
        if(!valid||now<time||now-time>250000000) {
            heading=inputYaw=target;turnRate=0;valid=true;time=now;
            following=turning=false;beyond=0;beyondSide=turnSide=0;reaching=reachGuard;trackerSeen=trackedWaist;return true;
        }
        if(now==time)return true;
        const float dt=std::min(float(now-time)*1e-9f,.05f);time=now;
        if(trackerSeen!=trackedWaist){inputYaw=target;turnRate=0;turning=false;beyond=0;beyondSide=turnSide=0;}
        trackerSeen=trackedWaist;reaching=reachGuard;
        const float limit=6.283185307f*dt;
        if(trackedWaist){
            // A tracked waist is the torso: follow it closely (unchanged).
            const float speed=std::min(std::fabs(angle(target-inputYaw))/dt,6.283185307f);
            inputYaw=target;
            turnRate+=(speed-turnRate)*(12.f*dt)/(1.f+6.f*dt);
            const float gain=14.f,alpha=(gain*dt)/(1.f+.5f*gain*dt);
            const float delta=angle(target-heading);
            heading=angle(heading+std::clamp(delta*alpha,-limit,limit));
            following=std::fabs(delta)>.001745329f;
            return true;
        }
        // R22 (user report 2026-11-12: forward movement turning sideways and
        // holsters not matching the body). The old estimate followed the head
        // within ~0.1-0.2 s, so every head-only look turned the "body".
        // Without a torso tracker the heading is an estimate (AGENTS.md):
        //  - head-only looks inside a deadzone (50 deg; 70 deg while a hand
        //    reaches a body slot) leave it unchanged;
        //  - beyond the deadzone it follows, holding the head at the edge
        //    (a physical turn is followed at once);
        //  - neutral hands (low, in front, spread; body_slots corroboration)
        //    are the torso: it settles to them in ~0.3 s;
        //  - otherwise, once the head has been steady 0.8 s and no slot is
        //    reached, it recentres on the head over ~0.8 s (people mostly
        //    face where they look); glances and look-arounds do not drag it.
        // Rate-limited to 360 deg/s as before. Half Life: Alyx keeps no torso
        // estimate (HMD-relative backpack); see audit/alyx-throw-body-R22.md.
        const float speed=std::min(std::fabs(angle(head-inputYaw))/dt,6.283185307f);
        inputYaw=head;
        turnRate+=(speed-turnRate)*(12.f*dt)/(1.f+6.f*dt);
        const float dead=reachGuard?1.2217305f:.87266463f;
        float desired=heading;
        const float offset=angle(head-desired);
        if(offset>dead)desired=angle(head-dead);else if(offset<-dead)desired=angle(head+dead);
        // R87 (user report on 1783: the body "doesn't properly follow my
        // physical real-life turns sometimes"). A head held at or beyond the
        // deadzone edge on one side for 0.3 s is a physical turn (a glance
        // returns sooner): follow the head itself with a 0.25 s time constant
        // until within 1 deg (or the head crosses back). Before R87 the heading
        // stayed pinned 50/70 deg behind until the head had been steady 0.8 s,
        // and never caught up while a hand rested near a holster.
        if(turning&&offset*float(turnSide)<=.0174533f){turning=false;turnSide=0;}
        const int side=offset>=dead-.0175f?1:offset<=-(dead-.0175f)?-1:0;
        if(side&&side==beyondSide)beyond+=dt;else{beyondSide=side;beyond=side?dt:0.f;}
        if(!turning&&beyond>=.3f){turning=true;turnSide=beyondSide;}
        const bool neutralHands=hands&&std::fabs(corroboration)<.785398164f;
        if(turning){
            const float a=dt/(.25f+dt);
            desired=angle(desired+angle(head-desired)*a);
        }else if(neutralHands){
            const float a=dt/(.30f+dt);
            desired=angle(desired+angle(handsYaw-desired)*a);
        }else if(!reachGuard&&turnRate<.6f&&steady>.8f){
            // Only a head held steady for 0.8 s recentres (a glance is
            // shorter; a physical turn persists), then over ~0.8 s.
            // R87: never while a hand is inside a zone (the guard is now the
            // zone itself): a hand resting on a holster while the player
            // watches something aside must not see the holster turn away.
            // Physical turns beyond the deadzone are still followed above.
            const float a=dt/(.8f+dt);
            desired=angle(desired+angle(head-desired)*a);
        }
        steady=turnRate<.6f?steady+dt:0.f;
        const float delta=angle(desired-heading);
        heading=angle(heading+std::clamp(delta,-limit,limit));
        following=std::fabs(delta)>.001745329f;
        return true;
    }
};
}
