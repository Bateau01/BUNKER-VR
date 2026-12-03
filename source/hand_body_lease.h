// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <limits>
namespace bvr {
struct HandBodyLease {
    uint64_t id=0,epoch=0;
    uintptr_t world=0,body=0;
    bool warmed=false;
    uint64_t revision=0;
    float lastOuterStepSeconds=0;
};
// Owner-thread-only identities. No engine memory is read here. Retire before
// entering native destruction; recycled pointer values never revive a ticket.
class HandBodyLeases {
public:
    uint64_t adopt(unsigned side,uint64_t epoch,uintptr_t world,uintptr_t body) {
        if(side>=2||slots[side].id||!epoch||!world||!body||serial==std::numeric_limits<uint64_t>::max())return 0;
        for(const auto& s:slots)if(s.id&&s.body==body)return 0;
        slots[side]={++serial,epoch,world,body,false,1};return serial;
    }
    const HandBodyLease* find(uint64_t id) const {
        if(id)for(const auto& s:slots)if(s.id==id)return &s;
        return nullptr;
    }
    uint64_t at(unsigned side) const{return side<2?slots[side].id:0;}
    bool restartWarmup(uint64_t id) {
        for(auto& s:slots)if(id&&s.id==id&&s.revision!=std::numeric_limits<uint64_t>::max()) {
            ++s.revision;s.warmed=false;s.lastOuterStepSeconds=0;return true;
        }
        return false;
    }
    bool finishWarmup(const HandBodyLease& before,uint64_t epoch,float outerStepSeconds=0) {
        for(auto& s:slots)if(s.id&&s.id==before.id&&s.epoch==epoch&&
            s.epoch==before.epoch&&s.world==before.world&&s.body==before.body&&s.revision==before.revision) {
            s.warmed=true;s.lastOuterStepSeconds=outerStepSeconds;return true;
        }
        return false;
    }
    void retire(uint64_t id){for(auto& s:slots)if(id&&s.id==id)s={};}
    void retireWorld(uintptr_t world){for(auto& s:slots)if(s.world==world)s={};}
    void retireBody(uintptr_t body){for(auto& s:slots)if(s.body==body)s={};}
private:
    HandBodyLease slots[2]{};
    uint64_t serial=0;
};
class PhysicsDepthScope {
public:
    explicit PhysicsDepthScope(unsigned& depth):value(depth){++value;}
    ~PhysicsDepthScope(){--value;}
    PhysicsDepthScope(const PhysicsDepthScope&)=delete;
    PhysicsDepthScope& operator=(const PhysicsDepthScope&)=delete;
private:
    unsigned& value;
};
}
