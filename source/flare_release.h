// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "throwable_release.h"
namespace bvr {
struct FlareReleaseInput {uint64_t frame=0;bool valid=false,motion=false,eligible=false;float squeeze=0;};
struct FlareReleaseEvent {uint64_t frame=0;unsigned side=0;};
// Physical ownership is supplied by the native lifetime adapter, never inferred
// from proximity. Releasing one hand while its peer holds cannot throw an item.
class FlareRelease {
    struct Entry {bool used=false;EntityIdentity owner{};unsigned mask=0;uint64_t stamp=0;
        bool seeded[2]{};ThrowableRelease gestures[2];};
    Entry entries_[2]{};uint64_t epoch_=0,generation_=0;
    Entry* entry(uint64_t epoch,uint64_t generation,EntityIdentity owner,unsigned mask,uint64_t now) {
        if(!epoch||!generation)return nullptr;
        if(epoch!=epoch_||generation!=generation_){clear();epoch_=epoch;generation_=generation;}
        // Destroyed entities stop calling the observer. Retire their opaque
        // identity without probing an old engine pointer. A live record also
        // requires the same 100ms continuity as its controller release edge.
        for(auto& e:entries_)if(e.used&&(now<e.stamp||now-e.stamp>100))e={};
        for(auto& e:entries_)if(e.used&&e.owner==owner)return &e;
        if(!mask)return nullptr;
        Entry* candidate=nullptr;
        for(auto& e:entries_)if(!e.used){candidate=&e;break;}
        if(!candidate)for(auto& e:entries_)if(!e.mask&&(!candidate||e.stamp<candidate->stamp))candidate=&e;
        if(!candidate)return nullptr;
        *candidate={};candidate->used=true;candidate->owner=owner;candidate->stamp=now;return candidate;
    }
public:
    void clear(){for(auto& e:entries_)e={};epoch_=generation_=0;}
    bool adopt(uint64_t epoch,uint64_t generation,EntityIdentity owner,unsigned side,uint64_t frame,uint64_t now) {
        if(side>=2||!frame)return false;
        auto* e=entry(epoch,generation,owner,1u<<side,now);if(!e)return false;
        e->mask|=1u<<side;e->seeded[side]=e->gestures[side].adoptHeld(epoch,owner,frame,now);
        return e->seeded[side];
    }
    FlareReleaseEvent sample(uint64_t epoch,uint64_t generation,EntityIdentity owner,unsigned mask,
        uint64_t now,const FlareReleaseInput (&input)[2]) {
        if(mask>3)return {};
        auto* e=entry(epoch,generation,owner,mask,now);if(!e)return {};
        FlareReleaseEvent result;
        for(unsigned side=0;side<2;++side) {
            const auto& in=input[side];const unsigned bit=1u<<side;
            if(!in.valid||!in.motion||!in.eligible) {e->gestures[side].cancel();e->seeded[side]=false;continue;}
            if((mask&bit)&&(!e->seeded[side]||!(e->mask&bit)))
                e->seeded[side]=e->gestures[side].adoptHeld(epoch,owner,in.frame,now);
            if(!e->seeded[side])continue;
            const auto event=e->gestures[side].sample(epoch,owner,in.frame,now,true,mask==0,true,in.squeeze);
            // Simultaneous release chooses the right hand, the inventory
            // ignition's primary owner. A completed left handoff selects left.
            if(event)result={event,side};
        }
        e->mask=mask;e->stamp=now;
        if(result.frame)*e={};
        return result;
    }
};
}
