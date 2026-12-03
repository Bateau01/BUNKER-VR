// SPDX-License-Identifier: GPL-3.0-or-later
// Owner-thread coordinator. The native host must supply a current physical
// world generation, genuine resource acceptance and factory proof, and invoke
// invalidation before native body/shape/world retirement. No script references.
class NativeAmmoResources100 {
public:
    template<class F>void eachWorld(const ammo::WorldKey& key,F visit)const
    {
        for(const auto& row:records)if(row.active&&row.factory.pending.world==key){const auto copy=row;visit(copy);}
    }
    struct Record {
        bool active=false;
        ammo::Handle handle{};
        NativeAmmoFactoryProof100 factory{};
        uint64_t permit=0,inputEpoch=0,source=0,held=0;
        DWORD thread=0;
        unsigned side=0;
        ammo::Resource resource=ammo::Resource::Pending;
        bool terminal=false;
        bool ejection=false;
        EntityIdentity producerWeapon{};
    };
private:
    Record records[128]{};
    uint64_t nextPermit=0;
public:
    unsigned countOwner(const ammo::WorldKey& key,const EntityIdentity& owner)const
    {
        unsigned count=0;
        for(const auto& row:records)if(row.active&&row.factory.pending.world==key&&row.factory.pending.owner==owner)++count;
        return count;
    }
    unsigned markTerminal(const ammo::WorldKey& key,const EntityIdentity& owner)
    {
        unsigned count=0;
        for(auto& row:records)if(row.active&&row.factory.pending.world==key&&row.factory.pending.owner==owner){row.terminal=true;++count;}
        return count;
    }
    template<class F>void eachTerminal(const ammo::WorldKey& key,F visit)const
    {
        for(const auto& row:records)if(row.active&&row.terminal&&row.factory.pending.world==key){const auto copy=row;visit(copy);}
    }
    template<class F> void eachLogicalBody(const ammo::WorldKey& key,uintptr_t body,F visit)const
    {
        for(const auto& row:records)if(row.active&&row.factory.pending.world==key&&
            row.factory.pending.bodyWrapper==body)visit(row);
    }
    template<class F> void eachBody(const ammo::WorldKey& key,uintptr_t body,F visit)const
    {
        for(const auto& row:records)if(row.active&&row.handle&&
            row.factory.pending.world==key&&row.factory.pending.bodyWrapper==body)visit(row);
    }
    uint64_t prepare(uint64_t epoch,unsigned side,uint64_t source,uint64_t held,
        const NativeAmmoFactoryProof100& proof)
    {
        if(!epoch||side>=2||!source||!held||!proof.scriptScope||
           proof.scriptScope!=scriptExecutionScope()||!proof.pending.valid()||
           proof.pending.resource!=ammo::Resource::Pending||nextPermit==UINT64_MAX)return 0;
        Record* vacant=nullptr;
        for(auto& row:records){
            if(!row.active){if(!vacant)vacant=&row;continue;}
            if(row.factory.pending.world==proof.pending.world&&
               (row.factory.pending.owner==proof.pending.owner||row.factory.pending.body==proof.pending.body))return 0;
        }
        if(!vacant)return 0;
        ammo::Handle handle{};
        if(ammo::kernel::reserve(proof.pending,proof.bounds,handle)!=ammo::Result::Accepted)return 0;
        const uint64_t permit=++nextPermit;
        *vacant={true,handle,proof,permit,epoch,source,held,GetCurrentThreadId(),side,ammo::Resource::Pending};
        return permit;
    }
    bool commit(uint64_t epoch,uint64_t permit,ammo::Resource accepted)
    {
        if(!epoch||!permit||accepted==ammo::Resource::Pending)return false;
        for(auto& row:records)if(row.active&&row.handle&&row.permit==permit){
            // No input/tracking freshness test after the accepted handoff.
            // This exact script scope's callback-free borrow remains valid;
            // native retirement callbacks invalidate the record first.
            if(row.ejection||!row.source||!row.held||row.terminal||row.resource!=ammo::Resource::Pending||row.inputEpoch!=epoch||
               row.thread!=GetCurrentThreadId()||row.factory.scriptScope!=scriptExecutionScope())return false;
            const auto result=ammo::kernel::commit(row.handle,row.factory.pending,accepted,
                row.factory.pending.resourceRevision+1);
            if(result!=ammo::Result::Accepted)return false;
            row.resource=accepted;
            return true;
        }
        return false;
    }
    uint64_t prepareEjection(uint64_t epoch,const EntityIdentity& weapon,const NativeAmmoFactoryProof100& proof)
    {
        if(!epoch||weapon.isInvalid()||!proof.scriptScope||proof.scriptScope!=scriptExecutionScope()||
           !proof.pending.valid()||proof.pending.resource!=ammo::Resource::Pending||nextPermit==UINT64_MAX)return 0;
        Record* vacant=nullptr;
        for(auto& row:records){
            if(!row.active){if(!vacant)vacant=&row;continue;}
            if(row.factory.pending.world==proof.pending.world&&
               (row.factory.pending.owner==proof.pending.owner||row.factory.pending.body==proof.pending.body))return 0;
        }
        if(!vacant)return 0;
        ammo::Handle handle{};
        if(ammo::kernel::reserve(proof.pending,proof.bounds,handle)!=ammo::Result::Accepted)return 0;
        const uint64_t permit=++nextPermit;
        *vacant={true,handle,proof,permit,epoch,0,0,GetCurrentThreadId(),2,ammo::Resource::Pending};
        vacant->ejection=true;vacant->producerWeapon=weapon;return permit;
    }
    bool commitEjection(uint64_t epoch,uint64_t permit,const EntityIdentity& weapon)
    {
        if(!epoch||!permit||weapon.isInvalid())return false;
        for(auto& row:records)if(row.active&&row.handle&&row.permit==permit){
            if(!row.ejection||row.terminal||row.resource!=ammo::Resource::Pending||row.inputEpoch!=epoch||
               row.producerWeapon!=weapon||row.thread!=GetCurrentThreadId()||row.factory.scriptScope!=scriptExecutionScope())return false;
            const auto accepted=(row.factory.pending.profile&1)?ammo::Resource::NativeSpent:ammo::Resource::WeaponLive;
            if(ammo::kernel::commit(row.handle,row.factory.pending,accepted,row.factory.pending.resourceRevision+1)!=ammo::Result::Accepted)return false;
            row.resource=accepted;return true;
        }
        return false;
    }
    bool publishAccepted(const NativeAmmoFactoryProof100& proof,ammo::Resource accepted)
    {
        // Saved-entity and weapon-ejection hosts provide their own verified
        // native acceptance receipt. There is no invented hand/source token
        // and this path never reads or debits inventory.
        if(!proof.scriptScope||proof.scriptScope!=scriptExecutionScope()||
           !proof.pending.valid()||proof.pending.resource!=ammo::Resource::Pending||
           accepted==ammo::Resource::Pending)return false;
        Record* vacant=nullptr;
        for(auto& row:records){
            if(!row.active){if(!vacant)vacant=&row;continue;}
            if(row.factory.pending.world==proof.pending.world&&
               (row.factory.pending.owner==proof.pending.owner||row.factory.pending.body==proof.pending.body))return false;
        }
        if(!vacant)return false;
        ammo::Handle handle{};
        if(ammo::kernel::reserve(proof.pending,proof.bounds,handle)!=ammo::Result::Accepted)return false;
        const auto result=ammo::kernel::commit(handle,proof.pending,accepted,proof.pending.resourceRevision+1);
        if(result!=ammo::Result::Accepted){ammo::kernel::retire(handle);return false;}
        *vacant={true,handle,proof,0,0,0,0,GetCurrentThreadId(),2,accepted};
        return true;
    }
    bool rebindCommitted(const NativeAmmoFactoryProof100& proof)
    {
        if(!proof.pending.valid()||proof.scriptScope!=scriptExecutionScope())return false;
        for(auto& row:records)if(row.active&&row.resource!=ammo::Resource::Pending&&
            row.factory.pending.world==proof.pending.world&&row.factory.pending.owner==proof.pending.owner){
            if(row.terminal||row.handle||row.factory.pending.profile!=proof.pending.profile)return false;
            ammo::Handle handle{};
            if(ammo::kernel::reserve(proof.pending,proof.bounds,handle)!=ammo::Result::Accepted)return false;
            const auto result=ammo::kernel::commit(handle,proof.pending,row.resource,proof.pending.resourceRevision+1);
            if(result!=ammo::Result::Accepted){ammo::kernel::retire(handle);return false;}
            row.handle=handle;row.factory=proof;row.thread=GetCurrentThreadId();
            return true;
        }
        return false;
    }
    bool cancelScope(uint64_t scope)
    {
        bool complete=true;
        for(auto& row:records)if(row.active&&row.handle&&row.resource==ammo::Resource::Pending&&row.factory.scriptScope==scope){
            const auto result=ammo::kernel::retire(row.handle);
            if(result==ammo::Result::Accepted||result==ammo::Result::Stale)row={};else complete=false;
        }
        return complete;
    }
    bool cancelPendingInput(uint64_t epoch)
    {
        bool complete=true;
        for(auto& row:records)if(row.active&&row.handle&&row.resource==ammo::Resource::Pending&&row.inputEpoch==epoch){
            const auto result=ammo::kernel::retire(row.handle);
            if(result==ammo::Result::Accepted||result==ammo::Result::Stale)row={};else complete=false;
        }
        // Committed resources belong to their physical world, independently
        // of input or presentation epochs. They are deliberately retained.
        return complete;
    }
    bool retireBody(const ammo::WorldKey& key,uintptr_t body)
    {
        bool complete=true;
        for(auto& row:records)if(row.active&&row.handle&&row.handle.world==key&&row.handle.bodyWrapper==body){
            const auto result=ammo::kernel::retire(row.handle);
            if(result==ammo::Result::Accepted||result==ammo::Result::Stale){
                if(row.resource==ammo::Resource::Pending)row={};
                else row.handle={}; // Retain logical resource authority for a verified body/shape rebind.
            }else complete=false;
        }
        return complete;
    }
    bool retireWorld(const ammo::WorldKey& key)
    {
        const auto result=ammo::kernel::retireWorld(key);
        if(result!=ammo::Result::Accepted&&result!=ammo::Result::Stale)return false;
        for(auto& row:records)if(row.active&&row.factory.pending.world==key)row={};
        return true;
    }
    bool retireOwner(const ammo::WorldKey& key,const EntityIdentity& owner)
    {
        for(auto& row:records)if(row.active&&row.factory.pending.world==key&&row.factory.pending.owner==owner){
            if(row.handle){const auto result=ammo::kernel::retire(row.handle);
                if(result!=ammo::Result::Accepted&&result!=ammo::Result::Stale)return false;}
            row={};
        }
        return true;
    }
    const Record* committed(const ammo::WorldKey& key,const EntityIdentity& owner)const
    {
        for(const auto& row:records)if(row.active&&row.factory.pending.world==key&&
            row.factory.pending.owner==owner&&row.resource!=ammo::Resource::Pending)return &row;
        return nullptr;
    }
};
