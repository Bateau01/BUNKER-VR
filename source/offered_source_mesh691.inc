// Verified Steam x64 only; static native-owned offered gun, never a dynamic
// carrier. See static-source691-impact.json and the saved native decompilation.
void* createOfferedSourceMesh691(void* world,unsigned part) {
    if(!world||!physicsReady||physicsDepth||destructionDepth||!scriptExecutionScope()||part>=6||
       field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return nullptr;
    const auto& group=offeredSourceMesh691::groups[part];
    const Vec3 size=subtract(group.maximum,group.minimum);
    if(!finite(size)||size.x<=0||size.y<=0||size.z<=0||!group.vertices||!group.indices||group.indices%3)return nullptr;
    const auto release=procedure<void (*)(const void*,const void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonReleaseCollision");
    auto* rawWorld=field<void*>(world,0x240);if(!release||!rawWorld)return nullptr;
    // Register through the native allocator/list exactly as the convex factory
    // does. This new wrapper has no body or compound borrower. Set the fields
    // that differ between native740a60's box and mesh branches before742620.
    void* shape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,nullptr);
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    if(!shape)return nullptr;
    if(field<void*>(shape,0x68)!=world||field<int>(shape,0x64)!=0||
       field<void*>(shape,0x120)!=rawWorld||!field<void*>(shape,0x118)){
        destroy(world,shape);return nullptr;
    }
    void* old=field<void*>(shape,0x118);
    const Vec3 zero{};const int meshType=6;const uint8_t notConvex=0;const float zeroVolume=0;
    std::memcpy(static_cast<char*>(shape)+0x10,&zero,sizeof(zero));
    std::memcpy(static_cast<char*>(shape)+0x1c,&meshType,sizeof(meshType));
    std::memcpy(static_cast<char*>(shape)+0x60,&notConvex,sizeof(notConvex));
    std::memcpy(static_cast<char*>(shape)+0x70,&zeroVolume,sizeof(zeroVolume));
    using Build=void (*)(void*,const unsigned*,int,const float*,int,int);
    reinterpret_cast<Build>(imageBase+bvr::retail::build_mesh_faces)(shape,offeredSourceMesh691::indices+group.index,
        int(group.indices),offeredSourceMesh691::vertices+group.vertex*3,3,int(group.vertices));
    release(rawWorld,old);
    if(!field<void*>(shape,0x118)||field<void*>(shape,0x118)==old||field<int>(shape,0x1c)!=6){
        destroy(world,shape);return nullptr;
    }
    using Bounds=Vec3* (*)(void*,Vec3*);Vec3 low{},high{};
    auto* bounds=static_cast<char*>(shape)+0x80;
    reinterpret_cast<Bounds>(imageBase+bvr::retail::bounds_local_low)(bounds,&low);
    reinterpret_cast<Bounds>(imageBase+bvr::retail::bounds_local_high)(bounds,&high);
    if(!finite(low)||!finite(high)||heldLength(subtract(low,group.minimum))>.000001f||
       heldLength(subtract(high,group.maximum))>.000001f){destroy(world,shape);return nullptr;}
    return shape;
}
