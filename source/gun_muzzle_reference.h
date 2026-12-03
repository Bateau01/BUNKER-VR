// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include "camera_lease.h"
namespace bvr {
// Immutable native bind data, not an engine reference or action permission.
// The adapter must authenticate the current native held owner before publish
// or read. Repeated moving-body observations cannot drift this reference.
class GunMuzzleReference {
public:
    bool publish(uint64_t e,unsigned k,const EntityIdentity& owner,const EntityIdentity& body,const Matrix& local){
        if(!e||k>1||owner.isInvalid()||body.isInvalid()||!rigidMatrix(local)||e<epoch)return false;
        if(epoch==e&&item==owner&&kind==k)return muzzle==body;
        epoch=e;kind=k;item=owner;muzzle=body;reference=local;return true;
    }
    bool read(uint64_t e,unsigned k,const EntityIdentity& owner,const EntityIdentity& body,Matrix& local)const{
        if(!epoch||e!=epoch||k!=kind||owner!=item||body!=muzzle)return false;
        local=reference;return true;
    }
    void retire(uint64_t e,const EntityIdentity& owner){if(e==epoch&&owner==item)clear();}
    void clear(){epoch=0;kind=2;item={};muzzle={};reference={};}
private:
    uint64_t epoch=0;unsigned kind=2;EntityIdentity item{},muzzle{};Matrix reference{};
};
}
