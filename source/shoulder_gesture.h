// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "shoulder_admission.h"
namespace bvr {
class ShoulderGesture {
    ShoulderDeposit deposit;
    ShoulderEntry entry;
    uint64_t epoch_=0,frame_=0,step_=0,stamp_=0;
    bool neutral_=false,pressed_=false,holding_=false,depositReady_=false,drawReady_=false;
    ShoulderIdentity item_{};
public:
    void clear(){*this={};}
    bool depositReady()const{return depositReady_;}
    bool ready()const{return depositReady_||drawReady_;}
    // An actually acquired physical item already owns its original grip.
    // Seed deposit continuity without inventing another squeeze/regrip. This
    // emits no readiness or deposit; ordinary zone/withdrawal samples decide.
    bool adoptHeld(uint64_t epoch,uint64_t frame,uint64_t now,unsigned side,
                   ShoulderIdentity id,float squeeze) {
        if(!epoch||!frame||side>1||!std::isfinite(squeeze)||squeeze<.28f||squeeze>1)return false;
        if(epoch_==epoch&&(frame<frame_||now<stamp_))return false;
        if(epoch_==epoch&&holding_&&id==item_&&pressed_){
            if(now-stamp_>100){
                // A proven owned grip may continue, but old readiness cannot.
                deposit.clear();entry.clear();depositReady_=drawReady_=false;neutral_=false;
                frame_=frame;stamp_=now;
            }
            return true;
        }
        clear();epoch_=epoch;frame_=frame;stamp_=now;holding_=pressed_=true;item_=id;
        return true;
    }
    // Returns Stow=1, Draw=2, readiness=4. Call once per hand/input snapshot.
    unsigned sample(uint64_t epoch,uint64_t frame,uint64_t now,unsigned side,ShoulderIdentity id,
                    bool holding,bool depositAllowed,bool drawAllowed,float squeeze,Vec3 local,float radius,bool backpack=false) {
        if(!epoch||!frame||side>1||!std::isfinite(squeeze)||squeeze<0||squeeze>1||!finite(local)) {clear();return 0;}
        if(epoch_!=epoch||now<stamp_||(frame_&&now-stamp_>100)){clear();epoch_=epoch;}
        if(frame<=frame_)return 0;
        frame_=frame;stamp_=now;++step_;
        if(holding!=holding_||!(id==item_)) {
            deposit.clear();entry.clear();neutral_=pressed_=depositReady_=drawReady_=false;holding_=holding;item_=id;
        }
        const bool release=squeeze<.28f&&pressed_;
        const bool edge=squeeze>=.72f&&neutral_;
        if(squeeze<.28f){neutral_=true;pressed_=false;}
        else if(squeeze>=.72f){if(edge)pressed_=true;neutral_=false;}
        if(holding) {
            drawReady_=false;
            entry.clear();
            const bool previouslyReady=depositReady_;
            const bool ready=deposit.sample(id,side,epoch,step_,now,depositAllowed&&(pressed_||release),local,radius);
            depositReady_=ready;
            // A release cannot create its own readiness after withdrawal or
            // an unobserved entry. The accepted region is still checked now,
            // including its existing boundary tolerance and native permission.
            if(release){deposit.clear();depositReady_=false;return previouslyReady&&ready?1u:0u;}
            return ready?4u:0u;
        }
        deposit.clear();depositReady_=false;
        // Promise a fresh draw only while the same eligible, neutral hand is
        // inside the actual retrieval volume. A held squeeze is not readiness.
        const bool inside=(backpack?backpackRetrievalScore(local,radius):shoulderScore(local,radius,false))<=1.f;
        drawReady_=drawAllowed&&neutral_&&!pressed_&&inside;
        entry.sample(epoch,step_,now,0,drawAllowed,pressed_,edge,!drawAllowed);
        return entry.take(inside,drawAllowed)?2u:0u;
    }
};
}
