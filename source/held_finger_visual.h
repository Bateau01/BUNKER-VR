// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace bvr {
// S26AT/DR: interpolate from the last actually displayed finger pose toward
// the current held solver result for one physics period. Never feeds back into
// collision curls, the immutable depth baseline, or the physical hand root.
class HeldFingerVisual {
    uint64_t epoch=0,body=0;int64_t start=0,last=0;float seconds=0,from[19]{};
public:
    void reset(){*this=HeldFingerVisual{};}
    bool arm(uint64_t generation,uint64_t ticket,const float (&displayed)[19],float duration){
        reset();if(!generation||!ticket)return false;
        for(float value:displayed)if(!std::isfinite(value)||value<0||value>1)return false;
        epoch=generation;body=ticket;
        seconds=std::isfinite(duration)&&duration>=.005f&&duration<=.050f?duration:1.f/60;
        std::copy(displayed,displayed+19,from);return true;
    }
    bool apply(uint64_t generation,uint64_t ticket,int64_t time,const float (&solved)[19],float (&display)[19]){
        for(float value:solved)if(!std::isfinite(value)||value<0||value>1){reset();return false;}
        std::copy(solved,solved+19,display);
        if(!epoch)return false;
        if(generation!=epoch||ticket!=body||time<=0||(last&&time<last)){reset();return false;}
        if(!start)start=time;last=time;
        const double elapsed=double(time-start)*1e-9;
        if(elapsed>=seconds){reset();return false;}
        const float t=float(elapsed/seconds);
        for(unsigned i=0;i<19;++i)display[i]=from[i]+(solved[i]-from[i])*t;
        return true;
    }
};
}
