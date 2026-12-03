// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "grab_intent.h"
namespace bvr {
// Saved inventory identity, never a saved native pointer or old input edge.
// Script owner proves current inventory/native permission before arming.
class GunRestoreGrant325 {
    uint64_t serial=0,token=0,epoch=0,world=0,start=0,stamp=0,generation=0;
    int64_t prediction=0;
    unsigned side=2,kind=2;
    EntityIdentity source{};
    int phase=0; //0 no sample,1 continuing held grip,2 released,-1 cancelled
public:
    void clear(){token=epoch=world=start=stamp=generation=0;prediction=0;side=kind=2;source={};phase=0;}
    uint64_t arm(uint64_t e,uint64_t w,unsigned s,unsigned k,const EntityIdentity& id,uint64_t now){
        if(token&&(epoch!=e||world!=w))clear();
        if(token||serial==UINT64_MAX||!e||!w||s>1||k>1||id.isInvalid())return 0;
        token=++serial;epoch=e;world=w;side=s;kind=k;source=id;start=now;return token;
    }
    int status(uint64_t t,uint64_t e,uint64_t w,uint64_t now)const{
        if(!token||t!=token||e!=epoch||w!=world||now<start||now-start>1500)return -1;
        if(phase==1&&(now<stamp||now-stamp>100))return -1;
        return phase;
    }
    void sample(uint64_t e,uint64_t w,unsigned s,uint64_t g,int64_t frame,uint64_t now,bool valid,float squeeze){
        if(!token||s!=side)return;
        if(e!=epoch||w!=world||now<start||now-start>1500){phase=-1;return;}
        if(phase==2||phase<0)return;
        if(!valid||!g||frame<=0||!std::isfinite(squeeze)||squeeze<0||squeeze>1){if(phase==1)phase=-1;return;}
        if(generation&&(generation!=g||frame<prediction||now<stamp)){phase=-1;return;}
        if(frame==prediction)return;
        if(phase==1&&now-stamp>100){phase=-1;return;}
        generation=g;prediction=frame;stamp=now;phase=squeeze<.28f?2:1;
    }
    bool continuing(uint64_t e,uint64_t w,unsigned s,uint64_t g,uint64_t now)const{
        return s==side&&g==generation&&status(token,e,w,now)==1;
    }
    bool matches(uint64_t t,uint64_t e,uint64_t w,unsigned s,unsigned k,const EntityIdentity& id,uint64_t now)const{
        return s==side&&k==kind&&source==id&&status(t,e,w,now)==1;
    }
    void finish(uint64_t t){if(token&&t==token)clear();}
    // R37 debug 2a item 3: an armed, live restore for this hand (no released/cancelled sample yet).
    bool armedFor(uint64_t e,uint64_t w,unsigned s,uint64_t now)const{
        return token&&s==side&&e==epoch&&w==world&&now>=start&&now-start<=1500&&phase!=2&&phase>=0;
    }
};
}
