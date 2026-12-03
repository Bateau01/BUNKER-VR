// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
namespace bvr {
// A completed pull authorizes one synchronous handoff attempt for its exact
// inventory source and controller sample. No pointers survive the call. Native
// permission, right-hand grip continuity and acquisition still need validation.
class FlareHandoff {
    uint64_t epoch_=0,generation_=0,right_=0,issued_=0,lastPull_=0;
    EntityIdentity source_{};
    bool pending_=false;
public:
    void cancel(){pending_=false;}
    bool issue(uint64_t epoch,uint64_t generation,EntityIdentity source,
               uint64_t pullFrame,uint64_t rightFrame,uint64_t now){
        cancel();
        if(!epoch||!generation||!pullFrame||!rightFrame||pullFrame<=lastPull_)return false;
        lastPull_=pullFrame;epoch_=epoch;generation_=generation;source_=source;
        right_=rightFrame;issued_=now;pending_=true;return true;
    }
    bool consume(uint64_t epoch,uint64_t generation,EntityIdentity source,
                 uint64_t rightFrame,uint64_t now,bool permitted){
        const bool accepted=pending_&&permitted&&epoch==epoch_&&generation==generation_&&
            source==source_&&rightFrame==right_&&now>=issued_&&now-issued_<=100;
        cancel(); // rejection cannot leave authority available to a retry
        return accepted;
    }
};
}
