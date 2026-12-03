// SPDX-License-Identifier: GPL-3.0-or-later
// Explicit private native fixture only; no permission, save or gameplay claim.
bool verifyPrivateAmmunitionHull(void* collision,const authoredAmmunition::Section& section,
                                  const Matrix& modelToBody,double& vertexError,double& outside) {
    using Visitor=void (*)(void*,int,const float*,int);
    const auto visit=procedure<void (*)(const void*,const float*,Visitor,void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionForEachPolygonDo");
    if(!collision||!visit)return false;
    struct Sample {bool valid=true;std::vector<std::vector<Vec3>> faces;};Sample sample;
    const auto collect=+[](void* user,int count,const float* points,int){
        auto& sample=*static_cast<Sample*>(user);
        if(!sample.valid||!points||count<3||count>256||sample.faces.size()>=1024){sample.valid=false;return;}
        std::vector<Vec3> face;face.reserve(unsigned(count));
        for(int i=0;i<count;++i){Vec3 p{points[3*i],points[3*i+1],points[3*i+2]};if(!finite(p)){sample.valid=false;return;}face.push_back(p);}
        sample.faces.push_back(face);
    };
    const auto unit=identity();visit(collision,unit.m,collect,&sample);
    if(!sample.valid||sample.faces.empty())return false;
    std::vector<Vec3> source;source.reserve(section.count);
    for(unsigned i=0;i<section.count;++i){
        auto p=transform(modelToBody,{section.vertices[3*i],section.vertices[3*i+1],section.vertices[3*i+2]});
        source.push_back(p);
    }
    std::vector<convex::Vec> vertices;
    for(const auto& face:sample.faces){
        // Native output vertices must be original inputs, proving its convex
        // hull cannot exceed the source hull (within the explicit tolerance).
        for(const auto& p:face){
            double nearest=1;
            for(const auto& q:source){const double x=double(p.x)-q.x,y=double(p.y)-q.y,z=double(p.z)-q.z;nearest=std::min(nearest,x*x+y*y+z*z);}
            vertexError=std::max(vertexError,std::sqrt(nearest));
            const auto same=[&](convex::Vec q){return q.x==p.x&&q.y==p.y&&q.z==p.z;};
            if(std::find_if(vertices.begin(),vertices.end(),same)==vertices.end())vertices.push_back({p.x,p.y,p.z});
        }
    }
    for(const auto p:source){
        double distance=0;const bool contained=convex::pointWithinHull(vertices,{p.x,p.y,p.z},2e-7,distance);
        outside=std::max(outside,distance);if(!contained)return false;
    }
    return vertexError<=2e-7&&outside<=2e-7;
}
bool verifyPrivateAmmunitionProfiles(void* world,unsigned fit) {
    wchar_t flag[4]{};
    for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_NATIVE_USER_MESH_PROBE"})
        if(GetEnvironmentVariableW(name,flag,4)!=1||flag[0]!=L'1')return true;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    if(!getMass||!getCOM)return false;
    auto* rawWorld=field<void*>(world,0x240);
    for(unsigned profileIndex=0;profileIndex<authoredAmmunition::profileCount;++profileIndex)for(unsigned centered=0;centered<2;++centered){
        const auto& profile=authoredAmmunition::profiles[profileIndex];
        const auto shapesBefore=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
        const auto rawBefore=bodyCount(rawWorld);
        Matrix modelToBody=identity();if(centered){modelToBody.m[3]=-profile.center[0];modelToBody.m[7]=-profile.center[1];modelToBody.m[11]=-profile.center[2];}
        auto* root=createAuthoredAmmunitionShape(world,profileIndex,modelToBody);
        bool valid=root&&field<int>(root,0x1c)==7&&field<uint64_t>(world,0x18)==shapesBefore+profile.sectionCount+1;
        double vertexError=0,outside=0;float minimum[3]{1,1,1},maximum[3]{-1,-1,-1};
        if(valid){
            const auto begin=field<uintptr_t>(root,0x128),end=field<uintptr_t>(root,0x130);
            valid=begin&&end>=begin&&end-begin==profile.sectionCount*sizeof(void*);
            for(unsigned i=0;valid&&i<profile.sectionCount;++i){
                void* child=reinterpret_cast<void**>(begin)[i];const auto& section=profile.sections[i];
                valid=child&&field<void*>(child,0x68)==world&&field<int>(child,0x1c)==5&&
                    verifyPrivateAmmunitionHull(field<void*>(child,0x118),section,modelToBody,vertexError,outside);
                for(unsigned p=0;p<section.count;++p){
                    const auto q=transform(modelToBody,{section.vertices[3*p],section.vertices[3*p+1],section.vertices[3*p+2]});
                    const float v[3]{q.x,q.y,q.z};for(unsigned a=0;a<3;++a){minimum[a]=std::min(minimum[a],v[a]);maximum[a]=std::max(maximum[a],v[a]);}
                }
            }
            for(unsigned a=0;a<3;++a)valid=valid&&std::fabs(field<float>(root,0x80+0x7c+a*4)-minimum[a])<1e-6f&&std::fabs(field<float>(root,0x80+0x70+a*4)-maximum[a])<1e-6f;
        }
        void* body=nullptr;bool ownership=false;
        if(valid){
            const ProbeName name;body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,root,profile.mass);
            auto* raw=body?field<void*>(body,0x2b8):nullptr;float mass=0,inertia[3]{},com[4]{};
            if(raw){getMass(raw,&mass,&inertia[0],&inertia[1],&inertia[2]);getCOM(raw,com);}
            ownership=raw&&bodyData(raw)==body&&field<void*>(body,0x130)==root&&field<int>(root,0x64)==1;
            valid=ownership&&std::isfinite(mass)&&std::fabs(mass-profile.mass)<1e-7f;
            for(unsigned a=0;a<3;++a)valid=valid&&std::isfinite(inertia[a])&&inertia[a]>0&&std::isfinite(com[a])&&com[a]>=minimum[a]-1e-6f&&com[a]<=maximum[a]+1e-6f;
        }
        if(body){reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,body);root=nullptr;}
        else if(root){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,root);root=nullptr;}
        const bool balanced=field<uint64_t>(world,0x18)==shapesBefore&&field<uint64_t>(world,0x28)==bodiesBefore&&bodyCount(rawWorld)==rawBefore;
        log("Native authored ammunition profile: fit=%u profile=%u centered=%u sections=%u sourceVertexError=%g sourceOutside=%g ownership=%d balanced=%d passed=%d",fit,profileIndex,centered,profile.sectionCount,vertexError,outside,ownership,balanced,valid&&balanced);
        if(!valid||!balanced)return false;
    }
    return true;
}
