// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
namespace bvr {
// SOMA S26Q analogue roles. Buttons and physical hand ownership are separate.
class MovementHand {
    unsigned hand=0;bool neutral=false;int64_t frameSeen=0;
public:
    unsigned movement()const{return hand;}
    unsigned turning()const{return hand^1u;}
    bool ready()const{return !neutral;}
    bool configure(unsigned value){if(value>1)return false;if(value!=hand){hand=value;neutral=true;}return true;}
    bool admit(int64_t frame,bool left,float lx,float ly,bool right,float rx,float ry){
        const bool fresh=frame>frameSeen;if(fresh)frameSeen=frame;
        if(!neutral)return true;
        if(!fresh||!left||!right||!std::isfinite(lx)||!std::isfinite(ly)||!std::isfinite(rx)||!std::isfinite(ry)||
            lx*lx+ly*ly>.18f*.18f||rx*rx+ry*ry>.18f*.18f)return false;
        neutral=false;return true;
    }
};
}
