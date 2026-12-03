// SPDX-License-Identifier: GPL-3.0-or-later
// Authored recoverable-round collider; private ownership/save diagnostics below.
#include "ammunition_shape_factory.inc"
#include "private_ammunition_profiles.inc"
void* privateRevolverRoundShape(void* world,const Matrix& roundToBody) {
    return createAuthoredAmmunitionShape(world,0,roundToBody);
}
bool verifyPrivateRoundShape(void* world,unsigned fit) {
    wchar_t flag[4]{};
    for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_NATIVE_USER_MESH_PROBE"})
        if(GetEnvironmentVariableW(name,flag,4)!=1||flag[0]!=L'1')return true;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    if(!getMass||!getCOM)return false;
    auto* rawWorld=field<void*>(world,0x240);
    for(unsigned centered=0;centered<2;++centered) {
        const auto shapesBefore=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
        const auto rawBefore=bodyCount(rawWorld);
        Matrix roundToBody=identity();
        if(centered){roundToBody.m[3]=-privateRevolverCollision::roundBodyCenter[0];roundToBody.m[7]=-privateRevolverCollision::roundBodyCenter[1];roundToBody.m[11]=-privateRevolverCollision::roundBodyCenter[2];}
        auto* root=privateRevolverRoundShape(world,roundToBody);
        bool valid=root&&field<int>(root,0x1c)==7&&field<uint64_t>(world,0x18)==shapesBefore+6;
        void* body=nullptr;bool ownership=false,boundsValid=valid;
        if(valid) {
            float minimum[3]{1,1,1},maximum[3]{-1,-1,-1};
            for(const auto& section:privateRevolverCollision::roundSections)for(int i=0;i<section.count;++i) {
                const auto p=transform(roundToBody,{section.vertices[3*i],section.vertices[3*i+1],section.vertices[3*i+2]});
                const float values[3]{p.x,p.y,p.z};for(unsigned a=0;a<3;++a){minimum[a]=std::min(minimum[a],values[a]);maximum[a]=std::max(maximum[a],values[a]);}
            }
            for(unsigned a=0;a<3;++a)boundsValid=boundsValid&&std::fabs(field<float>(root,0x80+0x7c+a*4)-minimum[a])<1e-6f&&std::fabs(field<float>(root,0x80+0x70+a*4)-maximum[a])<1e-6f;
            const ProbeName name;body=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,root,.012f);
            auto* raw=body?field<void*>(body,0x2b8):nullptr;
            float mass=0,ix=0,iy=0,iz=0,com[4]{};
            if(raw){getMass(raw,&mass,&ix,&iy,&iz);getCOM(raw,com);}
            ownership=raw&&bodyData(raw)==body&&field<void*>(body,0x130)==root&&field<int>(root,0x64)==1;
            valid=valid&&boundsValid&&ownership&&std::isfinite(mass)&&std::fabs(mass-.012f)<1e-7f&&
                std::isfinite(ix)&&std::isfinite(iy)&&std::isfinite(iz)&&ix>0&&iy>0&&iz>0;
            for(unsigned i=0;i<3;++i)valid=valid&&std::isfinite(com[i])&&com[i]>=minimum[i]-1e-6f&&com[i]<=maximum[i]+1e-6f;
        }
        if(body){reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,body);root=nullptr;}
        if(root)reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,root);
        const bool balanced=field<uint64_t>(world,0x18)==shapesBefore&&field<uint64_t>(world,0x28)==bodiesBefore&&bodyCount(rawWorld)==rawBefore;
        log("Native private round compound: fit=%u centered=%u children=5 bounds=%d ownership=%d balanced=%d passed=%d",fit,centered,boundsValid,ownership,balanced,valid&&balanced);
        if(!valid||!balanced)return false;
    }
    return true;
}
bool privateRoundCollisionMatches(void* shape,const void* actual) {
    auto* expected=field<void*>(shape,0x118);
    if(!actual||!expected)return false;
    if(actual==expected)return true;
    // Newton clones compound collision instances on body assignment (5eaa0).
    // Compare the complete copied polygon geometry, not pointer identity or
    // merely an enclosing box. Callers validate exact generated ammo ownership
    // first, or own the explicitly created private fixture shapes themselves.
    if(field<int>(shape,0x1c)!=7)return false;
    struct Snapshot {bool valid=true;std::vector<std::vector<float>> faces;};
    using Visitor=void (*)(void*,int,const float*,int);
    const auto visit=procedure<void (*)(const void*,const float*,Visitor,void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionForEachPolygonDo");
    if(!visit)return false;
    const auto collect=+[](void* user,int count,const float* points,int){
        auto& result=*static_cast<Snapshot*>(user);
        if(!result.valid||!points||count<3||count>256||result.faces.size()>=1024){result.valid=false;return;}
        std::vector<std::vector<float>> vertices;
        for(int i=0;i<count;++i){
            std::vector<float> vertex{points[3*i],points[3*i+1],points[3*i+2]};
            for(const auto x:vertex)if(!std::isfinite(x)){result.valid=false;return;}
            vertices.push_back(vertex);
        }
        std::sort(vertices.begin(),vertices.end());std::vector<float> face;
        for(const auto& vertex:vertices)face.insert(face.end(),vertex.begin(),vertex.end());
        result.faces.push_back(face);
    };
    Snapshot a,b;const Matrix unit=identity();visit(expected,unit.m,collect,&a);visit(actual,unit.m,collect,&b);
    if(!a.valid||!b.valid||a.faces.empty()||a.faces.size()!=b.faces.size())return false;
    std::sort(a.faces.begin(),a.faces.end());std::sort(b.faces.begin(),b.faces.end());
    return a.faces==b.faces;
}
bool nativeRoundSaveProbeEnabled() {
    wchar_t flag[4]{};
    for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_NATIVE_ROUND_SAVE_PROBE"})
        if(GetEnvironmentVariableW(name,flag,4)!=1||flag[0]!=L'1')return false;
    return true;
}
bool nativeRoundPhysicsAvailable(){return physicsReady;}
int inspectNativeRoundShape(uint64_t epoch,void* world,void* body,void* owner,bool replace,int* profileOut=nullptr) {
    if(profileOut)*profileOut=-1;
    const auto* state=scriptLifecycle();const bool diagnostic=nativeRoundSaveProbeEnabled();
    const auto reject=[&](unsigned stage){
        static uint64_t loggedEpoch=0;static unsigned logged=0;
        if(loggedEpoch!=epoch){loggedEpoch=epoch;logged=0;}
        if(diagnostic&&stage<16&&!(logged&(1u<<stage))){logged|=1u<<stage;
            log("Native private round shape rejected: stage=%u physicsReady=%d physicsDepth=%u destructionDepth=%u scriptScope=%llu state=%d entered=%d ready=%d handoff=%d worldReady=%d",stage,physicsReady,unsigned(physicsDepth),unsigned(destructionDepth),static_cast<unsigned long long>(scriptExecutionScope()),state!=nullptr,state?int(state->entered):0,state?int(state->ready):0,state?int(state->handoff):0,state?bvr_world_ready(state):0);}
        return -100-int(stage);
    };
    // Native entity construction runs inside load/update scripts, including
    // before VR's gameplay handoff. It never authorizes input or keeps a lease.
    // Validate the fresh native map and every borrowed owner below instead of
    // requiring presentation readiness. Production gameplay gates are unchanged.
    if(!physicsReady||physicsDepth||destructionDepth||!scriptExecutionScope()||!state||state->epoch!=epoch||!world||!body||!owner)return reject(1);
    void* global=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);if(!global)return reject(2);
    void* map=field<void*>(global,0x3f8);if(!map){void* handler=field<void*>(global,0x178);if(handler)map=field<void*>(handler,0x258);}
    if(!map||field<void*>(map,0x378)!=world||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))return reject(3);
    if(field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(body,0x128)!=world||field<void*>(body,0x2c0)!=field<void*>(world,0x240))return reject(4);
    auto* raw=field<void*>(body,0x2b8);
    if(!raw||bodyData(raw)!=body||reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(body)!=owner)return reject(5);
    const auto ownerID=copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140);
    if(reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&ownerID)!=owner||field<uint8_t>(owner,0x610))return reject(6);
    // GetFileName's registered native getter55280 returns owner+120. MSVC
    // string length/capacity and exact mod-owned file are checked only after
    // fresh native owner resolution. No original game pickup is broadened.
    const auto length=field<uint64_t>(owner,0x130),capacity=field<uint64_t>(owner,0x138);
    if(!length||capacity<length||capacity>1048576)return reject(11);
    const auto* file=capacity<16?static_cast<const char*>(owner)+0x120:field<const char*>(owner,0x120);
    if(!file)return reject(11);
    unsigned profileIndex=authoredAmmunition::profileCount;
    for(unsigned i=0;i<authoredAmmunition::profileCount;++i) {
        const auto& candidate=authoredAmmunition::profiles[i];
        if(length==candidate.fileLength&&!std::memcmp(file,candidate.file,candidate.fileLength)){profileIndex=i;break;}
    }
    if(profileIndex>=authoredAmmunition::profileCount)return reject(11);
    const auto& profile=authoredAmmunition::profiles[profileIndex];
    auto* shape=field<void*>(body,0x130);
    if(!shape||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape))||field<void*>(shape,0x68)!=world||!privateRoundCollisionMatches(shape,bodyCollision(raw)))return reject(7);
    const int before=field<int>(shape,0x1c);const auto bodyID=copyEntityIdentity(static_cast<unsigned char*>(body)+0x30);
    Matrix modelToBody=identity();modelToBody.m[3]=-profile.center[0];modelToBody.m[7]=-profile.center[1];modelToBody.m[11]=-profile.center[2];
    if(before==7) {
        // A compound tag/bounding box is not proof of the authored profile.
        // Compare complete native polygon geometry against a fresh owned
        // source shape, then release only that temporary. No pointer cache.
        auto* expected=createAuthoredAmmunitionShape(world,profileIndex,modelToBody);
        if(!expected)return reject(12);
        const bool matches=privateRoundCollisionMatches(expected,bodyCollision(raw));
        reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,expected);
        if(!matches)return reject(12);
    }
    if(replace&&before==1) {
        const Vec3 size=field<Vec3>(shape,0x10);
        if(std::fabs(size.x-profile.size[0])>1e-7f||std::fabs(size.y-profile.size[1])>1e-7f||std::fabs(size.z-profile.size[2])>1e-7f)return reject(8);
        auto* next=createAuthoredAmmunitionShape(world,profileIndex,modelToBody);if(!next)return reject(9);
        const auto module=GetModuleHandleW(L"Newton.dll");
        const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
        const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
        const auto getMatrix=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
        const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
        const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
        const bool measure=diagnostic&&getMass&&getCOM&&getMatrix&&getVelocity&&getOmega;
        float massBefore=0,inertiaBefore[3]{},matrixBefore[16]{},velocityBefore[4]{},omegaBefore[4]{};
        const auto shapeCount=field<uint64_t>(world,0x18),bodyTotal=field<uint64_t>(world,0x28);
        const auto flags=[](void* p){return unsigned(field<uint8_t>(p,8))|(unsigned(field<uint8_t>(p,0x2d4))<<8)|
            (unsigned(field<uint8_t>(p,0x222))<<16)|(unsigned(field<uint8_t>(p,0x2b0))<<24);};
        const auto flagsBefore=flags(body);
        if(measure){getMass(raw,&massBefore,&inertiaBefore[0],&inertiaBefore[1],&inertiaBefore[2]);getMatrix(raw,matrixBefore);getVelocity(raw,velocityBefore);getOmega(raw,omegaBefore);}
        // Native SetShape consumes the new compound and releases the old box.
        // No old-shape dereference after this call. No permission/resource/
        // save flag is changed; body identity and model-parent relation stay.
        const int referencesBefore=field<int>(next,0x64);
        reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_body_set_shape)(body,next);
        shape=field<void*>(body,0x130);
        if(shape!=next||field<int>(shape,0x64)!=1||field<void*>(body,0x2b8)!=raw||!privateRoundCollisionMatches(shape,bodyCollision(raw))){
            log("Native private round assignment rejected: sameShape=%d beforeRefs=%d afterRefs=%d sameBody=%d sameCollision=%d type=%d",shape==next,referencesBefore,field<int>(shape,0x64),field<void*>(body,0x2b8)==raw,bodyCollision(raw)==field<void*>(shape,0x118),field<int>(shape,0x1c));
            return reject(10);
        }
        if(diagnostic){
            float mass=0,inertia[3]{},com[4]{},matrix[16]{},velocity[4]{},omega[4]{};
            if(measure){getMass(raw,&mass,&inertia[0],&inertia[1],&inertia[2]);getCOM(raw,com);getMatrix(raw,matrix);getVelocity(raw,velocity);getOmega(raw,omega);}
            bool preserved=measure&&std::isfinite(mass)&&std::fabs(mass-profile.mass)<1e-7f&&std::fabs(mass-massBefore)<1e-7f&&flags(body)==flagsBefore;
            for(unsigned i=0;i<16;++i)preserved=preserved&&std::isfinite(matrix[i])&&std::fabs(matrix[i]-matrixBefore[i])<1e-7f;
            bool properties=true;
            for(unsigned i=0;i<3;++i){
                preserved=preserved&&std::isfinite(velocity[i])&&std::isfinite(omega[i])&&std::fabs(velocity[i]-velocityBefore[i])<1e-7f&&std::fabs(omega[i]-omegaBefore[i])<1e-7f;
                properties=properties&&std::isfinite(inertia[i])&&inertia[i]>0&&std::isfinite(com[i])&&
                    com[i]>=field<float>(shape,0x80+0x7c+i*4)-1e-6f&&com[i]<=field<float>(shape,0x80+0x70+i*4)+1e-6f;
            }
            // New profile wrappers already existed at the snapshot; assignment
            // releases the original one and leaves the same native body.
            const bool balanced=field<uint64_t>(world,0x18)+1==shapeCount&&field<uint64_t>(world,0x28)==bodyTotal;
            log("Native round shape properties: mass=%g inertia=(%g,%g,%g) center=(%g,%g,%g) unchangedPoseMotionFlags=%d balanced=%d passed=%d epoch=%llu worldSerial=%llu owner=%u,%u,%u body=%u,%u,%u profile=%u",mass,inertia[0],inertia[1],inertia[2],com[0],com[1],com[2],preserved,balanced,preserved&&properties&&balanced,
                static_cast<unsigned long long>(epoch),static_cast<unsigned long long>(roundObservationWorlds.identity(reinterpret_cast<uintptr_t>(world))),unsigned(ownerID.bucket()),ownerID.words[1],ownerID.words[2],unsigned(bodyID.bucket()),bodyID.words[1],bodyID.words[2],profileIndex);
        }
    }
    const int after=field<int>(shape,0x1c);
    if(after==7&&profileOut)*profileOut=int(profileIndex);
    if(diagnostic)log("Native private round saved shape: epoch=%llu bodyBucket=%u saved=%u before=%d after=%d replace=%d",static_cast<unsigned long long>(epoch),unsigned(bodyID.bucket()),unsigned(field<uint8_t>(body,8)),before,after,replace);
    return after;
}
int configureNativeRoundShape(uint64_t epoch,void* world,void* body,void* owner){return inspectNativeRoundShape(epoch,world,body,owner,true);}
int probeNativeRoundShape(uint64_t epoch,void* world,void* body,void* owner,bool replace){
    if(!nativeRoundSaveProbeEnabled())return -100;
    int profile=-1;const int result=inspectNativeRoundShape(epoch,world,body,owner,replace,&profile);
    if(result>=0){
        const auto id=copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140),bodyID=copyEntityIdentity(static_cast<unsigned char*>(body)+0x30);
        log("Native private round observer: epoch=%llu worldSerial=%llu owner=%u,%u,%u body=%u,%u,%u profile=%d result=%d",static_cast<unsigned long long>(epoch),static_cast<unsigned long long>(roundObservationWorlds.identity(reinterpret_cast<uintptr_t>(world))),unsigned(id.bucket()),id.words[1],id.words[2],unsigned(bodyID.bucket()),bodyID.words[1],bodyID.words[2],profile,result);
    }
    return result;
}
