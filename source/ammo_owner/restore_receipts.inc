// SPDX-License-Identifier: GPL-3.0-or-later
// Value-only inbox for the verified native295f00/297160 ->297710 restoration
// chain. The host alone calls begin/add from those exact native hooks; this
// is not exposed to scripts and a filename or saved flag cannot mint a receipt.
class NativeAmmoRestoreReceipts100 {
public:
    struct Receipt {
        uint64_t token=0,generation=0;
        uintptr_t map=0,physics=0,native=0;
        EntityIdentity owner{};
        unsigned profile=0;
    };
private:
    struct Generation {uintptr_t physics=0;uint64_t serial=0;};
    std::vector<Generation> generations;
    std::vector<Receipt> receipts;
    SRWLOCK lock=SRWLOCK_INIT;
    uint64_t nextGeneration=0,nextToken=0;
    unsigned rejected=0;
public:
    uint64_t begin(uintptr_t livePhysics)
    {
        if(!livePhysics)return 0;
        AcquireSRWLockExclusive(&lock);
        Generation* slot=nullptr;
        for(auto& g:generations)if(g.physics==livePhysics){slot=&g;break;}
        if(!slot)for(auto& g:generations)if(!g.physics){slot=&g;break;}
        if(!slot){try{generations.emplace_back();slot=&generations.back();}catch(...){++rejected;ReleaseSRWLockExclusive(&lock);return 0;}}
        uint64_t result=0;
        if(slot&&nextGeneration!=UINT64_MAX){
            for(auto& r:receipts)if(r.physics==livePhysics)r={};
            result=++nextGeneration;*slot={livePhysics,result};
        }else ++rejected;
        ReleaseSRWLockExclusive(&lock);
        return result;
    }
    bool add(uint64_t generation,uintptr_t liveMap,uintptr_t livePhysics,
        uintptr_t liveNative,const EntityIdentity& copiedOwner,unsigned profile)
    {
        if(!generation||!liveMap||!livePhysics||!liveNative||copiedOwner.isInvalid()||profile>3)return false;
        AcquireSRWLockExclusive(&lock);
        bool current=false;
        for(const auto& g:generations)current|=g.physics==livePhysics&&g.serial==generation;
        Receipt* vacant=nullptr;bool duplicate=false;
        for(auto& r:receipts){
            if(!r.token&&!vacant)vacant=&r;
            if(r.token&&r.generation==generation&&r.physics==livePhysics&&r.owner==copiedOwner){
                duplicate=r.map==liveMap&&r.native==liveNative&&r.profile==profile;
                vacant=nullptr;break;
            }
        }
        bool result=duplicate&&current;
        if(current&&!duplicate&&!vacant){
            // A conflicting existing owner must not be replaced by a second
            // receipt. Empty slots and new owners may grow the value inbox.
            bool conflict=false;
            for(const auto& r:receipts)if(r.token&&r.generation==generation&&r.physics==livePhysics&&r.owner==copiedOwner)conflict=true;
            if(!conflict){try{receipts.emplace_back();vacant=&receipts.back();}catch(...){++rejected;ReleaseSRWLockExclusive(&lock);return false;}}
        }
        if(current&&vacant&&nextToken!=UINT64_MAX){
            *vacant={++nextToken,generation,liveMap,livePhysics,liveNative,copiedOwner,profile};result=true;
        }
        if(!result)++rejected;
        ReleaseSRWLockExclusive(&lock);
        return result;
    }
    bool peek(const ammo::WorldKey& current,const EntityIdentity& owner,unsigned profile,Receipt& output)
    {
        output={};
        if(!current.valid()||owner.isInvalid()||profile>3)return false;
        AcquireSRWLockShared(&lock);
        uint64_t generation=0;
        for(const auto& g:generations)if(g.physics==current.physics){generation=g.serial;break;}
        for(const auto& r:receipts)if(r.token&&r.generation==generation&&r.map==current.logical&&
            r.physics==current.physics&&r.native==current.native&&r.owner==owner&&r.profile==profile){output=r;break;}
        ReleaseSRWLockShared(&lock);
        return output.token!=0;
    }
    bool consume(const Receipt& accepted)
    {
        if(!accepted.token)return false;
        AcquireSRWLockExclusive(&lock);
        bool result=false;
        for(auto& r:receipts)if(r.token==accepted.token&&r.generation==accepted.generation&&
            r.physics==accepted.physics&&r.owner==accepted.owner){r={};result=true;break;}
        ReleaseSRWLockExclusive(&lock);
        return result;
    }
    void retire(uintptr_t physics)
    {
        if(!physics)return;
        AcquireSRWLockExclusive(&lock);
        for(auto& r:receipts)if(r.physics==physics)r={};
        for(auto& g:generations)if(g.physics==physics)g={};
        ReleaseSRWLockExclusive(&lock);
    }
    unsigned rejections()
    {
        AcquireSRWLockShared(&lock);const auto result=rejected;ReleaseSRWLockShared(&lock);return result;
    }
};
