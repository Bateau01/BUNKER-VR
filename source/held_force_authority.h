// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// One orientation/centre-force writer per body per outer physics step, even
// when the primary hand changes during that step. Tickets never recycle.
class HeldForceAuthority {
    struct Entry {uint64_t body=0,epoch=0,step=0;unsigned primary=0;};
    Entry entries[128]{};
public:
    // Capture the first claimant, even if both hands join before any force
    // step. HQ retains the existing primary's history when the second joins.
    bool claim(uint64_t body,uint64_t epoch,unsigned side,uint8_t users) {
        if(!body||!epoch||side>=2||!users||(users&~3u)||!(users&(1u<<side)))return false;
        for(auto& e:entries)if(e.body==body){
            if(e.epoch!=epoch)return false;
            if(!(users&(1u<<e.primary)))e.primary=side;
            return true;
        }
        for(auto& e:entries)if(!e.body){e={body,epoch,0,side};return true;}
        return false;
    }
    bool eligible(uint64_t body,uint64_t epoch,uint64_t step,unsigned side,uint8_t users)const {
        if(!body||!epoch||!step||side>=2||!users||(users&~3u))return false;
        unsigned primary=users&1?0:1;
        for(const auto& e:entries)if(e.body==body){
            if(users&(1u<<e.primary))primary=e.primary;
            if(e.epoch!=epoch||step<=e.step)return false;
            return side==primary;
        }
        if(side!=primary)return false;
        for(const auto& e:entries)if(!e.body)return true;
        return false;
    }
    bool commit(uint64_t body,uint64_t epoch,uint64_t step,unsigned side,uint8_t users) {
        if(!eligible(body,epoch,step,side,users))return false;
        for(auto& e:entries)if(e.body==body){e.step=step;e.primary=side;return true;}
        for(auto& e:entries)if(!e.body){e={body,epoch,step,side};return true;}
        return false;
    }
    void retire(uint64_t body){for(auto& e:entries)if(e.body==body)e={};}
    template<class Alive>void collect(Alive&& alive){for(auto& e:entries)if(e.body&&!alive(e.body))e={};}
};
}
