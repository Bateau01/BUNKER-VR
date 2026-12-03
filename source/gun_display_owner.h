// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
namespace bvr {
// Value provenance from native held-item checks. No pose, engine reference,
// input ticket, inventory mutation or fire/reload permission is represented.
class GunDisplayOwner {
public:
    bool publish(uint64_t e,uint64_t w,uint64_t g,uint64_t now,unsigned k,const EntityIdentity& id,unsigned side=1){
        if(!e||!w||!g||k>1||side>1||id.isInvalid()||(valid&&now<stamp))return false;
        epoch=e;world=w;generation=g;stamp=now;kind=k;item=id;hand=side;valid=true;return true;
    }
    bool read(uint64_t e,uint64_t w,uint64_t g,uint64_t now,unsigned& k,EntityIdentity& id)const{
        unsigned unused=2;return read(e,w,g,now,k,id,unused);
    }
    bool read(uint64_t e,uint64_t w,uint64_t g,uint64_t now,unsigned& k,EntityIdentity& id,unsigned& side)const{
        if(!valid||e!=epoch||w!=world||g!=generation||now<stamp||now-stamp>100)return false;
        k=kind;id=item;side=hand;return true;
    }
    bool retire(uint64_t e,const EntityIdentity& expected){
        if(!valid||e!=epoch||item!=expected)return false;
        clear();return true;
    }
    void clear(){epoch=world=generation=stamp=0;kind=hand=2;item={};valid=false;}
private:
    uint64_t epoch=0,world=0,generation=0,stamp=0;
    unsigned kind=2,hand=2;EntityIdentity item{};bool valid=false;
};
}
