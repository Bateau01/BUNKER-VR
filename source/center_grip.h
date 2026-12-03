// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include <cmath>
namespace bvr {
// One-shot continuation of a native-owned body after explicit centering.
// Callers prove live native ownership again on every sample. No pointers,
// acquisition edges, velocities or firing permission are retained here.
class CenterGrip {
public:
    bool pending()const{return body!=0;}
    void clear(){epoch=world=input=body=stamp=0;}
    void arm(uint64_t e,uint64_t w,uint64_t g,uint64_t b,const EntityIdentity& o,uint64_t now){
        clear();if(!e||!w||!g||!b||o.isInvalid())return;
        epoch=e;world=w;input=g;body=b;owner=o;stamp=now;
    }
    bool sample(uint64_t e,uint64_t w,uint64_t g,uint64_t b,const EntityIdentity& o,
                uint64_t now,bool tracked,float squeeze,float trigger){
        if(!body)return false;
        if(e!=epoch||w!=world||g!=input||b!=body||o!=owner||!tracked||now<stamp||now-stamp>100||
           !std::isfinite(squeeze)||!std::isfinite(trigger)||squeeze<.72f||squeeze>1||trigger<0||trigger>1){clear();return false;}
        stamp=now;
        if(trigger>=.28f)return false; // Keep holding; release only the trigger.
        clear();return true;
    }
private:
    uint64_t epoch=0,world=0,input=0,body=0,stamp=0;EntityIdentity owner{};
};
}
