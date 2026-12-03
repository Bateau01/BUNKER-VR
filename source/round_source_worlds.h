// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// The lifecycle/controller world is an opaque generation token (currently the
// epoch), never an engine pointer. The physics key comes from a validated native
// hand lease. Values only: this binding cannot validate/dereference a pointer.
struct RoundSourceWorlds {
    uint64_t logicalContext=0,physicsWorld=0;
    uint64_t physicsForContext(uint64_t context)const {
        return context&&context==logicalContext?physicsWorld:0;
    }
    bool matchesContext(uint64_t context)const{return physicsForContext(context)!=0;}
    bool matches(uint64_t context,uint64_t physics)const {
        return physics&&physicsForContext(context)==physics;
    }
};
}
