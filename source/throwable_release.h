// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include <cmath>
namespace bvr {
// A release ticket authorizes one attempt, not inventory debit. The native
// owner revalidates permission, item identity, readiness and the same frame.
//
// 1142 headset report (R12 #10): an item that entered the hand under an
// already-closed grip (left shoulder, bag, world grab) needed a second
// squeeze and release before it was thrown, because the gesture demanded a
// neutral sample first. SOMA h14_release: the grip that holds the item owns
// it, and opening that grip (< 0.28) is the release. The first valid sample
// of a new owner therefore adopts a closed grip (>= 0.28) as held; a new press
// after a release still needs neutral -> >= 0.72.
class ThrowableRelease {
    uint64_t epoch_=0,frame_=0,stamp_=0;EntityIdentity owner_{};
    bool neutral_=false,held_=false,fresh_=true,unready_=false;
public:
    void clear(){epoch_=frame_=stamp_=0;owner_={};neutral_=held_=unready_=false;fresh_=true;}
    // Cancellation forgets the press; the next valid sample re-adopts the
    // grip's current state (closed = held, open = neutral).
    void cancel(){neutral_=held_=false;fresh_=true;}
    // Only after a separately authorized physical inventory handoff succeeds.
    // Carry its existing hold into the new native entity; do not demand a
    // release/re-grip that would drop the newly lit flare unintentionally.
    bool adoptHeld(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now){
        clear();if(!epoch||!frame)return false;
        epoch_=epoch;owner_=owner;frame_=frame;stamp_=now;held_=true;fresh_=false;return true;
    }
    // True once after the most recent sample released a held item that was
    // not ready (unpinned grenade): the owner may drop it instead of throwing.
    bool takeUnreadyRelease(){const bool value=unready_;unready_=false;return value;}
    uint64_t sample(uint64_t epoch,EntityIdentity owner,uint64_t frame,uint64_t now,
        bool eligible,bool ready,bool motionValid,float squeeze) {
        if(epoch_!=epoch||owner_!=owner){clear();epoch_=epoch;owner_=owner;}
        if(!epoch||!frame||!std::isfinite(squeeze)||squeeze<0||squeeze>1){cancel();unready_=false;return 0;}
        if(frame<=frame_)return 0;
        unready_=false;
        if(now<stamp_||(frame_&&now-stamp_>100))cancel();
        frame_=frame;stamp_=now;
        if(!eligible||!motionValid){
            cancel();
            // An open grip during the refusal is still a real neutral sample.
            if(squeeze<.28f){neutral_=true;fresh_=false;}
            return 0;
        }
        if(fresh_){
            fresh_=false;
            if(squeeze>=.28f){held_=true;neutral_=false;return 0;}
        }
        if(squeeze<.28f){
            const bool release=held_;held_=false;neutral_=true;
            if(release&&!ready)unready_=true;
            return release&&ready?frame:0;
        }
        if(squeeze>=.72f&&neutral_){neutral_=false;held_=true;}
        return 0;
    }
};
}
