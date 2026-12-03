// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include "vr_math.h"
#include <cstring>
namespace bvr {
// Typed synchronous creation fence for an accepted weapon producer. This is
// neither an inventory draw token nor a physical-hand acquisition grant.
class EjectionCreationScope {
public:
    struct Spec {
        uint64_t token=0,epoch=0,world=0,input=0,scope=0;
        uintptr_t physics=0;
        EntityIdentity weapon{};
        unsigned kind=2;
        bool spent=false;
        Vec3 origin{},velocity{},omega{};
    };
private:
    Spec current{};char name[256]{};size_t length=0;uint64_t next=0;
public:
    uint64_t begin(Spec spec,const char* text,size_t size) {
        if(current.token||next==UINT64_MAX||!spec.epoch||!spec.world||!spec.input||!spec.scope||!spec.physics||
           spec.weapon.isInvalid()||spec.kind>1||(!spec.kind&&!spec.spent)||!finite(spec.origin)||!finite(spec.velocity)||
           !finite(spec.omega)||!text||size<=sizeof("BunkerVR_Eject_")-1||size>=sizeof(name)||
           std::memcmp(text,"BunkerVR_Eject_",sizeof("BunkerVR_Eject_")-1))return 0;
        spec.token=++next;current=spec;length=size;std::memcpy(name,text,size);name[size]=0;return spec.token;
    }
    bool matches(uint64_t epoch,uintptr_t physics,const char* text,size_t size,const char* file,size_t fileSize)const {
        if(!current.token||current.epoch!=epoch||current.physics!=physics||!text||!file||size!=length||std::memcmp(text,name,size))return false;
        const char* expected=current.kind?(current.spent?"entities/bunker_vr/ammunition/shotgun_spent.ent":"entities/bunker_vr/ammunition/shotgun_live.ent"):
            "entities/bunker_vr/ammunition/revolver_spent.ent";
        return fileSize==std::strlen(expected)&&!std::memcmp(file,expected,fileSize);
    }
    bool end(uint64_t scope,uint64_t token){if(!current.token||current.scope!=scope||current.token!=token)return false;clear();return true;}
    void finishScope(uint64_t scope){if(scope&&current.scope==scope)clear();}
    void clear(){current={};length=0;name[0]=0;}
    const Spec& spec()const{return current;}
};
}
