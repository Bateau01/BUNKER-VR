// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// Native force accumulators survive grip release/reacquisition. A new grip
// ticket or caller step cannot authorize a second write before HPL consumes
// the first. Retire only on native destruction or an outer physics return.
class HeldForceWindow {
    struct Entry {uintptr_t world=0,body=0;};
    Entry entries[256]{};
public:
    bool eligible(uintptr_t world,uintptr_t body)const {
        if(!world||!body)return false;
        bool space=false;
        for(const auto& entry:entries){
            if(entry.body==body)return false;
            if(!entry.body)space=true;
        }
        return space;
    }
    bool commit(uintptr_t world,uintptr_t body){
        if(!eligible(world,body))return false;
        for(auto& entry:entries)if(!entry.body){entry={world,body};return true;}
        return false;
    }
    void retireBody(uintptr_t body){for(auto& entry:entries)if(entry.body==body)entry={};}
    void finishWorld(uintptr_t world){for(auto& entry:entries)if(entry.world==world)entry={};}
};
}
