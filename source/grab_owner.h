// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include "entity_identity.h"
namespace bvr {
struct GrabOwnerIdentity {
    uint64_t epoch=0;
    uintptr_t world=0,owner=0;
    EntityIdentity entityID{};
};
// Semantic ownership is per entity, whereas physics ownership is per body.
// Keep it through failed physics restoration. No engine pointers are followed
// here; the caller must validate identities before each native call.
class GrabOwners {
    struct Entry {
        GrabOwnerIdentity id{};
        uint64_t generation=0,reservation=0;
        unsigned hands=0,side=0;
        bool started=false,pending=false,cleaning=false;
    } entries[2]{};
    uint64_t serial=0;
    static bool same(const GrabOwnerIdentity& a,const GrabOwnerIdentity& b) {
        return a.epoch==b.epoch&&a.world==b.world&&a.owner==b.owner&&a.entityID==b.entityID;
    }
    Entry* reserved(uint64_t token) {
        if(token)for(auto& entry:entries)if(entry.reservation==token)return &entry;
        return nullptr;
    }
public:
    bool empty()const {
        for(const auto& entry:entries)if(entry.generation)return false;
        return true;
    }
    enum class Begin {Rejected,First,AdditionalHand};
    struct Reservation {uint64_t token=0;Begin kind=Begin::Rejected;};
    struct Cleanup {GrabOwnerIdentity id{};uint64_t generation=0;};
    Reservation reserve(const GrabOwnerIdentity& id,unsigned side) {
        if(!id.epoch||!id.world||!id.owner||side>=2||serial==UINT64_MAX)return {};
        // Only one synchronous authored acquisition may be outstanding. Do
        // not let callback reentry occupy the other hand or a different owner.
        for(const auto& entry:entries)
            if(entry.reservation||entry.cleaning||(entry.hands&(1u<<side)))return {};
        Entry* free=nullptr;
        for(auto& entry:entries) {
            if(!entry.generation){if(!free)free=&entry;continue;}
            if(!same(entry.id,id)) {
                // Same address with a different entity generation cannot
                // inherit references or race the old generation's cleanup.
                if(entry.id.epoch==id.epoch&&entry.id.world==id.world&&entry.id.owner==id.owner)return {};
                continue;
            }
            if(entry.pending||!entry.started||!entry.hands)return {};
            entry.reservation=++serial;entry.side=side;
            return {entry.reservation,Begin::AdditionalHand};
        }
        if(!free)return {};
        *free={id,++serial,0,0,side,false,false};
        free->reservation=free->generation;
        return {free->reservation,Begin::First};
    }
    // Record responsibility BEFORE invoking SetIsInteractedWith. Its dirty
    // propagation can execute engine behavior and invalidate the transaction.
    bool start(uint64_t token) {
        auto* entry=reserved(token);
        if(!entry||entry->started||entry->hands)return false;
        entry->started=true;return true;
    }
    bool commit(uint64_t token) {
        auto* entry=reserved(token);
        if(!entry||!entry->started||entry->pending)return false;
        entry->hands|=1u<<entry->side;entry->reservation=0;return true;
    }
    void abort(uint64_t token) {
        auto* entry=reserved(token);if(!entry)return;
        entry->reservation=0;
        if(entry->hands)return;
        if(entry->started)entry->pending=true;
        else *entry={};
    }
    // Called only once physical flag restoration has succeeded, or the body
    // lifetime has ended. A failed restore must retain this hand's reference.
    void released(unsigned side) {
        if(side>=2)return;
        for(auto& entry:entries)if(entry.hands&(1u<<side)) {
            entry.hands&=~(1u<<side);
            if(!entry.hands&&!entry.reservation)entry.pending=true;
        }
    }
    // R88ad: no transaction in progress anywhere (reservation, pending release, cleanup) and nothing owned by
    // `side`. A settled entry owned only by the other hand (a held gun) is not an action of this hand.
    bool idleFor(unsigned side)const {
        if(side>=2)return false;
        for(const auto& entry:entries){
            if(!entry.generation)continue;
            if(entry.reservation||entry.pending||entry.cleaning||(entry.hands&(1u<<side))||!entry.started)return false;
        }
        return true;
    }
    bool owns(const GrabOwnerIdentity& id,unsigned side)const {
        if(side>=2)return false;
        for(const auto& entry:entries)
            if(entry.generation&&same(entry.id,id)&&(entry.hands&(1u<<side)))return true;
        return false;
    }
    // Drain outside physics/destruction traversal. Keep acquisition fenced
    // while restoring the interaction flag: its native setter propagates save
    // dirtiness and is not proven callback-free. Only finishCleanup retires the
    // entry, immediately BEFORE the authored leave callback.
    bool takeCleanup(Cleanup& out,uintptr_t world=0) {
        out={};
        for(const auto& entry:entries)if(entry.reservation||entry.cleaning)return false;
        for(auto& entry:entries)if(entry.generation&&entry.pending&&!entry.hands&&(!world||entry.id.world==world)) {
            out={entry.id,entry.generation};entry.cleaning=true;return true;
        }
        return false;
    }
    bool finishCleanup(uint64_t generation) {
        if(generation)for(auto& entry:entries)
            if(entry.generation==generation&&entry.cleaning){entry={};return true;}
        return false;
    }
    // If restoration cannot run yet, return responsibility to the queue.
    bool retryCleanup(uint64_t generation) {
        if(generation)for(auto& entry:entries)
            if(entry.generation==generation&&entry.cleaning){entry.cleaning=false;return true;}
        return false;
    }
    // Map departure/destruction invalidates identities without running story
    // callbacks against the next map. Generation numbers never restart.
    void retireWorld(uintptr_t world) {
        for(auto& entry:entries)if(entry.id.world==world)entry={};
    }
    void retireOwner(const GrabOwnerIdentity& id) {
        for(auto& entry:entries)if(same(entry.id,id))entry={};
    }
};
}
