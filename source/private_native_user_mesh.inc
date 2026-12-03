// SPDX-License-Identifier: GPL-3.0-or-later
// Synchronous ownership/contact diagnostic; not a production gun collider.
thread_local bool privateSliceQuery=false;
NativeSliceCleanup privateSliceOriginal=nullptr;
unsigned privateSliceCalls=0,privateSliceRejected=0;
unsigned privateSliceCleanup(void* shape,int count,const float* normal,float* points) {
    if(!privateSliceQuery)return privateSliceOriginal(shape,count,normal,points);
    ++privateSliceCalls;bool valid=false;
    const auto result=smallContactSlice(privateSliceOriginal,shape,count,normal,points,valid);
    if(!valid)++privateSliceRejected;
    return result;
}
struct PrivateSliceQueryScope {
    bool previous=privateSliceQuery;
    PrivateSliceQueryScope(){privateSliceQuery=true;}
    ~PrivateSliceQueryScope(){privateSliceQuery=previous;}
};
struct PrivateSliceHook {
    bool valid=true,installed=false;void* target=nullptr;unsigned char original[21]{};
    PrivateSliceHook(HMODULE module) {
        wchar_t option[4]{};
        if(GetEnvironmentVariableW(L"BUNKER_VR_NATIVE_SMALL_SLICE_PROBE",option,4)!=1||option[0]!=L'1')return;
        const unsigned char expected[]{0x48,0x89,0x5c,0x24,0x10,0x4c,0x89,0x44,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
        target=reinterpret_cast<char*>(module)+0x69c50;
        valid=module&&sha256File(modulePath(module))=="c214d87360e0996226478350562af5cb2e9fc36275666c0b852a4670fff9edc9"&&std::memcmp(target,expected,sizeof(expected))==0;
        if(!valid)return;
        std::memcpy(original,target,sizeof(original));privateSliceCalls=privateSliceRejected=0;
        installed=MH_CreateHook(target,reinterpret_cast<void*>(privateSliceCleanup),reinterpret_cast<void**>(&privateSliceOriginal))==MH_OK;
        valid=installed&&MH_EnableHook(target)==MH_OK;
    }
    ~PrivateSliceHook(){
        if(!target)return;
        bool removed=false,restored=false;
        if(installed){removed=MH_DisableHook(target)==MH_OK&&MH_RemoveHook(target)==MH_OK;restored=std::memcmp(target,original,sizeof(original))==0;}
        log("Native private slice cleanup: installed=%d calls=%u rejected=%u removed=%d restored=%d passed=%d",installed,privateSliceCalls,privateSliceRejected,removed,restored,valid&&installed&&privateSliceCalls>0&&privateSliceRejected==0&&removed&&restored);
        privateSliceOriginal=nullptr;
    }
};
struct PrivateUserMeshDescriptor {
    float lower[4],upper[4];int thread,faceCount,stride;
    void* user;const float* vertices;const int* attributes;const int* counts;
    const int* indices;void* objectBody;void* meshBody;
};
static_assert(offsetof(PrivateUserMeshDescriptor,faceCount)==0x24&&
    offsetof(PrivateUserMeshDescriptor,user)==0x30&&sizeof(PrivateUserMeshDescriptor)==0x68);
struct PrivateUserMeshData {
    float vertices[12]{};int indices[4]{0,1,2,3},count=4,attribute=9101;
    const float* positions=vertices;const int* faceIndices=indices;const int* faceCounts=&count;
    const int* faceAttributes=&attribute;int faceCount=1;
    unsigned queries=0,destroyed=0;bool valid=true;
    static void collide(PrivateUserMeshDescriptor* data) {
        if(!data)return;
        data->faceCount=0;auto* self=static_cast<PrivateUserMeshData*>(data->user);
        if(!self)return;
        ++self->queries;
        for(unsigned axis=0;axis<3;++axis)if(!std::isfinite(data->lower[axis])||
            !std::isfinite(data->upper[axis])||data->lower[axis]>data->upper[axis])self->valid=false;
        if(!self->valid||data->thread<0||data->thread>64)return;
        data->faceCount=self->faceCount;data->stride=12;data->vertices=self->positions;
        data->attributes=self->faceAttributes;data->counts=self->faceCounts;data->indices=self->faceIndices;
    }
    static void destroy(void* user) {
        auto* self=static_cast<PrivateUserMeshData*>(user);if(self)++self->destroyed;
    }
};
bool verifyNativeUserMeshWrapper(void* world,unsigned fit) {
    wchar_t option[4]{};
    for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_NATIVE_USER_MESH_PROBE"})
        if(GetEnvironmentVariableW(name,option,4)!=1||option[0]!=L'1')return true;
    if(!bodyProbe||physicsDepth||destructionDepth||!world||!bodyData||!bodyCount)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    PrivateSliceHook sliceHook(module);if(!sliceHook.valid)return false;
    using Make=void* (*)(const void*,const float*,const float*,void*,void (*)(PrivateUserMeshDescriptor*),void*,void (*)(void*),void*,void*,int);
    const auto make=procedure<Make>(module,"NewtonCreateUserMeshCollision");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    const auto box=procedure<void* (*)(const void*,float,float,float,int,const float*)>(module,"NewtonCreateBox");
    const auto hull=procedure<void* (*)(const void*,int,const float*,int,float,int,const float*)>(module,"NewtonCreateConvexHull");
    const auto query=procedure<int (*)(const void*,int,const void*,const float*,const void*,const float*,float*,float*,float*,int)>(module,"NewtonCollisionCollide");
    const auto set=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    const auto get=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
    if(!make||!release||!box||!hull||!query||!set||!get)return false;
    const auto createBox=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box);
    const auto destroyShape=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    const auto destroyBody=reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body);
    const auto setMinMax=reinterpret_cast<void (*)(void*,const Vec3*,const Vec3*,bool)>(imageBase+bvr::retail::native_bounding_volume_set_min_max);
    auto* rawWorld=field<void*>(world,0x240);
    for(unsigned scaleIndex=0;scaleIndex<3;++scaleIndex) {
        const auto shapesBefore=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
        const auto rawBodiesBefore=bodyCount(rawWorld);const float size=scaleIndex?.01f:.2f;
        PrivateUserMeshData data;
        const float points[12]{-size,0,-size,-size,0,size,size,0,size,size,0,-size};
        std::memcpy(data.vertices,points,sizeof(points));
        Vec3 minimum{-size,-.0001f,-size},maximum{size,.0001f,size};
        if(scaleIndex==2) {
            namespace geometry=privateRevolverCollision;
            data.positions=geometry::cylinderVertices;data.faceIndices=geometry::cylinderIndices;
            data.faceCounts=geometry::cylinderCounts;data.faceAttributes=geometry::cylinderAttributes;data.faceCount=geometry::triangleCount;
            minimum={geometry::cylinderLower[0],geometry::cylinderLower[1],geometry::cylinderLower[2]};
            maximum={geometry::cylinderUpper[0],geometry::cylinderUpper[1],geometry::cylinderUpper[2]};
        }
        const Vec3 dimensions{maximum.x-minimum.x,maximum.y-minimum.y,maximum.z-minimum.z};
        const float lower[4]{minimum.x,minimum.y,minimum.z,0},upper[4]{maximum.x,maximum.y,maximum.z,0};
        auto* raw=make(rawWorld,lower,upper,&data,PrivateUserMeshData::collide,nullptr,PrivateUserMeshData::destroy,nullptr,nullptr,9100);
        void* wrapper=raw?createBox(world,&dimensions,nullptr):nullptr;void* body=nullptr;
        bool ownership=false,contacts=false,valid=raw&&wrapper;
        if(valid) {
            valid=field<void*>(wrapper,0x68)==world&&field<int>(wrapper,0x64)==0&&field<void*>(wrapper,0x118)&&
                field<void*>(wrapper,0x120)==rawWorld&&field<uint64_t>(world,0x18)==shapesBefore+1;
            if(valid) {
                auto* old=field<void*>(wrapper,0x118);const int meshType=6;const float volume=0;const unsigned char convex=0;
                std::memcpy(static_cast<char*>(wrapper)+0x118,&raw,sizeof(raw));
                std::memcpy(static_cast<char*>(wrapper)+0x1c,&meshType,sizeof(meshType));
                std::memcpy(static_cast<char*>(wrapper)+0x60,&convex,sizeof(convex));
                std::memcpy(static_cast<char*>(wrapper)+0x70,&volume,sizeof(volume));
                setMinMax(static_cast<char*>(wrapper)+0x80,&minimum,&maximum,true);
                release(rawWorld,old);raw=nullptr;
                const ProbeName name;
                body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,wrapper,0.f);
                auto* rawBody=body?field<void*>(body,0x2b8):nullptr;
                ownership=rawBody&&bodyData(rawBody)==body&&field<void*>(body,0x128)==world&&
                    field<void*>(body,0x130)==wrapper&&field<int>(wrapper,0x64)==1&&
                    bodyCount(rawWorld)==rawBodiesBefore+1&&field<uint64_t>(world,0x28)==bodiesBefore+1;
                valid=valid&&ownership;
                const float side=scaleIndex==2?.003f:size/2;
                auto* cube=valid?box(rawWorld,side,side,side,9102,nullptr):nullptr;
                contacts=cube!=nullptr;
                if(cube&&scaleIndex==2) {
                    void* rounds[5]{};unsigned clear=0,blocked=0,solid=0;
                    for(unsigned i=0;i<5;++i) {
                        const auto& section=privateRevolverCollision::roundSections[i];
                        rounds[i]=hull(rawWorld,section.count,section.vertices,12,0,9300+int(i),nullptr);
                        if(!rounds[i])contacts=false;
                    }
                    const Matrix chambers[6]{revolverChamber0Rest,revolverChamber1Rest,revolverChamber2Rest,revolverChamber3Rest,revolverChamber4Rest,revolverChamber5Rest};
                    auto nativeMatrix=[](const Matrix& pose,float (&out)[16]){for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)out[c*4+r]=pose.m[r*4+c];};
                    for(unsigned moved=0;moved<2&&contacts;++moved) {
                        Matrix worldPose=identity();
                        if(moved){worldPose.m[0]=worldPose.m[10]=0;worldPose.m[2]=1;worldPose.m[8]=-1;worldPose.m[3]=.31f;worldPose.m[7]=.27f;worldPose.m[11]=-.43f;}
                        float nativePose[16]{},actual[16]{};nativeMatrix(worldPose,nativePose);set(rawBody,nativePose);get(rawBody,actual);
                        for(unsigned i=0;i<16;++i)contacts=contacts&&std::fabs(actual[i]-nativePose[i])<1e-6f;
                        auto overlap=[&](void* shape,const Matrix& pose){float matrix[16]{},positions[48]{},normals[48]{},depths[16]{};nativeMatrix(pose,matrix);
                            PrivateSliceQueryScope scoped;
                            const int count=query(rawWorld,16,shape,matrix,field<void*>(wrapper,0x118),actual,positions,normals,depths,0);
                            if(count<0||count>16)contacts=false;
                            return count;};
                        for(const auto& chamber:chambers) {
                            for(float depth:{.06f,.0493561514f,.033f,.0493561514f/3}) {
                                Matrix pose=chamber;pose.m[3]+=depth;pose=multiply(worldPose,pose);int count=0;
                                for(auto* round:rounds)count+=overlap(round,pose);
                                if(count==0)++clear;else contacts=false;
                            }
                            Matrix wrong=chamber;wrong.m[3]+=.0493561514f/3;wrong.m[7]+=.01f;wrong=multiply(worldPose,wrong);int count=0;
                            for(auto* round:rounds)count+=overlap(round,wrong);
                            if(count>0)++blocked;else contacts=false;
                        }
                        for(unsigned i=0;i<3;++i) {
                            const auto* point=privateRevolverCollision::metalControls+3*i;
                            Matrix pose=identity();pose.m[3]=point[0];pose.m[7]=point[1];pose.m[11]=point[2];
                            const int count=overlap(cube,multiply(worldPose,pose));
                            log("Native private cylinder metal: fit=%u moved=%u control=%u contacts=%d",fit,moved,i,count);
                            if(count>0)++solid;else contacts=false;
                        }
                    }
                    for(auto* round:rounds)if(round)release(rawWorld,round);
                    contacts=contacts&&clear==48&&blocked==12&&solid==6;
                    log("Native private cylinder contacts: fit=%u clear=%u blocked=%u metal=%u passed=%d",fit,clear,blocked,solid,contacts);
                    release(rawWorld,cube);
                }else if(cube) {
                    for(unsigned moved=0;moved<2;++moved) {
                        float pose[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
                        if(moved){pose[0]=pose[10]=0;pose[2]=-1;pose[8]=1;pose[12]=.31f;pose[13]=.27f;pose[14]=-.43f;}
                        set(rawBody,pose);float actual[16]{};get(rawBody,actual);
                        for(unsigned i=0;i<16;++i)contacts=contacts&&std::fabs(actual[i]-pose[i])<1e-6f;
                        for(unsigned outside=0;outside<2;++outside) {
                            float cubePose[16]{};std::memcpy(cubePose,pose,sizeof(pose));
                            cubePose[13]+=size/10;if(outside)cubePose[12]+=3*size;
                            float positions[48]{},normals[48]{},depths[16]{};
                            PrivateSliceQueryScope scoped;
                            const int count=query(rawWorld,16,cube,cubePose,field<void*>(wrapper,0x118),actual,positions,normals,depths,0);
                            contacts=contacts&&count>=0&&count<=16&&((count>0)==(outside==0));
                        }
                    }
                    release(rawWorld,cube);
                }
                valid=valid&&contacts&&data.valid&&data.queries>=4;
            }
        }
        if(raw)release(rawWorld,raw);
        if(body){destroyBody(world,body);wrapper=nullptr;}
        if(wrapper)destroyShape(world,wrapper);
        const bool balanced=field<uint64_t>(world,0x18)==shapesBefore&&field<uint64_t>(world,0x28)==bodiesBefore&&bodyCount(rawWorld)==rawBodiesBefore;
        valid=valid&&balanced&&data.destroyed==1;
        log("Native private user mesh: fit=%u scale=%u ownership=%d contacts=%d callbacks=%u destroyed=%u balanced=%d passed=%d",fit,scaleIndex,ownership,contacts,data.queries,data.destroyed,balanced,valid);
        if(!valid)return false;
    }
    return true;
}
