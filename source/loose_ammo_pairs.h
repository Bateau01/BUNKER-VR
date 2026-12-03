// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R33 (user decision 2026-11-15, "Ignore heavy props"): loose live rounds and
// shells (VR-only ammunition bodies, 12 mm compounds of .012 kg) no longer
// collide with free movable props. Evidence (R29-failure-map "Batch R33"):
// a 4 kg chair leg landing on a resting round made Newton's contact solver
// eject it through the floor (14.6 m/s, y -267.77; 1373 r32r lost a round the
// same way). The same happened at .05 kg, so the round's size, not its mass,
// is the cause, and no tuning of the round fixes it.
//
// Kept: the static world and static props (mass 0: floors, tables, shelves),
// both VR hands and every gun part (pickup, pinch, chamber and port loading),
// jointed bodies (doors, drawers, levers, ragdolls: a drawer bottom still
// holds a round), other loose rounds, and every native filter (HPL's own
// overlap test still runs for every pair this does not reject).
#include <atomic>
#include <cstdint>
namespace bvr {
// One owner-thread writer outside the Newton step; Newton workers read opaque
// identities only (never dereferenced through this list).
class LooseAmmoBodies {
public:
    static constexpr unsigned capacity=128;
private:
    std::atomic<uintptr_t> world_{0};
    std::atomic<uintptr_t> bodies_[capacity]{};
    std::atomic<unsigned> count_{0};
    // R37 debug 2d (row 19): the ammunition kind of each entry (0 revolver round, 1 shotgun shell,
    // 2 unknown), owner thread only (the floor pick places Henri's authored pinch per kind).
    unsigned char kinds_[capacity]{};
    unsigned overflow_=0;
public:
    // Replaces the list. Entries beyond capacity are not filtered (reported).
    void publish(uintptr_t world,const uintptr_t* bodies,unsigned count,const unsigned char* kinds=nullptr){
        const unsigned n=count<capacity?count:capacity;
        overflow_=count>capacity?count-capacity:0;
        count_.store(0,std::memory_order_release);
        for(unsigned i=0;i<capacity;++i)kinds_[i]=i<n&&kinds?kinds[i]:2;
        for(unsigned i=0;i<capacity;++i)bodies_[i].store(i<n&&bodies?bodies[i]:0,std::memory_order_relaxed);
        world_.store(n?world:0,std::memory_order_relaxed);
        count_.store(n,std::memory_order_release);
    }
    void clear(){publish(0,nullptr,0);}
    // A destroyed body leaves the list at once (its address may be reused).
    void forget(uintptr_t body){
        if(!body)return;
        const unsigned n=count_.load(std::memory_order_acquire);
        for(unsigned i=0;i<n;++i)if(bodies_[i].load(std::memory_order_relaxed)==body)bodies_[i].store(0,std::memory_order_relaxed);
    }
    void forgetWorld(uintptr_t world){if(world&&world_.load(std::memory_order_relaxed)==world)clear();}
    bool active()const{return count_.load(std::memory_order_acquire)!=0;}
    bool contains(uintptr_t body)const{
        if(!body)return false;
        const unsigned n=count_.load(std::memory_order_acquire);
        for(unsigned i=0;i<n;++i)if(bodies_[i].load(std::memory_order_relaxed)==body)return true;
        return false;
    }
    uintptr_t world()const{return world_.load(std::memory_order_relaxed);}
    // Owner-thread enumeration (R37 2c floor pickup): opaque identities, 0 for a forgotten slot.
    unsigned size()const{return count_.load(std::memory_order_acquire);}
    uintptr_t at(unsigned i)const{return i<capacity?bodies_[i].load(std::memory_order_relaxed):0;}
    unsigned kindAt(unsigned i)const{return i<capacity?kinds_[i]:2u;}
    unsigned overflow()const{return overflow_;}
};
// The pair rule. False = skip the pair (no contact). Exactly one side loose
// ammunition, the other a free dynamic body (mass > 0, no bilateral joint)
// that is not a VR hand or gun part.
inline bool looseAmmoPairAllowed(bool looseA,bool looseB,bool freeDynamicA,bool freeDynamicB,bool exemptA,bool exemptB){
    if(looseA==looseB)return true;
    return looseA?(!freeDynamicB||exemptB):(!freeDynamicA||exemptA);
}
}
