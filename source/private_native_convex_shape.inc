// SPDX-License-Identifier: GPL-3.0-or-later
// Private synchronous HPL ownership probe. Not a production gun collider.
// Contract/evidence: audit/plan-1.1.0/gun-solid-collision-impact.json.
bool verifyNativeConvexWrapper(void* world,unsigned fit) {
    wchar_t option[4]{};
    for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_NATIVE_CONVEX_PROBE"})
        if(GetEnvironmentVariableW(name,option,4)!=1||option[0]!=L'1')return true;
    if(!bodyProbe||physicsDepth||destructionDepth||!world||!support||!bodyData||!bodyCount)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto createHull=procedure<void* (*)(const void*,int,const float*,int,float,int,const float*)>(module,"NewtonCreateConvexHull");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    const auto volume=procedure<float (*)(const void*)>(module,"NewtonConvexCollisionCalculateVolume");
    if(!createHull||!release||!volume)return false;
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    const auto createBox=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box);
    const auto setMinMax=reinterpret_cast<void (*)(void*,const Vec3*,const Vec3*,bool)>(imageBase+bvr::retail::native_bounding_volume_set_min_max);
    const Vec3 minimum{-.041f,.013f,-.007f},maximum{.019f,.037f,.011f};
    const Vec3 dimensions{.060f,.024f,.018f};
    const float expectedVolume=.060f*.024f*.018f;
    float vertices[24]{};
    for(unsigned i=0;i<8;++i){vertices[3*i]=(i&1)?maximum.x:minimum.x;vertices[3*i+1]=(i&2)?maximum.y:minimum.y;vertices[3*i+2]=(i&4)?maximum.z:minimum.z;}
    auto* newtonWorld=field<void*>(world,0x240);
    for(unsigned route=0;route<2;++route) {
        const auto shapesBefore=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
        const auto rawBodiesBefore=bodyCount(newtonWorld);
        void* wrapper=nullptr;void* root=nullptr;void* body=nullptr;
        auto* collision=createHull(newtonWorld,8,vertices,12,1e-6f,9001,nullptr);
        bool valid=collision!=nullptr,geometry=false,ownership=false;
        if(collision)wrapper=createBox(world,&dimensions,nullptr);
        if(wrapper) {
            valid=valid&&field<void*>(wrapper,0x68)==world&&field<int>(wrapper,0x1c)==1&&
                field<int>(wrapper,0x64)==0&&field<void*>(wrapper,0x118)&&field<void*>(wrapper,0x120)==newtonWorld&&
                field<uint64_t>(world,0x18)==shapesBefore+1;
            if(valid) {
                // Replace before any body or compound borrows this registered
                // wrapper. Keep its native vtable, allocator and owner list.
                auto* old=field<void*>(wrapper,0x118);
                const int convexType=5;const float nativeVolume=volume(collision);
                std::memcpy(static_cast<char*>(wrapper)+0x118,&collision,sizeof(collision));
                std::memcpy(static_cast<char*>(wrapper)+0x1c,&convexType,sizeof(convexType));
                std::memcpy(static_cast<char*>(wrapper)+0x70,&nativeVolume,sizeof(nativeVolume));
                setMinMax(static_cast<char*>(wrapper)+0x80,&minimum,&maximum,true);
                release(newtonWorld,old);collision=nullptr;root=wrapper;
                geometry=std::isfinite(nativeVolume)&&std::fabs(nativeVolume-expectedVolume)<expectedVolume*1e-4f;
                const float expectedMin[3]{minimum.x,minimum.y,minimum.z},expectedMax[3]{maximum.x,maximum.y,maximum.z};
                auto* raw=field<void*>(wrapper,0x118);
                for(unsigned axis=0;axis<3;++axis) {
                    float direction[4]{},point[4]{};direction[axis]=1;support(raw,direction,point);
                    geometry=geometry&&std::fabs(point[axis]-expectedMax[axis])<1e-6f;
                    direction[axis]=-1;support(raw,direction,point);
                    geometry=geometry&&std::fabs(point[axis]-expectedMin[axis])<1e-6f;
                    geometry=geometry&&std::fabs(field<float>(wrapper,0x80+0x7c+axis*4)-expectedMin[axis])<1e-6f&&
                        std::fabs(field<float>(wrapper,0x80+0x70+axis*4)-expectedMax[axis])<1e-6f;
                }
                valid=valid&&geometry;
                if(valid&&route) {
                    void* child[1]{wrapper};const ShapeVector vector{child,child+1,child+1};
                    root=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&vector);
                    if(!root){root=wrapper;valid=false;}
                }
                if(valid) {
                    const ProbeName name;
                    body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,root,.25f);
                    if(body) {
                        auto* rawBody=field<void*>(body,0x2b8);
                        ownership=rawBody&&bodyData(rawBody)==body&&field<void*>(body,0x128)==world&&
                            field<void*>(body,0x130)==root&&field<int>(root,0x64)==1&&
                            bodyCount(newtonWorld)==rawBodiesBefore+1&&field<uint64_t>(world,0x28)==bodiesBefore+1;
                        float extent[3]{dimensions.x,dimensions.y,dimensions.z};
                        Matrix pose=identity();pose.m[3]=123.f;pose.m[7]=234.f;pose.m[11]=345.f;
                        valid=valid&&ownership&&configureBody(body,rawBody,extent,pose,false);
                        reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,body);
                        body=nullptr;root=nullptr;wrapper=nullptr;
                    }else valid=false;
                }
            }
        }else valid=false;
        if(collision)release(newtonWorld,collision);
        if(root)destroy(world,root);
        else if(wrapper)destroy(world,wrapper);
        const bool balanced=field<uint64_t>(world,0x18)==shapesBefore&&field<uint64_t>(world,0x28)==bodiesBefore&&
            bodyCount(newtonWorld)==rawBodiesBefore;
        log("Native private convex wrapper: fit=%u route=%u geometry=%d ownership=%d balanced=%d passed=%d",fit,route,geometry,ownership,balanced,valid&&balanced);
        if(!valid||!balanced)return false;
    }
    return true;
}
