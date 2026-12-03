// SPDX-License-Identifier: GPL-3.0-or-later
// Actual current owned-shell contact with each independently moving gun part.
// No world/prop/hand collision or action grant is implied by these proxies.
namespace {
void clearShotgunRoundContact157(bool teardown){
    auto& proxy=shotgunContact157;
    if(proxy.borrowedCarrier){proxy={};return;} // Registry owns actual gun bodies; never destroy them here.
    if(teardown){proxy={};return;} // Native bulk destruction owns the bodies.
    if(!shotgunRoundContactBodies157()){proxy={};return;}
    if(physicsDepth||destructionDepth||grabIntent.busy()){
        proxy.retiring=true;proxy.roundBody=nullptr;
        for(auto& p:proxy.parts)if(p.data)static_cast<FineCylinderData118*>(p.data)->roundRaw=0;
        return;
    }
    const auto old=proxy;proxy={};
    for(const auto& p:old.parts)if(p.body)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(old.world,p.body);
}
void retireShotgunRoundContact157(void* world,void* body,bool shapeChange){
    auto& proxy=shotgunContact157;if(!body||(world&&proxy.world!=world))return;
    bool affected=proxy.roundBody==body;
    for(const auto& p:proxy.parts)affected=affected||p.body==body;
    if(!affected)return;
    // The destruction hook runs before any native body/shape is freed.
    // Clear query peers first; recycled raw/wrapper addresses cannot revive it.
    for(auto& p:proxy.parts)if(p.data)static_cast<FineCylinderData118*>(p.data)->roundRaw=0;
    proxy.roundBody=nullptr;proxy.retiring=true;
    for(auto& p:proxy.parts)if(p.body==body){
        if(shapeChange)p.data=nullptr; // Old raw collision owns/deletes it.
        else p={};
    }
}
void validateShotgunRoundContact157(void* world){
    auto& proxy=shotgunContact157;if(proxy.world!=world||(!proxy.retiring&&!shotgunRoundContactBodies157()))return;
    const auto* state=scriptLifecycle();const auto now=GetTickCount64();unsigned kind=2;EntityIdentity gun,round;
    bool valid=!proxy.retiring&&nativePhysicalToolsEnabled()&&state&&state->epoch==proxy.epoch&&
        bvr_world_interaction_enabled(state)&&proxy.ownerThread==GetCurrentThreadId()&&
        scriptGunDisplayOwner(proxy.epoch,kind,gun)&&kind==1&&gun==proxy.gun&&
        proxy.side<2&&scriptGunPhysicalHand(proxy.epoch,1)==1-proxy.side&&
        nativeHeldEntityIdentity(proxy.epoch,proxy.side,round)&&round==proxy.round;
    bool checked[9]{};
    for(unsigned i=0;i<shotgunRoundContact157::partCount&&valid;++i){const auto& p=proxy.parts[i];
        const unsigned bone=shotgunRoundContact157::meshes[i].boneIndex;
        if(proxy.borrowedCarrier&&checked[bone])continue;
        valid=p.body&&(p.data||proxy.borrowedCarrier)&&p.positioned&&now>=p.stamp&&now-p.stamp<=100&&
            worldContains(world,0x20,reinterpret_cast<uintptr_t>(p.body));
        if(valid)valid=copyEntityIdentity(static_cast<unsigned char*>(p.body)+0x30)==p.bodyID&&
            field<void*>(p.body,0x128)==world;
        if(valid&&proxy.borrowedCarrier)valid=borrowedShotgunPartLive(world,proxy.gun,p.body,p.bodyID);
        checked[bone]=true;
    }
    if(!valid)clearShotgunRoundContact157();
}
}
void clearNativeShotgunRoundContact157(uint64_t epoch,const EntityIdentity& gun){
    auto& proxy=shotgunContact157;
    if(proxy.epoch!=epoch||proxy.gun!=gun||nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return;
    clearShotgunRoundContact157();
}
void clearAllNativeShotgunRoundContact157(){
    if(nativeAmmoOwnerThread108.load(std::memory_order_acquire)==GetCurrentThreadId())clearShotgunRoundContact157();
}
bool updateNativeShotgunRoundContact157(uint64_t epoch,void* world,const EntityIdentity& gun,unsigned part,const Matrix& boneWorld){
    if(part>=shotgunRoundContact157::boneCount||physicsDepth||destructionDepth||grabIntent.busy()||
       !nativePhysicalToolsEnabled()||!nativeHandWorldReady(epoch,world)||!rigidMatrix(boneWorld)||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return false;
    const auto reject=[&](){clearNativeShotgunRoundContact157(epoch,gun);return false;};
    unsigned kind=2;EntityIdentity actual,round;
    const unsigned gunSide=scriptGunPhysicalHand(epoch,1);
    if(gunSide>=2)return reject();
    const unsigned side=1-gunSide;
    if(!scriptGunDisplayOwner(epoch,kind,actual)||kind!=1||actual!=gun||!nativeHeldEntityIdentity(epoch,side,round))return reject();
    const auto& hold=gameplayHolds[side];const auto* held=heldBodies.find(hold.body);
    if(hold.releasePending||hold.inventoryTool!=HandTool::ShotgunRound||
       (!hold.inventoryOrigin&&hold.roundRecovery.phase()!=RoundRecoveryPhase::Ready)||!held||
       held->epoch!=epoch||held->world!=reinterpret_cast<uintptr_t>(world))return reject();
    auto* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&round);
    auto* wrapper=reinterpret_cast<void*>(held->wrapper);
    if(!owner||reinterpret_cast<uintptr_t>(owner)!=held->owner||!nativeInteractionOwnerLive(epoch,world,wrapper,owner)||
       field<uintptr_t>(wrapper,0x2b8)!=held->raw||field<unsigned char>(wrapper,0x226)!=0)return reject();
    const auto bodyID=copyEntityIdentity(static_cast<unsigned char*>(wrapper)+0x30);
    if(!refreshNativeRoundResource112(epoch,world,wrapper,owner,round,bodyID))return reject();
    ammo::WorldKey key;if(!currentAmmoWorld100(world,key))return reject();
    const auto* committed=nativeAmmoResources100.committed(key,round);
    if(!committed||committed->terminal||committed->factory.pending.profile!=2)return reject();
    const auto heldTicket=hold.body;const auto shellRaw=held->raw;
    auto& proxy=shotgunContact157;
    if(proxy.world&&(proxy.retiring||proxy.side!=side||proxy.world!=world||proxy.epoch!=epoch||proxy.gun!=gun||proxy.round!=round||proxy.roundBodyID!=bodyID))clearShotgunRoundContact157();
    if(proxy.retiring)return false;
    proxy.world=world;proxy.epoch=epoch;proxy.gun=gun;proxy.round=round;proxy.roundBodyID=bodyID;
    proxy.roundBody=wrapper;proxy.ownerThread=GetCurrentThreadId();proxy.side=side;
    auto* gunOwner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&gun);
    if(physicalWeaponOwnerKind(gunOwner)==1){
        void* body=nullptr;Matrix pose;
        if(!readBorrowedShotgunPart(epoch,world,gun,part,body,pose))return reject();
        // Each source cluster for this bone observes the same actual body.
        // No additional collider, filter or matrix writer is created.
        proxy.borrowedCarrier=true;
        for(unsigned cluster=0;cluster<shotgunRoundContact157::partCount;++cluster){
            if(shotgunRoundContact157::meshes[cluster].boneIndex!=part)continue;
            auto& target=proxy.parts[cluster];target.body=body;target.data=nullptr;
            target.bodyID=copyEntityIdentity(static_cast<unsigned char*>(body)+0x30);
            target.pose=pose;target.positioned=true;target.stamp=GetTickCount64();
        }
        return true;
    }
    static_assert(shotgunRoundContact157::partCount<1000,"Native SSO body name bound");
    // Script supplies one verified native bone frame. Every exact spatial
    // source cluster for that bone shares its transform, not another bone's.
    for(unsigned cluster=0;cluster<shotgunRoundContact157::partCount;++cluster){
    const auto& source=shotgunRoundContact157::meshes[cluster];if(source.boneIndex!=part)continue;
    auto& target=proxy.parts[cluster];
    if(!target.body){
        const FineContactMesh127 mesh{source.vertices,source.vertexCount,source.indices,source.counts,source.attributes,source.faces,source.lower,source.upper};
        char name[16]{};std::snprintf(name,sizeof(name),"BVR_port157_%u",cluster);
        if(!createFineContactBody127(world,mesh,name,target.body,target.data,&shotgunContactCounters157))return reject();
        EntityIdentity stillHeld;unsigned stillKind=2;EntityIdentity stillGun;
        const auto* current=heldBodies.find(heldTicket);
        if(!nativeHandWorldReady(epoch,world)||!current||current->epoch!=epoch||current->world!=reinterpret_cast<uintptr_t>(world)||
           current->raw!=shellRaw||current->wrapper!=reinterpret_cast<uintptr_t>(wrapper)||gameplayHolds[side].body!=heldTicket||
           !nativeHeldEntityIdentity(epoch,side,stillHeld)||stillHeld!=round||scriptGunPhysicalHand(epoch,1)!=gunSide||
           !scriptGunDisplayOwner(epoch,stillKind,stillGun)||stillKind!=1||stillGun!=gun||!target.body)return reject();
        target.bodyID=copyEntityIdentity(static_cast<unsigned char*>(target.body)+0x30);
        static unsigned reports=0;if((cluster<3||cluster+1==shotgunRoundContact157::partCount)&&reports++<32)log("Native shotgun contact157: part=%u epoch=%llu ownedShell=1 saved=0 triangles=%u",
            cluster,static_cast<unsigned long long>(epoch),source.faces);
    }
    if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(target.body))||
       copyEntityIdentity(static_cast<unsigned char*>(target.body)+0x30)!=target.bodyID||field<void*>(target.body,0x128)!=world)return reject();
    Matrix rest;std::memcpy(rest.m,source.rest,sizeof(rest.m));const Matrix pose=multiply(boneWorld,inverseRigid(rest));
    auto* raw=field<void*>(target.body,0x2b8);using Transform=void (*)(const void*,const float*,int);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto set=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    auto* data=static_cast<FineCylinderData118*>(target.data);
    if(!raw||!data||!callback||!set||!rigidMatrix(rest)||!rigidMatrix(pose)||
       reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback)return reject();
    data->roundRaw=shellRaw;data->meshRaw=reinterpret_cast<uintptr_t>(raw);
    if(!target.positioned||std::memcmp(target.pose.m,pose.m,sizeof(pose.m))){
        float matrix[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)matrix[c*4+r]=pose.m[r*4+c];
        set(raw,matrix);callback(raw)(raw,matrix,0);target.pose=pose;target.positioned=true;
    }
    target.stamp=GetTickCount64();
    }
    return true;
}
bool readNativeShotgunRoundContact157(uint64_t epoch,unsigned& active,uint64_t& created,uint64_t& destroyed,uint64_t& queries){
    active=0;created=shotgunContactCounters157.created.load();destroyed=shotgunContactCounters157.destroyed.load();queries=shotgunContactCounters157.queries.load();
    if(physicsDepth||destructionDepth||nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return false;
    const auto* state=scriptLifecycle();if(!state||state->epoch!=epoch)return false;
    if(shotgunContact157.epoch==epoch&&!shotgunContact157.retiring)for(const auto& p:shotgunContact157.parts)if(p.body)++active;
    return true;
}
bool readNativeShotgunRoundTouch157(uint64_t epoch,unsigned& points,uint64_t& step){
    points=0;step=0;const auto& proxy=shotgunContact157;EntityIdentity held;
    if(physicsDepth||destructionDepth||proxy.epoch!=epoch||proxy.retiring||!proxy.roundBody||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId()||!nativeHandWorldReady(epoch,proxy.world)||
       proxy.side>=2||!nativeHeldEntityIdentity(epoch,proxy.side,held)||held!=proxy.round||
       !worldContains(proxy.world,0x20,reinterpret_cast<uintptr_t>(proxy.roundBody))||
       copyEntityIdentity(static_cast<unsigned char*>(proxy.roundBody)+0x30)!=proxy.roundBodyID)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto first=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
    const auto next=procedure<void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
    const auto body0=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody0");
    const auto body1=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody1");
    const auto count=procedure<int (*)(const void*)>(module,"NewtonContactJointGetContactCount");
    auto* raw=field<void*>(proxy.roundBody,0x2b8);if(!first||!next||!body0||!body1||!count||!raw||bodyData(raw)!=proxy.roundBody)return false;
    step=handPhysicsSteps[proxy.side];unsigned seen=0;
    for(auto* joint=first(raw);joint;joint=next(raw,joint)){
        if(++seen>128)return false;
        const auto a=body0(joint),b=body1(joint);const auto peer=a==raw?b:(b==raw?a:nullptr);
        if(!peer)return false;
        // Values are borrowed within this one joined owner-thread query.
        // No contact/body pointer is retained, nominated or used as a grant.
        if(shotgunRoundContactBody157(bodyData(peer))){
            const int actual=count(joint);if(actual<0)return false;
            if(actual){points=static_cast<unsigned>(actual);return true;}
        }
    }
    return true;
}
