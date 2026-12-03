// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include <cstdint>
namespace bvr {
enum class BodySlotAction:unsigned {None,Stow,Draw};
class BodySlotGesture {
    uint64_t epoch_=0,frame_=0,stamp_=0;
    bool neutral_=false,stowArmed_=false,holding_=false,ready_=false;
public:
    void clear(){epoch_=frame_=stamp_=0;neutral_=stowArmed_=holding_=ready_=false;}
    // Current readiness (a hand able to act is inside), for the zone buzz.
    bool ready()const{return ready_;}
    // ready (optional): true once when a hand able to act here enters the
    // zone: an empty hand with the item available, or a hand holding it.
    // Readiness feedback must match what a squeeze or release would do.
    BodySlotAction sample(uint64_t epoch,uint64_t frame,uint64_t now,bool eligible,
        bool holding,bool occupied,bool handFree,float squeeze,Vec3 hand,Vec3 slot,float radius,bool* ready=nullptr) {
        const bool geometryValid=finite(hand)&&finite(slot)&&std::isfinite(radius)&&radius>0&&radius<=.3f;
        const Vec3 offset=subtract(hand,slot);
        return sampleInside(epoch,frame,now,eligible,holding,occupied,handFree,squeeze,
            geometryValid,dot(offset,offset)<=radius*radius,ready);
    }
    BodySlotAction sampleInside(uint64_t epoch,uint64_t frame,uint64_t now,bool eligible,
        bool holding,bool occupied,bool handFree,float squeeze,bool geometryValid,bool inside,bool* ready=nullptr) {
        if(ready)*ready=false;
        if(!epoch||!frame||!std::isfinite(squeeze)||squeeze<0||squeeze>1||!geometryValid){clear();return BodySlotAction::None;}
        if(epoch_!=epoch){clear();epoch_=epoch;}
        if(frame<=frame_)return BodySlotAction::None;
        if(now<stamp_||(frame_&&now-stamp_>100)){neutral_=stowArmed_=false;}
        frame_=frame;stamp_=now;
        if(!eligible){neutral_=stowArmed_=ready_=false;holding_=holding;return BodySlotAction::None;}
        if(holding_!=holding){holding_=holding;stowArmed_=false;}
        const bool able=inside&&(holding?!occupied:(occupied&&handFree));
        if(ready&&able&&!ready_)*ready=true;
        ready_=able;
        if(squeeze<.28f) {
            const bool release=stowArmed_;neutral_=true;stowArmed_=false;
            return release&&holding&&!occupied&&inside?BodySlotAction::Stow:BodySlotAction::None;
        }
        if(squeeze>=.72f) {
            const bool press=neutral_;neutral_=false;
            if(holding)stowArmed_=true;
            if(press&&!holding&&occupied&&handFree&&inside)return BodySlotAction::Draw;
        }
        return BodySlotAction::None;
    }
};
}
