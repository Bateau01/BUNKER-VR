// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "reference_space.h"
#include <cstdint>
namespace bvr {
// SOMA H514/H518 policy, with magnitude-preserving rigid translation.
// Value-only relation between simultaneous action poses in compensated LOCAL.
class XrGripFallback {
    uint64_t epoch=0;XrTime time=0;bool learned=false;
    XrPosef relative{{0,0,0,1},{0,0,0}};
public:
    void reset(){*this=XrGripFallback{};}
    bool sample(uint64_t generation,XrTime now,bool permitted,const XrPosef* direct,
                const XrPosef* aim,XrPosef& output){
        if(!permitted||!generation||now<=0){reset();return false;}
        if(generation!=epoch){reset();epoch=generation;}
        if(time&&now<time){reset();return false;}time=now;
        if(direct){
            if(aim){
                XrPosef candidate{};
                learned=ReferenceSpaceChanges::compose(*aim,*direct,candidate);
                const auto p=candidate.position;
                learned=learned&&p.x*p.x+p.y*p.y+p.z*p.z<=.0625f;
                if(learned)relative=candidate;
            }
            return false; // Native grip always has priority.
        }
        if(!aim||!learned)return false;
        const XrPosef identity{{0,0,0,1},{0,0,0}};XrPosef inverseAim;
        // compose(a,b) = inverse(a)*b. Applying the inverse twice yields
        // aim*relative without ever normalizing a translation vector.
        return ReferenceSpaceChanges::compose(*aim,identity,inverseAim)&&
            ReferenceSpaceChanges::compose(inverseAim,relative,output);
    }
};
}
