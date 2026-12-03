// SPDX-License-Identifier: GPL-3.0-or-later
// Adopt one already-created Newton user mesh into the verified HPL world.
// Consumes raw on every path; the native collision owns its userdata. Only
// owner-idle callers with verified world/matrix/asset provenance reach here.
namespace {
void* adoptNativeStaticMeshBody129(void* world,void* raw,const Vec3& lower,const Vec3& upper,
    const char* bodyName,void (*release)(const void*,const void*)) {
    auto* rawWorld=field<void*>(world,0x240);
    const Vec3 size=subtract(upper,lower);
    auto* wrapper=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,nullptr);
    if(!wrapper){release(rawWorld,raw);return nullptr;}
    const bool fresh=field<void*>(wrapper,0x68)==world&&field<int>(wrapper,0x64)==0&&
        field<void*>(wrapper,0x118)&&field<void*>(wrapper,0x120)==rawWorld;
    if(!fresh){release(rawWorld,raw);reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,wrapper);return nullptr;}
    auto* old=field<void*>(wrapper,0x118);const int type=6;const unsigned char convex=0;const float volume=0;
    std::memcpy(static_cast<char*>(wrapper)+0x118,&raw,sizeof(raw));
    std::memcpy(static_cast<char*>(wrapper)+0x1c,&type,sizeof(type));
    std::memcpy(static_cast<char*>(wrapper)+0x60,&convex,sizeof(convex));
    std::memcpy(static_cast<char*>(wrapper)+0x70,&volume,sizeof(volume));
    reinterpret_cast<void (*)(void*,const Vec3*,const Vec3*,bool)>(imageBase+bvr::retail::native_bounding_volume_set_min_max)(static_cast<char*>(wrapper)+0x80,&lower,&upper,true);
    release(rawWorld,old);
    ProbeName name;std::strcpy(name.text,bodyName);name.length=std::strlen(name.text);
    auto* body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,wrapper,0.f);
    if(!body){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,wrapper);return nullptr;}
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::scriptable_set_saved)(body,false); // unsaved
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_character_collision)(body,false); // no character collision
    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_gravity)(body,false); // static, no gravity
    // Owned representation only. Native731dc0 requires both226 gates for
    // impact/slide material effects. This field is not a collision filter.
    static_cast<unsigned char*>(body)[0x226]=0;
    return body;
}
}
