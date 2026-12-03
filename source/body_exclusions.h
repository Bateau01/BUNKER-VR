// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstddef>
namespace bvr {
// Borrowed identities, never dereferenced. Publish only a complete script-owned
// body set; destruction retires identities before native memory can be reused.
class BodyExclusions {
public:
    bool begin(uint64_t epoch,uintptr_t world,size_t count) {
        clear();if(!epoch||!world||count>64)return false;
        generation=epoch;owner=world;expected=count;building=true;return true;
    }
    bool add(uint64_t epoch,uintptr_t world,uintptr_t body) {
        if(!building||generation!=epoch||owner!=world||!body||used>=expected){clear();return false;}
        for(size_t i=0;i<used;++i)if(bodies[i]==body){clear();return false;}
        bodies[used++]=body;return true;
    }
    bool commit(uint64_t epoch) {
        if(!building||generation!=epoch||used!=expected){clear();return false;}
        building=false;published=true;return true;
    }
    bool ready(uint64_t epoch,uintptr_t world)const{return published&&generation==epoch&&owner==world;}
    bool contains(uintptr_t body)const {
        if(!published||!body)return false;
        for(size_t i=0;i<used;++i)if(bodies[i]==body)return true;
        return false;
    }
    void retireBody(uintptr_t body){for(size_t i=0;i<used;++i)if(bodies[i]==body)bodies[i]=0;}
    void retireWorld(uintptr_t world){if(owner==world)clear();}
    void clear(){generation=0;owner=0;used=expected=0;building=published=false;}
private:
    uintptr_t bodies[64]{};uint64_t generation=0;uintptr_t owner=0;
    size_t used=0,expected=0;bool building=false,published=false;
};
}
