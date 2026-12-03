// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <cstdint>
namespace bvr {
// R87 (user report on 1783: "opening drawers sometimes collides with Henri's
// body collision, or doors"; holsters and movement shifted with the capsule).
// Alyx-like: what a hand holds, and what it just let go of, neither blocks nor
// pushes the PLAYER's character capsule. NPC/Beast character bodies keep
// colliding with the same bodies; native CollideCharacter flags are untouched
// outside the player's own synchronous character queries.
//
// Borrowed body identities only (never dereferenced here). One owner-thread
// writer (the HPL world-update thread); Newton workers call contains() only.
// Destruction must retire an identity before native memory can be reused.
// Mechanism: drawer, lever, wheel (its cabinet/frame stays solid). Leaf: retired
// for doors by the user decision of 2026-11-26 (doors stay solid; see
// SoftDoorLeaves); the kind and its 750 ms cap remain for any future leaf-like
// use. Prop: held, released or hand-spawned items.
enum class CapsuleExclusionKind : uint8_t {Mechanism=1,Prop=2,Leaf=3};
enum class CapsuleExclusionEvent : uint8_t {None,Added,Quarantined,Cleared,CapReleased,Resting,Regripped,Solid};
class PlayerCapsuleExclusions {
public:
    static constexpr unsigned capacity=32;
    // Quarantine: a released body stays excluded until the capsule has been
    // clear of it for clearSteps consecutive evaluations. Past capMs a body that
    // still overlaps (prop or mechanism) is reported resting and stays excluded
    // until the capsule leaves it; it never pushes the player.
    // R87e (S3): the clear test is time based so 60 and 120 Hz agree: at least
    // clearSteps consecutive clear evaluations spanning clearMs (Alyx restores its
    // ghost group after five clear ticks, ~83 ms at its 60 Hz server tick).
    static constexpr unsigned clearSteps=2;
    static constexpr uint64_t clearMs=80;
    static constexpr uint64_t capMs=3000;
    // A released door/slide leaf becomes solid again after leafCapMs even if it
    // still overlaps the capsule: native push-out then resolves it (C1).
    static constexpr uint64_t leafCapMs=750;
    void begin(){++serial;if(!serial)++serial;}
    // A body held by `side` this update. Returns Added for a new identity.
    CapsuleExclusionEvent hold(uintptr_t world,uintptr_t body,CapsuleExclusionKind kind,unsigned side){
        if(!world||!body||side>1)return CapsuleExclusionEvent::None;
        Entry* free=nullptr;
        for(auto& e:entries){
            const auto id=e.body.load(std::memory_order_relaxed);
            if(id==body&&e.world==world){
                const bool regrip=e.releasedAt!=0;
                e.users|=uint8_t(1u<<side);e.seen=serial;e.releasedAt=0;e.clear=0;e.clearSince=0;e.resting=false;
                if(kind!=CapsuleExclusionKind::Prop)e.kind=kind;
                return regrip?CapsuleExclusionEvent::Regripped:CapsuleExclusionEvent::None;
            }
            if(!id&&!free)free=&e;
        }
        if(!free)return CapsuleExclusionEvent::None;   // bounded: native collision stays
        free->world=world;free->kind=kind;free->users=uint8_t(1u<<side);free->seen=serial;
        free->releasedAt=0;free->clear=0;free->resting=false;
        free->body.store(body,std::memory_order_release);
        active_.fetch_add(1,std::memory_order_release);
        return CapsuleExclusionEvent::Added;
    }
    // R87d: a body spawned at a releasing hand (dropped or thrown pickup) starts
    // in quarantine at once, as if it had just been let go. It is released by
    // the same clear test, so one that lands away from the player leaves after
    // clearSteps clear evaluations; a later grip makes it an ordinary hold.
    bool releaseSpawned(uintptr_t world,uintptr_t body,uint64_t now){
        if(!world||!body)return false;
        if(!now)now=1;
        Entry* free=nullptr;
        for(auto& e:entries){
            const auto id=e.body.load(std::memory_order_relaxed);
            if(id==body&&e.world==world){if(!e.releasedAt){e.releasedAt=now;e.clear=0;e.clearSince=0;e.users=0;e.seen=0;}return true;}
            if(!id&&!free)free=&e;
        }
        if(!free)return false;
        free->world=world;free->kind=CapsuleExclusionKind::Prop;free->users=0;free->seen=0;
        free->releasedAt=now;free->clear=0;free->resting=false;
        free->body.store(body,std::memory_order_release);
        active_.fetch_add(1,std::memory_order_release);
        return true;
    }
    // Bodies not held this update start (or continue) quarantine.
    void end(uint64_t now){
        if(!now)now=1;
        for(auto& e:entries){
            if(!e.body.load(std::memory_order_relaxed)||e.seen==serial)continue;
            e.users=0;if(!e.releasedAt){e.releasedAt=now;e.clear=0;e.clearSince=0;}
        }
    }
    // overlaps(body) must report whether the player's capsule currently
    // touches the body (true when unknown). report(body,event) is optional.
    template<class Overlaps,class Report>void evaluate(uint64_t now,Overlaps&& overlaps,Report&& report){
        evaluate(now,overlaps,report,[](uintptr_t){return false;});
    }
    // R88 (user on 1817: "Drawers still moved Henri"; decision: handled only, and once released it stays
    // non-collidable with Henri until he has moved away): a released mechanism (drawer, lever, wheel,
    // panel or cabinet leaf) that is still MOVING is not cleared: a coasting drawer released clear of
    // Henri used to become solid after 80 ms and then slide into him (log: cleared, then "pushed by a
    // dynamic body ... first=<that drawer>"). It clears once it is at rest and the capsule is clear.
    template<class Overlaps,class Report,class Moving>void evaluate(uint64_t now,Overlaps&& overlaps,Report&& report,Moving&& moving){
        for(auto& e:entries){
            const auto id=e.body.load(std::memory_order_relaxed);
            if(!id||!e.releasedAt)continue;
            if(!overlaps(id)&&!(e.kind==CapsuleExclusionKind::Mechanism&&moving(id))){
                if(!e.clearSince)e.clearSince=now?now:1;
                if(++e.clear>=clearSteps&&now>=e.clearSince&&now-e.clearSince>=clearMs){report(id,CapsuleExclusionEvent::Cleared);retire(e);}
                continue;
            }
            e.clear=0;e.clearSince=0;
            if(e.kind==CapsuleExclusionKind::Leaf&&now>=e.releasedAt&&now-e.releasedAt>=leafCapMs){
                report(id,CapsuleExclusionEvent::Solid);retire(e);continue;
            }
            // R87c user decision 2026-11-26 ("Handled items only", hard requirement: a
            // handled body never displaces the player): past the cap a prop rests like a
            // mechanism, excluded until the capsule is clear of it (reported once).
            if(now>=e.releasedAt&&now-e.releasedAt>=capMs&&!e.resting){e.resting=true;report(id,CapsuleExclusionEvent::Resting);}
        }
    }
    bool quarantining()const{
        for(const auto& e:entries)if(e.body.load(std::memory_order_relaxed)&&e.releasedAt)return true;
        return false;
    }
    // Worker-safe: identity comparison only.
    bool active()const{return active_.load(std::memory_order_acquire)!=0;}
    bool contains(uintptr_t body)const{
        if(!body||!active())return false;
        for(const auto& e:entries)if(e.body.load(std::memory_order_acquire)==body)return true;
        return false;
    }
    template<class F>void each(uintptr_t world,F&& f)const{
        for(const auto& e:entries){const auto id=e.body.load(std::memory_order_relaxed);if(id&&e.world==world)f(id);}
    }
    unsigned count()const{return active_.load(std::memory_order_acquire);}
    void retireBody(uintptr_t body){for(auto& e:entries)if(body&&e.body.load(std::memory_order_relaxed)==body)retire(e);}
    bool full()const{return count()>=capacity;}
    // R87e: when the set is full, free one quarantined (released or spawned)
    // entry: first one far(id) reports clearly away from the capsule, else the
    // oldest release. Held bodies and operated mechanisms are never evicted, so a
    // new hold is never refused because of stale drops.
    template<class Far>bool makeRoom(Far&& far){
        if(!full())return true;
        Entry* oldest=nullptr;
        for(auto& e:entries){
            const auto id=e.body.load(std::memory_order_relaxed);
            if(!id||!e.releasedAt)continue;
            if(far(id)){retire(e);return true;}
            if(!oldest||e.releasedAt<oldest->releasedAt)oldest=&e;
        }
        if(oldest){retire(*oldest);return true;}
        return false;
    }
    // R87e (C1): a leaf that is closed, locked or blocked is solid at once.
    bool makeSolid(uintptr_t body){
        for(auto& e:entries)if(body&&e.body.load(std::memory_order_relaxed)==body){retire(e);return true;}
        return false;
    }
    void retireWorld(uintptr_t world){for(auto& e:entries)if(e.body.load(std::memory_order_relaxed)&&e.world==world)retire(e);}
    void clear(){for(auto& e:entries)if(e.body.load(std::memory_order_relaxed))retire(e);}
private:
    struct Entry {
        std::atomic<uintptr_t> body{0};
        uintptr_t world=0;uint64_t seen=0,releasedAt=0,clearSince=0;unsigned clear=0;
        uint8_t users=0;CapsuleExclusionKind kind=CapsuleExclusionKind::Prop;bool resting=false;
    } entries[capacity];
    std::atomic<unsigned> active_{0};
    uint64_t serial=0;
    void retire(Entry& e){
        if(e.body.exchange(0,std::memory_order_acq_rel))active_.fetch_sub(1,std::memory_order_release);
        e.world=0;e.seen=e.releasedAt=e.clearSince=0;e.clear=0;e.users=0;e.resting=false;
    }
};
// User decision 2026-11-26 (Alyx behaviour): an operated swing or slide door
// leaf is NOT excluded from the player's capsule. It stays native-solid (the
// Newton pair with the player's mass-0 character body is kept, so the leaf
// stops at Henri), but the player's own push-out ignores that leaf's shallow
// contact (deepest point <= maxDepth), so a hand-driven leaf resting against
// him cannot creep him away. A deeper overlap is resolved natively, so the
// player can never end inside or beyond a leaf. Operable open leaves only
// (script verdict 2); a closed, locked or blocked leaf is fully native.
// A leaf stays soft for lingerMs after its last grip or shallow contact
// (coasting after release). Owner thread: set/drop/retire/clear. Any thread
// (HPL character jobs): shallowContact. Identities are never dereferenced.
class SoftDoorLeaves {
public:
    static constexpr unsigned capacity=4;
    static constexpr float maxDepth=.02f;
    static constexpr uint64_t lingerMs=750;
    void set(uintptr_t body,uint64_t now){
        if(!body)return;
        Slot* slot=nullptr;
        for(auto& s:slots)if(s.body.load(std::memory_order_relaxed)==body){slot=&s;break;}
        if(!slot)for(auto& s:slots)if(!live(s,now)){slot=&s;break;}
        if(!slot){slot=&slots[0];for(auto& s:slots)if(s.until.load(std::memory_order_relaxed)<slot->until.load(std::memory_order_relaxed))slot=&s;}
        slot->until.store(now+lingerMs,std::memory_order_relaxed);
        slot->body.store(body,std::memory_order_release);
    }
    // The leaf became closed, locked or blocked: fully native at once.
    bool drop(uintptr_t body){
        bool dropped=false;
        for(auto& s:slots)if(body&&s.body.load(std::memory_order_relaxed)==body){s.body.store(0,std::memory_order_release);dropped=true;}
        return dropped;
    }
    void retire(uintptr_t body){drop(body);}
    void clear(){for(auto& s:slots)s.body.store(0,std::memory_order_release);}
    bool contains(uintptr_t body,uint64_t now)const{
        for(auto& s:slots)if(body&&s.body.load(std::memory_order_acquire)==body&&live(s,now))return true;
        return false;
    }
    // True when `body` is a live soft leaf and its deepest contact with the
    // capsule is shallow: the caller drops it from the push-out. Refreshes the
    // linger while the leaf keeps touching shallowly.
    bool shallowContact(uintptr_t body,float deepest,uint64_t now){
        if(!body||!(deepest<=maxDepth))return false;
        for(auto& s:slots)if(s.body.load(std::memory_order_acquire)==body&&live(s,now)){
            s.until.store(now+lingerMs,std::memory_order_relaxed);return true;
        }
        return false;
    }
private:
    struct Slot {std::atomic<uintptr_t> body{0};std::atomic<uint64_t> until{0};} slots[capacity];
    static bool live(const Slot& s,uint64_t now){
        return s.body.load(std::memory_order_relaxed)&&now<=s.until.load(std::memory_order_relaxed);
    }
};
}
