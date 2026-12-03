// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstddef>
namespace bvr {
enum HeldFlag : uint8_t {HeldGravity=1,HeldCharacterCollision=2};
// Body is an opaque lifetime ticket, never an address. Native adapters must
// validate it before each setter; destruction retires it before callbacks.
struct HeldFlagRequest {uint64_t body=0;uint8_t claim=0,observed=0;};
struct HeldFlagChange {uint64_t body=0;HeldFlag flag=HeldGravity;bool enabled=false;};
struct HeldFlagChanges {HeldFlagChange values[512]{};unsigned count=0;};
// S26N/P/Q/T: per-property shared ownership across two hands. The caller supplies
// a complete proven graph before any native mutation. This table does not find
// bodies or grant grab permission, and never changes mass/inertia/world collision.
class HeldFlags {
    struct Entry {uint64_t body=0;uint8_t original=0,gravityUsers=0,characterUsers=0;};
public:
    bool replace(unsigned hand,const HeldFlagRequest* requests,unsigned count,HeldFlagChanges& changes) {
        changes={};if(hand>=2||count>128||(!requests&&count))return false;
        Entry next[256]{};for(unsigned i=0;i<128;++i)next[i]=entries[i];
        const uint8_t bit=uint8_t(1u<<hand);
        // Remove this hand logically, but retain entries until the new complete
        // membership is applied. Unchanged membership must issue no setters.
        for(auto& entry:next){entry.gravityUsers&=uint8_t(~bit);entry.characterUsers&=uint8_t(~bit);}
        for(unsigned i=0;i<count;++i) {
            const auto request=requests[i];if(!request.body||!request.claim||(request.claim&~3u)||(request.observed&~3u))return false;
            for(unsigned j=0;j<i;++j)if(requests[j].body==request.body&&requests[j].observed!=request.observed)return false;
            Entry* target=nullptr;
            for(auto& entry:next)if(entry.body==request.body){target=&entry;break;}
            if(!target)for(auto& entry:next)if(!entry.body){target=&entry;entry.body=request.body;entry.original=request.observed;break;}
            if(!target)return false;
            const Entry* old=nullptr;for(const auto& entry:entries)if(entry.body==request.body){old=&entry;break;}
            if((request.claim&HeldGravity)&&(!old||!old->gravityUsers))
                target->original=uint8_t((target->original&~HeldGravity)|(request.observed&HeldGravity));
            if((request.claim&HeldCharacterCollision)&&(!old||!old->characterUsers))
                target->original=uint8_t((target->original&~HeldCharacterCollision)|(request.observed&HeldCharacterCollision));
            if(request.claim&HeldGravity)target->gravityUsers|=bit;
            if(request.claim&HeldCharacterCollision)target->characterUsers|=bit;
        }
        unsigned active=0;for(const auto& entry:next)if(entry.gravityUsers||entry.characterUsers)++active;
        if(active>128)return false;
        for(auto& current:next) {
            if(!current.body)continue;
            const Entry* old=nullptr;for(const auto& entry:entries)if(entry.body==current.body){old=&entry;break;}
            for(unsigned p=0;p<2;++p) {
                const auto flag=p?HeldCharacterCollision:HeldGravity;
                const bool before=old&&(p?old->characterUsers:old->gravityUsers);
                const bool after=p?current.characterUsers:current.gravityUsers;
                if(before!=after)changes.values[changes.count++]={current.body,flag,after?false:bool(current.original&flag)};
            }
            if(!current.gravityUsers&&!current.characterUsers)current={};
        }
        forget();
        for(const auto& entry:next)if(entry.body)entries[end_++]=entry;
        return true;
    }
    bool release(unsigned hand,HeldFlagChanges& changes){return replace(hand,nullptr,0,changes);}
    // No native access here. A dead primary does not discard live siblings;
    // releasing its hand still emits their individual restoration commands.
    void retire(uint64_t body){
        for(unsigned i=0;i<end_;++i)if(entries[i].body==body)entries[i]={};
        while(end_&&!entries[end_-1].body)--end_;
    }
    void forget(){for(unsigned i=0;i<end_;++i)entries[i]={};end_=0;}
    uint8_t owned(uint64_t body)const {
        for(const auto& entry:entries)if(entry.body==body)
            return uint8_t((entry.gravityUsers?HeldGravity:0)|(entry.characterUsers?HeldCharacterCollision:0));
        return 0;
    }
    uint8_t users(uint64_t body,HeldFlag flag)const {
        for(const auto& entry:entries)if(entry.body==body)
            return flag==HeldGravity?entry.gravityUsers:flag==HeldCharacterCollision?entry.characterUsers:0;
        return 0;
    }
    void reassert(uint64_t body,uint8_t observed,HeldFlagChanges& changes)const {
        changes={};const auto restore=uint8_t(owned(body)&observed);
        if(restore&HeldGravity)changes.values[changes.count++]={body,HeldGravity,false};
        if(restore&HeldCharacterCollision)changes.values[changes.count++]={body,HeldCharacterCollision,false};
    }
    // Serialization borrows authored properties without retiring either hand.
    // Only true originals differ from the live forced-false properties.
    void saveOverrides(HeldFlagChanges& changes)const {
        changes={};
        forEachSaveOverride([&](uint64_t body,HeldFlag flag){changes.values[changes.count++]={body,flag,true};});
    }
    // The same overrides without materializing an 8 KB change list (R22: this
    // runs after every top-level script execution).
    template<class F>void forEachSaveOverride(F&& f)const {
        for(unsigned i=0;i<end_;++i) {
            const auto& entry=entries[i];
            if(entry.gravityUsers&&(entry.original&HeldGravity))f(entry.body,HeldGravity);
            if(entry.characterUsers&&(entry.original&HeldCharacterCollision))f(entry.body,HeldCharacterCollision);
        }
    }
private:
    Entry entries[128]{};
    unsigned end_=0; // Past the last occupied entry. Retirement may leave an interior hole.
};
}
