// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// Fresh held intent, with independent released-first gates for run and crouch.
// A render duplicate cannot extend its lifetime. No engine pointers retained.
class HeldButtons {
    uint64_t epoch=0,world=0,generation=0,stamp=0;
    int64_t frame=0;bool armed[2]{},held[2]{};
public:
    void clear(){*this=HeldButtons{};}
    void sample(uint64_t e,uint64_t w,uint64_t g,uint64_t now,int64_t prediction,
                const bool (&active)[2],const bool (&down)[2]){
        if(!e||!w||!g||prediction<=0){clear();return;}
        if(e!=epoch||w!=world||g!=generation){clear();epoch=e;world=w;generation=g;}
        if(prediction<frame||now<stamp){clear();return;}
        if(prediction==frame)return;
        if(frame&&now-stamp>100){armed[0]=armed[1]=held[0]=held[1]=false;}
        frame=prediction;stamp=now;
        for(unsigned i=0;i<2;++i){
            if(!active[i]){armed[i]=held[i]=false;continue;}
            if(!down[i])armed[i]=true;
            held[i]=armed[i]&&down[i];
        }
    }
    bool read(uint64_t e,uint64_t w,uint64_t g,uint64_t now,unsigned index){
        if(index>=2||e!=epoch||w!=world||g!=generation||!frame||now<stamp||now-stamp>100){clear();return false;}
        return held[index];
    }
};
}
