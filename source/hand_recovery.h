// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace bvr {
// SOMA1.1.1 JB policy, values only. A request is NOT clearance or permission
// to move a body. Host must revalidate ownership and the complete corridor.
class HandRecoveryWatch {
public:
    bool sample(uint64_t ticket,uint64_t revision,uint64_t input,uint64_t step,uint64_t now,
                float dt,bool eligible,Vec3 root,Vec3 target){
        if(!eligible||!ticket||!revision||!input||!step||!std::isfinite(dt)||dt<=0||dt>.05f||
           !finite(root)||!finite(target)){reset();return false;}
        const auto distance=[](Vec3 a,Vec3 b){const Vec3 d{a.x-b.x,a.y-b.y,a.z-b.z};return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);};
        const float lag=distance(root,target);
        if(!std::isfinite(lag)||lag>=2){reset();return false;}
        if(owner!=ticket||shape!=revision||generation!=input||step!=lastStep+1||now<lastTime||now-lastTime>100){
            reset();owner=ticket;shape=revision;generation=input;lastStep=step;lastTime=now;previous=root;requested=target;return false;
        }
        const float travel=distance(root,previous)/(dt*60.f),effort=distance(target,requested);
        previous=root;requested=target;lastStep=step;lastTime=now;
        if(cooldown>0){cooldown=std::max(0.f,cooldown-dt);stalled=attempt=0;return false;}
        if(lag<.20f||travel>.004f||!std::isfinite(effort)||effort>=1){stalled=attempt=0;return false;}
        stalled+=dt;attempt+=effort;
        if(stalled<.80f||attempt<.05f)return false;
        stalled=attempt=0;cooldown=2.f;return true;
    }
    void reset(){*this=HandRecoveryWatch{};}
private:
    uint64_t owner=0,shape=0,generation=0,lastStep=0,lastTime=0;
    Vec3 previous{},requested{};float stalled=0,attempt=0,cooldown=0;
};
}
