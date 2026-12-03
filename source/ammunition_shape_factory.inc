// SPDX-License-Identifier: GPL-3.0-or-later
// Included at the existing owner-thread native round factory boundary.
// Only compiled, validated source streams reach this callback. The exact DLL
// reads this immutable buffer synchronously; no engine pointer is retained.
// Both callers provide immutable, fingerprinted compiled streams. The native
// deserializer executes synchronously on the admitted owner thread. Roundtrip
// comparison also rejects a cache-key collision with different live geometry.
void* loadVerifiedNativeHull(void* rawWorld,const unsigned char* bytes,size_t size,bool weaponTranslation=false) {
    nativeHullStream::Layout layout;
    if(!rawWorld||!nativeHullStream::validate(bytes,size,layout,weaponTranslation))return nullptr;
    const auto module=GetModuleHandleW(L"Newton.dll");
    using Read=void (*)(void*,void*,int);using Write=void (*)(void*,const void*,int);
    const auto load=procedure<void* (*)(const void*,Read,void*)>(module,"NewtonCreateCollisionFromSerialization");
    const auto save=procedure<void (*)(const void*,const void*,Write,void*)>(module,"NewtonCollisionSerialize");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    if(!load||!save||!release)return nullptr;
    nativeHullStream::Reader reader{bytes,size};
    const auto read=+[](void* handle,void* destination,int count){
        auto& r=*static_cast<nativeHullStream::Reader*>(handle);
        if(r.copy(destination,count))return;
        // Contract rejection, never read past the validated immutable stream.
        // In particular a native end-marker scan always receives its terminator.
        if(destination&&count>0&&count<=65536){std::memset(destination,0,size_t(count));if(count==4)std::memcpy(destination," end",4);}
    };
    auto* result=load(rawWorld,read,&reader);if(!result)return nullptr;
    nativeHullStream::VerificationWriter verification{bytes,size};
    const auto write=+[](void* handle,const void* source,int count){
        static_cast<nativeHullStream::VerificationWriter*>(handle)->compare(source,count);
    };
    save(rawWorld,result,write,&verification);
    // Cache keys are not identities. A CRC collision must fail closed instead
    // of binding a cached different geometry to an HPL wrapper.
    if(reader.failed||reader.cursor!=size||!verification.complete()){release(rawWorld,result);return nullptr;}
    return result;
}
void* createSourceMetreNativeHull(void* rawWorld,unsigned profileIndex,unsigned sectionIndex,
                                 const authoredAmmunition::Section& section,const float* points) {
    const auto* seed=authoredNativeHulls::get(profileIndex,sectionIndex);
    nativeHullStream::Layout layout;
    if(!seed||!nativeHullStream::validate(seed->bytes,seed->size,layout)||layout.vertices!=seed->vertices)return nullptr;
    std::vector<unsigned char> bytes(seed->bytes,seed->bytes+seed->size);
    for(unsigned i=0;i<layout.vertices;++i){
        const auto source=seed->sourceIndices[i];
        if(source>=section.count||std::memcmp(seed->bytes+124+i*16,section.vertices+3*source,12))return nullptr;
        std::memcpy(bytes.data()+124+i*16,points+3*source,12);
    }
    const auto key=nativeHullStream::contentKey(bytes.data(),bytes.size());
    std::memcpy(bytes.data()+4,&key,4);std::memcpy(bytes.data()+16,&key,4);
    if(!nativeHullStream::validate(bytes.data(),bytes.size(),layout))return nullptr;
    return loadVerifiedNativeHull(rawWorld,bytes.data(),bytes.size());
}
void* createAuthoredAmmunitionShape(void* world,unsigned profileIndex,const Matrix& modelToBody) {
    if(!world||profileIndex>=authoredAmmunition::profileCount||physicsDepth||destructionDepth||!rigidMatrix(modelToBody))return nullptr;
    const auto& profile=authoredAmmunition::profiles[profileIndex];
    if(!profile.sectionCount||profile.sectionCount>16)return nullptr;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto hull=procedure<void* (*)(const void*,int,const float*,int,float,int,const float*)>(module,"NewtonCreateConvexHull");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    const auto volume=procedure<float (*)(const void*)>(module,"NewtonConvexCollisionCalculateVolume");
    if(!hull||!release||!volume)return nullptr;
    auto* rawWorld=field<void*>(world,0x240);void* children[16]{};unsigned made=0;
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    for(unsigned i=0;i<profile.sectionCount;++i) {
        const auto& section=profile.sections[i];
        if(section.count<4||section.count>256)break;
        float points[256*3]{};Vec3 minimum{},maximum{};bool finitePoints=true;
        for(unsigned p=0;p<section.count;++p) {
            const Vec3 source{section.vertices[3*p],section.vertices[3*p+1],section.vertices[3*p+2]};
            const auto point=transform(modelToBody,source);if(!finite(point)){finitePoints=false;break;}
            points[3*p]=point.x;points[3*p+1]=point.y;points[3*p+2]=point.z;
            if(!p)minimum=maximum=point;
            else {minimum.x=std::min(minimum.x,point.x);minimum.y=std::min(minimum.y,point.y);minimum.z=std::min(minimum.z,point.z);
                maximum.x=std::max(maximum.x,point.x);maximum.y=std::max(maximum.y,point.y);maximum.z=std::max(maximum.z,point.z);}
        }
        if(!finitePoints)break;
        const Vec3 size{maximum.x-minimum.x,maximum.y-minimum.y,maximum.z-minimum.z};
        auto* collision=profileIndex<2?hull(rawWorld,int(section.count),points,12,0,9500+int(profileIndex)*32+int(i),nullptr):
            createSourceMetreNativeHull(rawWorld,profileIndex,i,section,points);
        if(!collision)break;
        void* child=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,nullptr);
        bool valid=child&&field<void*>(child,0x68)==world&&field<int>(child,0x64)==0&&field<void*>(child,0x118)&&field<void*>(child,0x120)==rawWorld;
        const float nativeVolume=volume(collision);valid=valid&&std::isfinite(nativeVolume)&&nativeVolume>0;
        if(valid) {
            auto* old=field<void*>(child,0x118);const int type=5;
            std::memcpy(static_cast<char*>(child)+0x118,&collision,sizeof(collision));collision=nullptr;
            std::memcpy(static_cast<char*>(child)+0x1c,&type,sizeof(type));
            std::memcpy(static_cast<char*>(child)+0x70,&nativeVolume,sizeof(nativeVolume));
            reinterpret_cast<void (*)(void*,const Vec3*,const Vec3*,bool)>(imageBase+bvr::retail::native_bounding_volume_set_min_max)(static_cast<char*>(child)+0x80,&minimum,&maximum,true);
            release(rawWorld,old);children[made++]=child;
        }else if(child)destroy(world,child);
        if(collision)release(rawWorld,collision);
        if(!valid)break;
    }
    if(made==profile.sectionCount){
        const ShapeVector vector{children,children+made,children+made};
        if(auto* root=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&vector))return root;
    }
    for(unsigned i=0;i<made;++i)destroy(world,children[i]);return nullptr;
}
