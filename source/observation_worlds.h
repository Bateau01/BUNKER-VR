// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// Diagnostic values only. Never dereference cached addresses; explicit native
// world destruction retires the slot, so address reuse gets a new serial.
class ObservationWorlds {
    struct Slot {uintptr_t world=0;uint64_t serial=0;};Slot slots[8]{};
    uint64_t next=0;unsigned active=0;
public:
    uint64_t identity(uintptr_t world){
        if(!world)return 0;
        for(const auto& slot:slots)if(slot.world==world)return slot.serial;
        if(next==UINT64_MAX)return 0;
        for(auto& slot:slots)if(!slot.world){slot={world,++next};++active;return next;}
        return 0;
    }
    void retire(uintptr_t world){
        if(!active||!world)return;
        for(auto& slot:slots)if(slot.world==world){slot={};--active;return;}
    }
};
}
