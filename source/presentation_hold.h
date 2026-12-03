// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_buttons.h"
namespace bvr {
// Script readiness and XR input have independent freshness. Neither a held
// button at readiness nor a missed script update may become a delayed skip.
class PresentationHold {
    HeldButtons buttons;
    uint64_t epoch=0,world=0,permissionStamp=0;
    bool eligible=false;
public:
    void clear(){*this=PresentationHold{};}
    bool permission(uint64_t e,uint64_t w,bool ready,uint64_t now,uint64_t generation){
        if(!e||!w){clear();return false;}
        if(e!=epoch||w!=world||ready!=eligible||now<permissionStamp||now-permissionStamp>100){
            buttons.clear();epoch=e;world=w;eligible=ready;
        }
        permissionStamp=now;
        return eligible&&(buttons.read(e,w,generation,now,0)||buttons.read(e,w,generation,now,1));
    }
    void sample(uint64_t e,uint64_t w,uint64_t generation,uint64_t now,int64_t frame,
                const bool (&active)[2],const bool (&down)[2]){
        if(!eligible||e!=epoch||w!=world||now<permissionStamp||now-permissionStamp>100){buttons.clear();return;}
        buttons.sample(e,w,generation,now,frame,active,down);
    }
};
}
