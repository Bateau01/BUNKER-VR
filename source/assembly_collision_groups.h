// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <cstdint>
#include <cstddef>
namespace bvr {
// One owner-thread writer outside simulation; Newton workers read opaque
// identities only. Each published group is a complete joint-controlled gun.
class AssemblyCollisionGroups {
    struct Group {
        std::atomic<uint64_t> generation{0};
        std::atomic<uintptr_t> members[9]{};
    } groups[8];
    uint64_t serial=0;
    std::atomic<unsigned> active{0};
public:
    bool publish(unsigned slot,const uintptr_t* members,unsigned count){
        if(slot>=8||!members||(count!=6&&count!=9)||serial==UINT64_MAX||groups[slot].generation.load())return false;
        for(unsigned i=0;i<count;++i){
            if(!members[i])return false;
            for(unsigned j=0;j<i;++j)if(members[i]==members[j])return false;
            for(unsigned g=0;g<8;++g)if(groups[g].generation.load())
                for(const auto& member:groups[g].members)if(member.load()==members[i])return false;
        }
        auto& group=groups[slot];
        for(unsigned i=0;i<9;++i)group.members[i].store(i<count?members[i]:0);
        group.generation.store(++serial,std::memory_order_release);
        active.fetch_add(1,std::memory_order_release);return true;
    }
    void retire(unsigned slot){
        if(slot>=8)return;
        if(groups[slot].generation.exchange(0,std::memory_order_acq_rel)){
            active.fetch_sub(1,std::memory_order_release);
            for(auto& member:groups[slot].members)member.store(0);
        }
    }
    // R33: any published gun part (loose ammunition keeps contact with guns).
    bool member(uintptr_t a)const{
        if(!a||!active.load(std::memory_order_acquire))return false;
        for(const auto& group:groups){
            if(!group.generation.load(std::memory_order_acquire))continue;
            for(const auto& m:group.members)if(m.load()==a)return true;
        }
        return false;
    }
    bool same(uintptr_t a,uintptr_t b)const{
        if(!a||!b||a==b||!active.load(std::memory_order_acquire))return false;
        for(const auto& group:groups){
            const auto generation=group.generation.load(std::memory_order_acquire);
            if(!generation)continue;
            bool foundA=false,foundB=false;
            for(const auto& member:group.members){const auto value=member.load();foundA|=value==a;foundB|=value==b;}
            if(foundA&&foundB&&generation==group.generation.load(std::memory_order_acquire))return true;
        }
        return false;
    }
};
}
