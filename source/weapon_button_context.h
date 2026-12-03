// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
namespace bvr {
// World weapon-secondary routing. Modal UI revokes this whole world
// stream. A native held-item identity selects a context, never permission to
// operate the weapon; the actual script must still authorize the request.
class WeaponButtonContext {
    uint64_t epoch=0,world=0,generation=0,stamp=0,pressStamp=0;
    int64_t prediction=0;EntityIdentity owner{};
    bool revolver=false,armed=false,held=false,pending=false;
    unsigned hand=2;
public:
    void clear(){*this=WeaponButtonContext{};}
    void sample(uint64_t e,uint64_t w,uint64_t g,int64_t frame,uint64_t now,
                bool eligible,bool active,bool down,bool gun,const EntityIdentity& id,unsigned side=1){
        if(!e||!w||!g||side>1||frame<=0||!eligible||!active||(gun&&id.isInvalid())){clear();return;}
        if(e!=epoch||w!=world||g!=generation||side!=hand||gun!=revolver||(gun&&id!=owner)){
            clear();epoch=e;world=w;generation=g;revolver=gun;owner=id;hand=side;
        }
        if(frame<prediction||now<stamp){clear();return;}
        if(frame==prediction)return;
        if(prediction&&now-stamp>100)armed=held=pending=false;
        prediction=frame;stamp=now;
        if(!down){armed=true;held=false;pending=false;return;}
        if(armed){armed=false;held=true;pending=true;pressStamp=now;}
    }
    bool consume(uint64_t e,uint64_t w,uint64_t g,uint64_t now,const EntityIdentity& id,unsigned side=1){
        if(e!=epoch||w!=world||g!=generation||!revolver||id!=owner)return false;
        // An owner handoff can precede the next XR sample. Retire the old
        // press immediately; the new hand must first supply a released frame.
        if(side>1||side!=hand){clear();return false;}
        const bool accepted=pending&&now>=pressStamp&&now-pressStamp<=100;
        pending=false;return accepted;
    }
    void deny(uint64_t e,const EntityIdentity& id){
        if(e==epoch&&revolver&&id==owner)armed=held=pending=false;
    }
    bool run(uint64_t e,uint64_t w,uint64_t g,uint64_t now)const{
        return e==epoch&&w==world&&g==generation&&!revolver&&prediction&&
            now>=stamp&&now-stamp<=100&&held;
    }
};
}
