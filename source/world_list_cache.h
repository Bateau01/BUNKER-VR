// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R21 performance (user report: CPU frametime spikes over 20 ms): membership of
// an identity in an HPL physics-world std::list (bodies +0x20, shapes +0x10,
// joints +0x50) was a full node walk per query. Holding the 9-part shotgun cost
// ~5,000 walks and 40-58 ms per frame (p21c, perf category worldContains).
//
// Exactness. HPL appends with std::list push_back (Bunker 14072f040: the new
// node is linked before the sentinel, size at +8 incremented) and removes by
// erase. The signature catches individual appends/removals between lookups.
// The epoch is essential: a sequence of edits with node reuse can restore
// the same size and endpoints. The owner invalidates on physics steps and
// body/world destruction. Store identities only, never dereference them here.
//
// Threading: only the owner thread (the world-update thread, adopt()) uses
// snapshots; any other thread (Newton workers, the loading thread) walks the
// list as before.
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <windows.h>
namespace bvr {
class WorldListCache {
public:
    static constexpr uint64_t kMaxCount=65536;
    static constexpr uint64_t kSmall=32;   // short lists: walking is cheaper
    void invalidate(){epoch_.fetch_add(1,std::memory_order_acq_rel);}
    // The game's world-update thread (set from the physics-step hook). Until
    // then, and on every other thread, queries walk the list.
    void adopt(DWORD thread){DWORD expected=0;owner_.compare_exchange_strong(expected,thread,std::memory_order_acq_rel);}
    // Same contract as the original walk: false for null identity, an absent
    // or oversized list, or an inconsistent walk.
    bool contains(const void* world,size_t offset,uintptr_t identity) {
        if(!identity||!world)return false;
        const auto* base=static_cast<const unsigned char*>(world)+offset;
        void* head=*reinterpret_cast<void* const*>(base);
        const uint64_t count=*reinterpret_cast<const uint64_t*>(base+8);
        if(count>kMaxCount||!head)return false;
        const DWORD owner=owner_.load(std::memory_order_acquire);
        if(!owner||owner!=GetCurrentThreadId())return walk(head,count,identity);
        if(count<kSmall)return walk(head,count,identity);
        void* first=next(head);void* last=prev(head);
        const uint64_t epoch=epoch_.load(std::memory_order_acquire);
        Slot* slot=find(world,offset);
        if(slot&&slot->epoch==epoch&&slot->count==count&&slot->first==first&&slot->last==last&&
           last&&last!=head&&value(last)==slot->lastValue){
            ++hits_;return slot->contains(identity);
        }
        ++rebuilds_;
        if(!slot)slot=claim(world,offset);
        slot->world=nullptr;
        try{slot->prepare(static_cast<size_t>(count));}catch(...){return walk(head,count,identity);}
        bool found=false;
        void* node=first;
        for(uint64_t i=0;i<count;++i){
            if(!node||node==head)return found;   // inconsistent: never cached
            const auto v=value(node);
            if(v==identity)found=true;
            slot->insert(static_cast<size_t>(i),v);
            node=next(node);
        }
        if(node!=head)return found; // An inconsistent walk must never be published.
        slot->world=world;slot->offset=offset;slot->epoch=epoch;slot->count=count;
        slot->first=first;slot->last=last;slot->lastValue=last&&last!=head?value(last):0;
        return found;
    }
    uint64_t hits()const{return hits_;}
    uint64_t rebuilds()const{return rebuilds_;}
private:
    struct Slot {
        const void* world=nullptr;
        size_t offset=0;
        uint64_t epoch=0,count=0;
        void* first=nullptr;
        void* last=nullptr;
        uintptr_t lastValue=0;
        uint64_t used=0;
        struct Entry {uintptr_t identity;uint32_t next;};
        // One-based links leave zero as the end of a bucket, even for a null
        // identity in the native list. No engine node is retained by the index.
        std::vector<uint32_t> buckets;
        std::vector<Entry> entries;
        unsigned shift=0;
        void prepare(size_t count){
            size_t size=1;
            shift=64;
            while(size<count){size*=2;--shift;}
            buckets.assign(size,0);
            entries.resize(count);
        }
        size_t bucket(uintptr_t id)const{
            return static_cast<size_t>((uint64_t(id)*0x9e3779b97f4a7c15ull)>>shift);
        }
        void insert(size_t i,uintptr_t id){
            auto& head=buckets[bucket(id)];
            entries[i]={id,head};
            head=static_cast<uint32_t>(i+1);
        }
        bool contains(uintptr_t id)const{
            for(uint32_t link=buckets[bucket(id)];link;link=entries[link-1].next)
                if(entries[link-1].identity==id)return true;
            return false;
        }
    };
    static void* next(void* node){return *reinterpret_cast<void**>(node);}
    static void* prev(void* node){return *reinterpret_cast<void**>(static_cast<unsigned char*>(node)+8);}
    static uintptr_t value(void* node){return *reinterpret_cast<uintptr_t*>(static_cast<unsigned char*>(node)+16);}
    static bool walk(void* head,uint64_t count,uintptr_t identity){
        void* node=next(head);
        for(uint64_t i=0;i<count;++i){
            if(!node||node==head)return false;
            if(value(node)==identity)return true;
            node=next(node);
        }
        return false;
    }
    Slot* find(const void* world,size_t offset){
        for(auto& s:slots_)if(s.world==world&&s.offset==offset){s.used=++clock_;return &s;}
        return nullptr;
    }
    Slot* claim(const void* world,size_t offset){
        Slot* oldest=&slots_[0];
        for(auto& s:slots_){if(!s.world){oldest=&s;break;}if(s.used<oldest->used)oldest=&s;}
        oldest->world=nullptr;oldest->offset=offset;oldest->used=++clock_;(void)world;return oldest;
    }
    Slot slots_[8];
    std::atomic<uint64_t> epoch_{1};
    std::atomic<DWORD> owner_{0};
    uint64_t clock_=0,hits_=0,rebuilds_=0;
};
}
