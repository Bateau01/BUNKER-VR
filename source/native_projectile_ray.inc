// SPDX-License-Identifier: GPL-3.0-or-later
void* nativeProjectileClosestBody(uint64_t epoch,void* world,const Vec3* start,const Vec3* dir,float length,float* distance,Vec3* normal) {
    using Closest=void* (*)(const Vec3*,const Vec3*,float,float*,Vec3*);
    const auto original=reinterpret_cast<Closest>(imageBase+bvr::retail::native_closest_body_sync);
    const auto fallback=[&]{return original(start,dir,length,distance,normal);};
    if(!start||!dir||!finite(*start)||!finite(*dir)||!std::isfinite(length))return nullptr;
    if(length<=0||!nativeHandWorldReady(epoch,world))return fallback();
    auto* game=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    auto* handler=game?field<void*>(game,0x178):nullptr;
    auto* map=handler?field<void*>(handler,0x258):nullptr;
    if(!map||!field<uint8_t>(map,0x30c)||field<void*>(map,0x378)!=world||
       field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return fallback();
    NativeProjectileRayCallback ray;
    for(unsigned side=0;side<2;++side) {
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(lease&&lease->epoch==epoch&&lease->world==reinterpret_cast<uintptr_t>(world)&&
           worldContains(world,0x20,lease->body))ray.ignored[side]=reinterpret_cast<void*>(lease->body);
    }
    // R37 U1 row 2: a VR-held gun's own bodies (frame, barrel, slide...) are not targets.
    for(unsigned side=0;side<2;++side){
        const auto& hold=gameplayHolds[side];const auto* id=hold.body?heldBodies.find(hold.body):nullptr;
        if(!id||hold.releasePending||hold.epoch!=epoch||id->epoch!=epoch||id->world!=reinterpret_cast<uintptr_t>(world)||
           !liveGameplayOwner(hold)||nativeOwnedWeaponFrameKind(epoch,side,hold.hand)>=2)continue;
        HeldGraph graph;
        if(!captureNativeHeldGraph(world,reinterpret_cast<void*>(id->wrapper),reinterpret_cast<void*>(id->owner),graph))continue;
        for(unsigned i=0;i<graph.count&&ray.gunBodyCount<12;++i){
            void* b=reinterpret_cast<void*>(graph.dynamic[i]);bool seen=false;
            for(unsigned j=0;j<ray.gunBodyCount;++j)seen=seen||ray.gunBodies[j]==b;
            if(!seen&&b)ray.gunBodies[ray.gunBodyCount++]=b;
        }
    }
    if(!ray.ignored[0]&&!ray.ignored[1]&&!ray.gunBodyCount)return fallback();
    static const NativeProjectileRayCallback::Table table{nullptr,NativeProjectileRayCallback::before,NativeProjectileRayCallback::hit};
    ray.table=&table;
    ray.nativeBefore=reinterpret_cast<NativeProjectileRayCallback::Before>(imageBase+bvr::retail::native_closest_body_before);
    ray.nativeHit=reinterpret_cast<NativeProjectileRayCallback::Hit>(imageBase+bvr::retail::native_closest_body_hit);
    const Vec3 end{start->x+dir->x*length,start->y+dir->y*length,start->z+dir->z*length};
    if(!finite(end))return fallback();
    // Exact native sync helper flags: distance/normal on, point off, before on.
    // Native world ray owns TLS only during this call; delegated callbacks do
    // no nested queries, script execution, engine update or destruction.
    using Cast=void (*)(void*,void*,const Vec3*,const Vec3*,uint8_t,uint8_t,uint8_t,uint8_t);
    reinterpret_cast<Cast>(imageBase+bvr::retail::native_world_cast_ray)(world,&ray,start,&end,1,1,0,1);
    if(!std::isfinite(ray.distance)||!finite(ray.normal)||
       (ray.body&&!worldContains(world,0x20,reinterpret_cast<uintptr_t>(ray.body))))return fallback();
    if(distance)*distance=ray.distance;
    if(normal)*normal=ray.normal;
    return ray.body;
}
