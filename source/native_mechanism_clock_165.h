// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_ammo_leases.h"
namespace bvr {
// Completed OUTER world updates, not rendered frames or a hand's lifetime.
// Addresses are value comparison keys only. Native domain retirement removes
// a slot before world replacement/destruction; read never dereferences them.
class NativeMechanismClock165 {
    struct Slot{ammo::WorldKey key{};uint64_t step=0,stamp=0;float dt=0;};
    Slot slots_[8]{};
public:
    bool complete(const ammo::WorldKey& key,float dt,uint64_t now){
        if(!key.valid()||!std::isfinite(dt)||dt<=0||dt>.1f||!now)return false;
        Slot* free=nullptr;
        for(auto& slot:slots_){
            if(slot.key==key){
                if(slot.step==UINT64_MAX||now<slot.stamp)return false;
                ++slot.step;slot.dt=dt;slot.stamp=now;return true;
            }
            if(!slot.key.valid()&&!free)free=&slot;
        }
        if(!free)return false;
        *free={key,1,now,dt};return true;
    }
    bool read(const ammo::WorldKey& key,uint64_t now,uint64_t& step,float& dt) const{
        step=0;dt=0;if(!key.valid())return false;
        for(const auto& slot:slots_)if(slot.key==key){
            if(!slot.step||now<slot.stamp||now-slot.stamp>100)return false;
            step=slot.step;dt=slot.dt;return true;
        }
        return false;
    }
    void retire(uintptr_t world){for(auto& slot:slots_)if(slot.key.physics==world)slot={};}
};
}
