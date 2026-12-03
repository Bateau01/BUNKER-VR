// SPDX-License-Identifier: GPL-3.0-or-later
// Synchronous inventory-draw query only. Native 140384e90 invokes its body
// collector AFTER narrowphase. Classifying our own compound parts there costs
// seconds even though every contact is ignored. Filter these exact live body
// identities before pair testing; never mutate collision flags or solver state.
namespace {
// R88l (audit finding 15): either hand's body, or any body of what either hand holds (its connected held graph,
// as native_projectile_ray.inc collects a held gun's). Identity comparison only; borrowed addresses are proven by
// the current epoch/world leases and the held-graph reader, never dereferenced from a cache.
bool handOrHandHeldBody(uint64_t epoch,void* world,const void* body){
    if(!epoch||!world||!body)return false;
    for(unsigned side=0;side<2;++side){
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(lease&&lease->epoch==epoch&&lease->world==reinterpret_cast<uintptr_t>(world)&&
           lease->body==reinterpret_cast<uintptr_t>(body))return true;
        const auto& hold=gameplayHolds[side];const auto* id=hold.body?heldBodies.find(hold.body):nullptr;
        if(!id||hold.releasePending||hold.epoch!=epoch||id->epoch!=epoch||
           id->world!=reinterpret_cast<uintptr_t>(world)||!liveGameplayOwner(hold))continue;
        if(reinterpret_cast<const void*>(id->wrapper)==body)return true;
        HeldGraph graph;
        if(!captureNativeHeldGraph(world,reinterpret_cast<void*>(id->wrapper),reinterpret_cast<void*>(id->owner),graph))continue;
        for(unsigned i=0;i<graph.count;++i)if(reinterpret_cast<const void*>(graph.dynamic[i])==body)return true;
    }
    return false;
}
// R22 troubleshooting: the first solid that refused a part (diagnostics only).
struct DrawObstacle {bool found=false;float mass=0;bool character=false;Vec3 position{};};
ShapeQuery weaponDrawClearance(const WeaponAssembly& assembly,unsigned part,uintptr_t palm,DrawObstacle* obstacle=nullptr) {
    if(part>=assembly.count||physicsDepth||destructionDepth)return ShapeQuery::Invalid;
    const auto* lifecycleState=scriptLifecycle();const uint64_t epoch=lifecycleState?lifecycleState->epoch:0;
    void* world=assembly.world;void* shape=assembly.bodies[part].shape;
    Matrix pose;if(!carrierPartPose(assembly,part,pose))return ShapeQuery::Invalid;
    const void* rawWorld=field<void*>(world,0x240);
    float matrix[16]{},lo[4]{},hi[4]{};
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)matrix[r*4+c]=pose.m[c*4+r];
    bounds(field<void*>(shape,0x118),matrix,lo,hi);
    for(unsigned axis=0;axis<3;++axis){
        if(!std::isfinite(lo[axis])||!std::isfinite(hi[axis])||lo[axis]>hi[axis])return ShapeQuery::Invalid;
        lo[axis]-=.001f;hi[axis]+=.001f;
    }
    const int count=bodyCount(rawWorld);if(count<0)return ShapeQuery::Invalid;
    CurrentBodyScan218 scan(static_cast<unsigned>(count));
    if(scan.incomplete)return ShapeQuery::Invalid;
    scanBodies(rawWorld,lo,hi,CurrentBodyScan218::collect,&scan);
    if(scan.incomplete||bodyCount(rawWorld)!=count)return ShapeQuery::Invalid;
    const bool character=field<uint8_t>(assembly.bodies[part].wrapper,0x222)!=0;
    for(unsigned i=0;i<scan.count;++i){
        const void* raw=scan.bodies[i];void* body=bodyData(raw);
        if(!body||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||
           field<void*>(body,0x128)!=world||field<void*>(body,0x2c0)!=rawWorld||
           field<void*>(body,0x2b8)!=raw)return ShapeQuery::Invalid;
        bool own=reinterpret_cast<uintptr_t>(body)==palm;
        for(unsigned j=0;j<assembly.count;++j)own|=body==assembly.bodies[j].wrapper;
        // R88l (finding 15): the other hand, or a prop either hand holds near the hip/shoulder, no longer refuses
        // the draw (the drawn gun is driven into the hand; the held prop moves with its own hand).
        own=own||handOrHandHeldBody(epoch,world,body);
        if(own)continue;
        // Exact outer eligibility of 140384e90 for the previous draw call:
        // active, collide (or character), priority >=0, nonzero mask; the
        // existing draw classifier additionally ignores character if requested.
        const bool isCharacter=field<uint8_t>(body,0x221)!=0;
        if(!field<uint8_t>(body,0xdc)||(!field<uint8_t>(body,0x2b0)&&!isCharacter)||
           field<int>(body,0x230)<0||!field<uint32_t>(body,0x218)||(!character&&isCharacter))continue;
        void* other=field<void*>(body,0x130);
        if(!other||field<void*>(other,0x68)!=world)return ShapeQuery::Invalid;
        float native[16]{};getBodyMatrix(raw,native);Matrix otherPose;
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)otherPose.m[r*4+c]=native[c*4+r];
        const auto result=queryNativePair(reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision),
            world,shape,pose,other,otherPose,true);
        if(result!=ShapeQuery::Clear){
            if(obstacle){
                obstacle->found=true;obstacle->character=isCharacter;
                obstacle->position={otherPose.m[3],otherPose.m[7],otherPose.m[11]};
                // NewtonBodyGetMassMatrix(body, &mass, &Ixx, &Iyy, &Izz) (Newton.dll export, Ghidra).
                static const auto massOf=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
                float m=0,ix=0,iy=0,iz=0;if(massOf){massOf(raw,&m,&ix,&iy,&iz);obstacle->mass=m;}
            }
            return result;
        }
    }
    return ShapeQuery::Clear;
}
}
