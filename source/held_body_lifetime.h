// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
struct HeldBodyIdentity {
    uint64_t ticket=0,epoch=0;
    uintptr_t world=0,wrapper=0,raw=0,owner=0;
};
// Identity only: admission must already have proved current native ownership.
// No cached address is dereferenced by this table, including during teardown.
class HeldBodyLifetimes {
public:
    uint64_t admit(uint64_t epoch,uintptr_t world,uintptr_t wrapper,uintptr_t raw,uintptr_t owner) {
        if(!epoch||!world||!wrapper||!raw||exhausted)return 0;
        for(const auto& entry:entries)if(entry.ticket&&(entry.wrapper==wrapper||entry.raw==raw)) {
            return entry.epoch==epoch&&entry.world==world&&entry.wrapper==wrapper&&entry.raw==raw&&entry.owner==owner?entry.ticket:0;
        }
        for(auto& entry:entries)if(!entry.ticket) {
            if(sequence==UINT64_MAX){exhausted=true;return 0;}
            entry={++sequence,epoch,world,wrapper,raw,owner};return entry.ticket;
        }
        return 0;
    }
    const HeldBodyIdentity* find(uint64_t ticket)const {
        if(!ticket)return nullptr;for(const auto& entry:entries)if(entry.ticket==ticket)return &entry;return nullptr;
    }
    const HeldBodyIdentity* findWrapper(uintptr_t wrapper)const {
        if(!wrapper)return nullptr;
        for(const auto& entry:entries)if(entry.ticket&&entry.wrapper==wrapper)return &entry;
        return nullptr;
    }
    // Call only after native flag restoration has committed successfully.
    // Released live props must not permanently occupy the bounded table.
    // The predicate must retain every ticket still referenced by either hand.
    template<class Claimed>void collectReleased(Claimed&& claimed) {
        for(auto& entry:entries)if(entry.ticket&&!claimed(entry.ticket))entry={};
    }
    // Read-only visit of every live identity (R87 player-capsule exclusion).
    template<class F>void each(F&& f)const {for(const auto& entry:entries)if(entry.ticket)f(entry);}
    template<class Retire>void retireBody(uintptr_t wrapper,Retire&& retire) {
        for(auto& entry:entries)if(entry.ticket&&entry.wrapper==wrapper){const auto id=entry.ticket;entry={};retire(id);}
    }
    template<class Retire>void retireWorld(uintptr_t world,Retire&& retire) {
        for(auto& entry:entries)if(entry.ticket&&entry.world==world){const auto id=entry.ticket;entry={};retire(id);}
    }
    template<class Retire>void retireEpoch(uint64_t epoch,Retire&& retire) {
        for(auto& entry:entries)if(entry.ticket&&entry.epoch==epoch){const auto id=entry.ticket;entry={};retire(id);}
    }
private:
    // 128 committed flag owners plus one complete 128-body staged replacement.
    // A replacement must not discard old identities before restoration commits.
    HeldBodyIdentity entries[256]{};uint64_t sequence=0;bool exhausted=false;
};
}
