// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace bvr {
struct RoundCreationSpec {
    uint64_t epoch=0,physicsWorld=0,scope=0,source=0,reservation=0;
    unsigned side=2,kind=2;
};
// A synchronous construction fence, not a world/body lease or inventory grant.
// In particular, expiration of the source press must NOT unquarantine an actor
// whose native loader is still inside this scope. The enclosing native script
// unwind always retires the fence, including a failed/abandoned creation.
class RoundCreationScope {
    RoundCreationSpec spec_{};
    char name_[128]{};
    size_t length_=0;
public:
    bool begin(const RoundCreationSpec& spec,const char* name,size_t length) {
        if(spec_.source||!spec.epoch||!spec.physicsWorld||!spec.scope||!spec.source||
           !spec.reservation||spec.side>=2||spec.kind>=2||!name||!length||length>=sizeof(name_))return false;
        char expected[128]{};
        const int count=std::snprintf(expected,sizeof(expected),"BunkerVR_SourceRound_%llu_%u_%llu",
            static_cast<unsigned long long>(spec.epoch),spec.side,static_cast<unsigned long long>(spec.source));
        if(count<=0||size_t(count)!=length||size_t(count)>=sizeof(expected)||std::memcmp(name,expected,length))return false;
        spec_=spec;length_=length;std::memcpy(name_,name,length);name_[length]=0;return true;
    }
    bool matches(uint64_t epoch,uint64_t physicsWorld,const char* name,size_t length,
                 const char* file,size_t fileLength)const {
        if(!spec_.source||epoch!=spec_.epoch||physicsWorld!=spec_.physicsWorld||!name||!file||
           length!=length_||std::memcmp(name,name_,length))return false;
        const char* expected=spec_.kind==0?"entities/bunker_vr/ammunition/revolver_live.ent":
            "entities/bunker_vr/ammunition/shotgun_live.ent";
        return fileLength==std::strlen(expected)&&!std::memcmp(file,expected,fileLength);
    }
    bool end(uint64_t scope,uint64_t source) {
        if(!source||source!=spec_.source||scope!=spec_.scope)return false;
        clear();return true;
    }
    void finishScope(uint64_t scope){if(scope&&spec_.scope==scope)clear();}
    void clear(){spec_={};length_=0;name_[0]=0;}
    const RoundCreationSpec& spec()const{return spec_;}
};
}
