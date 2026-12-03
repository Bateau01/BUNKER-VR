// SPDX-License-Identifier: GPL-3.0-or-later
// Registered HPL convex children, in revolver MODEL REST metres. A dynamic
// carrier uses its cylinder bone's current relative rigid transform for the
// body, never a per-frame rebuild of these immutable collision vertices.
// Caller must prove current world lifetime on the owner thread, outside the
// Newton step/teardown. No body is created, borrowed or changed here.
// Acceptance remains open: weapon-cylinder-factory-impact-235.json.
double weaponCellNativeVolume245(const authoredWeaponCylinder::Part& part){return part.volume;}
double weaponCellNativeVolume245(const authoredRevolverRigid::Part& part){return part.nativeVolume;}
double weaponCellNativeVolume245(const authoredShotgunRigid::Part& part){return part.nativeVolume;}

template<class Part>
void* createAuthoredWeaponConvexParts(void* world,const unsigned char* bytes,size_t byteCount,
                                     const Part* parts,unsigned count) {
    if(!world||!physicsReady||physicsDepth||destructionDepth||
       !bytes||!parts||!count||count>4096||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return nullptr;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    const auto volume=procedure<float (*)(const void*)>(module,"NewtonConvexCollisionCalculateVolume");
    if(!release||!volume)return nullptr;
    auto* rawWorld=field<void*>(world,0x240);if(!rawWorld)return nullptr;
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    std::vector<void*> children;children.reserve(count);
    for(unsigned i=0;i<count;++i){
        const auto& part=parts[i];
        if(part.offset>byteCount||part.size>byteCount-part.offset)break;
        const auto* first=bytes+part.offset;
        auto* collision=loadVerifiedNativeHull(rawWorld,first,part.size,true);
        if(!collision)break;
        const float nativeVolume=volume(collision);
        const double calibratedVolume=weaponCellNativeVolume245(part);
        if(!std::isfinite(nativeVolume)||nativeVolume<=0||
           !std::isfinite(calibratedVolume)||calibratedVolume<=0||
           std::fabs(double(nativeVolume)-calibratedVolume)>calibratedVolume*.01){
            release(rawWorld,collision);break;
        }
        const Vec3 size{part.maximum.x-part.minimum.x,part.maximum.y-part.minimum.y,part.maximum.z-part.minimum.z};
        void* child=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,nullptr);
        const bool valid=child&&field<void*>(child,0x68)==world&&field<int>(child,0x64)==0&&
            field<void*>(child,0x118)&&field<void*>(child,0x120)==rawWorld;
        if(!valid){
            if(child)destroy(world,child);
            release(rawWorld,collision);break;
        }
        // The empty registered wrapper has no body/compound borrowers. Native
        // HPL owns its allocator, vtable and list membership throughout.
        auto* old=field<void*>(child,0x118);const int convexType=5;
        std::memcpy(static_cast<char*>(child)+0x118,&collision,sizeof(collision));
        std::memcpy(static_cast<char*>(child)+0x1c,&convexType,sizeof(convexType));
        std::memcpy(static_cast<char*>(child)+0x70,&nativeVolume,sizeof(nativeVolume));
        reinterpret_cast<void (*)(void*,const Vec3*,const Vec3*,bool)>(imageBase+bvr::retail::native_bounding_volume_set_min_max)(
            static_cast<char*>(child)+0x80,&part.minimum,&part.maximum,true);
        release(rawWorld,old);children.push_back(child);
    }
    if(children.size()==count){
        const ShapeVector vector{children.data(),children.data()+children.size(),children.data()+children.size()};
        if(auto* compound=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&vector)){
            // 741ea0 transfers child wrappers into the compound before calling
            // Newton. A non-null HPL allocation alone does not prove native
            // construction succeeded. Its destructor owns the children even
            // when the raw compound is null; never destroy them twice.
            if(field<void*>(compound,0x118))return compound;
            destroy(world,compound);
            return nullptr;
        }
    }
    // On success the native compound retains all children. Until then this
    // function owns every wrapper, including every partial-construction path.
    for(auto* child:children)destroy(world,child);
    return nullptr;
}
void* createAuthoredWeaponCylinderShape(void* world) {
    static_assert(authoredWeaponCylinder::count>0&&authoredWeaponCylinder::count<=4096);
    return createAuthoredWeaponConvexParts(world,authoredWeaponCylinder::bytes,
        sizeof(authoredWeaponCylinder::bytes),authoredWeaponCylinder::parts,authoredWeaponCylinder::count);
}
void* createAuthoredRevolverRigidShape(void* world,unsigned group) {
    if(group>=authoredRevolverRigid::groupCount)return nullptr;
    const auto& selected=authoredRevolverRigid::groups[group];
    constexpr size_t count=sizeof(authoredRevolverRigid::parts)/sizeof(authoredRevolverRigid::Part);
    if(selected.first>count||selected.count>count-selected.first)return nullptr;
    return createAuthoredWeaponConvexParts(world,authoredRevolverRigid::bytes,
        sizeof(authoredRevolverRigid::bytes),authoredRevolverRigid::parts+selected.first,selected.count);
}
void* createAuthoredShotgunRigidShape(void* world,unsigned group) {
    if(group>=authoredShotgunRigid::groupCount)return nullptr;
    const auto& selected=authoredShotgunRigid::groups[group];
    constexpr size_t count=sizeof(authoredShotgunRigid::parts)/sizeof(authoredShotgunRigid::Part);
    if(selected.first>count||selected.count>count-selected.first)return nullptr;
    return createAuthoredWeaponConvexParts(world,authoredShotgunRigid::bytes,
        sizeof(authoredShotgunRigid::bytes),authoredShotgunRigid::parts+selected.first,selected.count);
}
