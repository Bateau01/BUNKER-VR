// SPDX-License-Identifier: GPL-3.0-or-later
// Construction only: no input, inventory, body activation or ownership grant.
// All native pointers are borrowed in one synchronous script-owner call.
// See gun-carrier-construction-impact-236.json for the unverified acceptance.
bool weaponCollisionPolygonsEqual(const void* expected,const void* actual,unsigned faceBudget=32768) {
    if(!expected||!actual||!faceBudget||faceBudget>65536)return false;
    if(expected==actual)return true;
    using Visitor=void (*)(void*,int,const float*,int);
    const auto visit=procedure<void (*)(const void*,const float*,Visitor,void*)>(
        GetModuleHandleW(L"Newton.dll"),"NewtonCollisionForEachPolygonDo");
    if(!visit)return false;
    const auto collect=+[](void* user,int count,const float* points,int){
        static_cast<CollisionPolygonSnapshot*>(user)->append(count,points);
    };
    CollisionPolygonSnapshot a(faceBudget),b(faceBudget);
    const Matrix unit=identity();
    visit(expected,unit.m,collect,&a);visit(actual,unit.m,collect,&b);
    return a.equals(b);
}

bool configureNativeWeaponCarrierShapes(uint64_t epoch,void* world,void* owner,unsigned kind,bool attachedSource=false) {
    struct ConstructionTrace {
        const char* stage="kind";unsigned part=0,kind=0;bool source=false,passed=false;
        ~ConstructionTrace(){
            static unsigned failures=0;
            if(!passed&&failures++<24)log("Weapon construction245 rejected: kind=%u source=%d stage=%s part=%u",kind,source,stage,part);
        }
    } trace;
    trace.kind=kind;trace.source=attachedSource;
    if(kind>1||(attachedSource&&kind!=0))return false;
    trace.stage="execution-context";
    const auto* state=scriptLifecycle();
    if(!physicsReady||physicsDepth||destructionDepth||!scriptExecutionScope()||!state||
       state->epoch!=epoch||!world||!owner||!bodyData||!bodyCollision)return false;
    trace.stage="global";
    void* global=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    if(!global)return false;
    trace.stage="current-world";
    void* map=field<void*>(global,0x3f8);
    if(!map){void* handler=field<void*>(global,0x178);if(handler)map=field<void*>(handler,0x258);}
    if(!map||field<void*>(map,0x378)!=world||field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return false;
    trace.stage="owner-identity";
    const auto ownerID=copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140);
    if(reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&ownerID)!=owner||
       field<uint8_t>(owner,0x610))return false;
    trace.stage="owner-path";
    const char* path=kind==0?"entities/bunker_vr/weapons/revolver_physical.ent":
                             "entities/bunker_vr/weapons/shotgun_physical.ent";
    if(attachedSource)path="entities/bunker/gameplay/revolver/revolver_pickup_soldiers_hand.ent";
    const size_t pathLength=std::strlen(path);
    const auto length=field<uint64_t>(owner,0x130),capacity=field<uint64_t>(owner,0x138);
    if(length!=pathLength||capacity<length||capacity>1048576)return false;
    const auto* file=capacity<16?static_cast<const char*>(owner)+0x120:field<const char*>(owner,0x120);
    if(!file||std::memcmp(file,path,pathLength))return false;
    trace.stage="exports";
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(module,"NewtonBodyGetMassMatrix");
    const auto setMass=procedure<void (*)(const void*,float,float,float,float)>(module,"NewtonBodySetMassMatrix");
    const auto getCOM=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetCentreOfMass");
    const auto setCOM=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetCentreOfMass");
    const auto getMatrix=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetMatrix");
    const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    const auto inertia=procedure<void (*)(const void*,float*,float*)>(module,"NewtonConvexCollisionCalculateInertialMatrix");
    const auto volume=procedure<float (*)(const void*)>(module,"NewtonConvexCollisionCalculateVolume");
    if(!getMass||!setMass||!getCOM||!setCOM||!getMatrix||!getVelocity||!getOmega||!inertia||!volume)return false;
    const auto* properties=kind==0?authoredWeaponMass::revolver:authoredWeaponMass::shotgun;
    static_assert(sizeof(authoredWeaponMass::revolver)/sizeof(authoredWeaponMass::Properties)==6);
    static_assert(sizeof(authoredWeaponMass::shotgun)/sizeof(authoredWeaponMass::Properties)==9);
    constexpr const char* revolverNames[]{"VR_Hammer","VR_Release","VR_Frame","VR_Ring","VR_Trigger","VR_Cylinder"};
    constexpr const char* shotgunNames[]{"VR_ChamberBox","VR_ShellGuard","VR_Hammer","VR_Pump","VR_PumpChamber",
        "VR_FrontRing","VR_StockRing","VR_Frame","VR_Trigger"};
    const char* const* names=kind==0?revolverNames:shotgunNames;
    const unsigned partCount=kind==0?6:9;
    static_assert(authoredRevolverRigid::groupCount==5);
    constexpr const char* bones[]{"j_hammer","j_release","j_revolver","j_ring","j_trigger"};
    trace.stage="compiled-bone-map";
    for(unsigned i=0;i<5;++i)if(std::strcmp(authoredRevolverRigid::groups[i].bone,bones[i]))return false;
    static_assert(authoredShotgunRigid::groupCount==9);
    constexpr const char* shotgunBones[]{"j_chamber_box","j_chamber_shell_guard","j_hammer","j_pump",
        "j_pump_chamber","j_ring_front","j_ring_stock","j_trench_shotgun","j_trigger"};
    for(unsigned i=0;i<9;++i)if(std::strcmp(authoredShotgunRigid::groups[i].bone,shotgunBones[i]))return false;
    struct Part {
        void *body=nullptr,*raw=nullptr,*old=nullptr,*next=nullptr;
        float mass=0,inertia[3]{},center[4]{},pose[16]{},velocity[4]{},omega[4]{};
        bool retained=false,assigned=false;
    } parts[9];
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    const auto assign=reinterpret_cast<void (*)(void*,void*)>(imageBase+bvr::retail::physics_body_set_shape);
    const auto dispose=[&](bool rollback){
        // No scripts/steps run during native shape assignment. Old wrappers
        // stay alive through our extra reference even after body replacement.
        for(auto& p:parts){
            if(rollback&&p.assigned){
                assign(p.body,p.old);
                setCOM(p.raw,p.center);setMass(p.raw,p.mass,p.inertia[0],p.inertia[1],p.inertia[2]);
            }
            if(p.next&&!p.assigned)destroy(world,p.next);
            if(p.retained)destroy(world,p.old);
            p.next=p.old=nullptr;
        }
    };
    for(unsigned i=0;i<partCount;++i){
        trace.part=i;trace.stage="named-body";
        auto& p=parts[i];ProbeName name{};
        std::memset(name.text,0,sizeof(name.text));name.length=std::strlen(names[i]);name.capacity=15;
        std::memcpy(name.text,names[i],name.length);
        // The script binding adjusts cLuxProp to its native body container by
        // +e0. This resolver includes the entity prefix; suffix matching is not
        // used and another prop's similarly named body cannot be admitted.
        p.body=reinterpret_cast<void* (*)(void*,const ProbeName*)>(imageBase+bvr::retail::find_prop_body)(
            static_cast<char*>(owner)+0xe0,&name);
        if(!p.body||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(p.body))||
           field<uintptr_t>(p.body,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(p.body,0x128)!=world||
           field<void*>(p.body,0x2c0)!=field<void*>(world,0x240)||
           field<uint8_t>(p.body,0xdc)!=0||
           reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(p.body)!=owner){dispose(false);return false;}
        for(unsigned j=0;j<i;++j)if(parts[j].body==p.body){dispose(false);return false;}
        trace.stage="body-shape-identity";
        p.raw=field<void*>(p.body,0x2b8);p.old=field<void*>(p.body,0x130);
        if(!p.raw||bodyData(p.raw)!=p.body||!p.old||
           !worldContains(world,0x10,reinterpret_cast<uintptr_t>(p.old))||field<void*>(p.old,0x68)!=world||
           field<int>(p.old,0x64)<1||field<int>(p.old,0x64)>=0x7ffffffe){dispose(false);return false;}
        trace.stage="motion-and-mass";
        getMass(p.raw,&p.mass,&p.inertia[0],&p.inertia[1],&p.inertia[2]);getCOM(p.raw,p.center);
        getMatrix(p.raw,p.pose);getVelocity(p.raw,p.velocity);getOmega(p.raw,p.omega);
        const float authoredMass=field<float>(p.body,0x2e0);
        if(!std::isfinite(p.mass)||(attachedSource?p.mass!=0:p.mass<=0)||!std::isfinite(authoredMass)||
           std::fabs(p.mass-authoredMass)>1e-6f*std::max(p.mass,authoredMass)){dispose(false);return false;}
        for(unsigned a=0;a<3;++a)if(!std::isfinite(p.inertia[a])||(attachedSource?p.inertia[a]!=0:p.inertia[a]<=0)||
            !std::isfinite(p.center[a])||!std::isfinite(p.velocity[a])||!std::isfinite(p.omega[a])){dispose(false);return false;}
        for(float value:p.pose)if(!std::isfinite(value)){dispose(false);return false;}
        trace.stage="compound-create";
        p.next=kind==1?createAuthoredShotgunRigidShape(world,i):
            (i==5?createAuthoredWeaponCylinderShape(world):createAuthoredRevolverRigidShape(world,i));
        if(!p.next){dispose(false);return false;}
        trace.stage="compound-inertia";
        float moments[4]{},center[4]{};inertia(field<void*>(p.next,0x118),moments,center);
        for(unsigned a=0;a<3;++a)if(!std::isfinite(moments[a])||moments[a]<=0||!std::isfinite(center[a])){dispose(false);return false;}
        // Simplified revolver geometry has independently measured compound
        // volumes from this exact Newton DLL. Keep authored physical mass and
        // inertia separate from the geometric validation of the replacement.
        trace.stage="compound-source-volume";
        const double measured=volume(field<void*>(p.next,0x118));
        // 1134: the shotgun's coarse compound has its own measured native
        // volume; authored mass/centre/inertia (properties) stay unchanged.
        const double expected=kind==0?(i==5?authoredWeaponCylinder::groups[0].nativeVolume:
            authoredRevolverRigid::groups[i].nativeVolume):authoredShotgunRigid::groups[i].nativeVolume;
        if(!std::isfinite(measured)||measured<=0||!std::isfinite(expected)||expected<=0||
           std::fabs(measured-expected)>expected*.01){dispose(false);return false;}
    }
    // Retain all old shapes before the first mutation. Never use a released
    // shape to ask whether it is still valid. Native SetShape releases one ref.
    for(unsigned i=0;i<partCount;++i){auto& p=parts[i];int refs=field<int>(p.old,0x64)+1;std::memcpy(static_cast<char*>(p.old)+0x64,&refs,sizeof(refs));p.retained=true;}
    if(!++touchRevision)++touchRevision;
    bool valid=true;
    for(unsigned i=0;i<partCount;++i){auto& p=parts[i];
        trace.part=i;trace.stage="assigned-shape-and-motion";
        assign(p.body,p.next);p.assigned=true;
        if(!attachedSource){
            // Exact c214 compound mass integration floors volume at1e-6m^3.
            // Correct only our authored dynamic parts; preserve their mass,
            // source geometry, motion and native body ownership.
            const auto& shape=properties[i];
            const float authoredCenter[4]{shape.center.x,shape.center.y,shape.center.z,0};
            setCOM(p.raw,authoredCenter);
            setMass(p.raw,p.mass,p.mass*shape.inertia.x,p.mass*shape.inertia.y,p.mass*shape.inertia.z);
        }
        float mass=0,moments[3]{},center[4]{},pose[16]{},velocity[4]{},omega[4]{};
        getMass(p.raw,&mass,&moments[0],&moments[1],&moments[2]);getCOM(p.raw,center);
        getMatrix(p.raw,pose);getVelocity(p.raw,velocity);getOmega(p.raw,omega);
        valid=field<void*>(p.body,0x130)==p.next&&field<void*>(p.body,0x2b8)==p.raw&&
            field<uint8_t>(p.body,0xdc)==0&&std::isfinite(mass)&&std::fabs(mass-p.mass)<=1e-6f*p.mass&&
            weaponCollisionPolygonsEqual(field<void*>(p.next,0x118),bodyCollision(p.raw),
                kind==0?32768:authoredShotgunRigid::groups[i].triangleFaces);
        for(unsigned a=0;a<3;++a)valid=valid&&std::isfinite(moments[a])&&(attachedSource?moments[a]==0:moments[a]>0)&&std::isfinite(center[a])&&
            velocity[a]==p.velocity[a]&&omega[a]==p.omega[a];
        if(!attachedSource){
            const auto& shape=properties[i];
            const float expectedCenter[3]{shape.center.x,shape.center.y,shape.center.z};
            const float expectedMoment[3]{p.mass*shape.inertia.x,p.mass*shape.inertia.y,p.mass*shape.inertia.z};
            for(unsigned a=0;a<3;++a)valid=valid&&center[a]==expectedCenter[a]&&
                std::fabs(moments[a]-expectedMoment[a])<=expectedMoment[a]*1e-6f;
        }
        for(unsigned a=0;a<16;++a)valid=valid&&pose[a]==p.pose[a];
        if(!valid)break;
    }
    if(valid&&!attachedSource){
        trace.stage="assembly-joints";
        void* bodies[9]{};for(unsigned i=0;i<partCount;++i)bodies[i]=parts[i].body;
        valid=stageNativeWeaponAssembly(epoch,world,owner,bodies,kind);
    }
    dispose(!valid);
    if(valid)for(unsigned i=0;i<partCount;++i)
        registerWeaponContact246(kind,attachedSource,i,world,parts[i].body,parts[i].raw);
    trace.passed=valid;
    return valid;
}
bool configureNativeRevolverCarrierShapes(uint64_t epoch,void* world,void* owner) {
    return configureNativeWeaponCarrierShapes(epoch,world,owner,0);
}
bool configureNativeShotgunCarrierShapes(uint64_t epoch,void* world,void* owner) {
    return configureNativeWeaponCarrierShapes(epoch,world,owner,1);
}
bool configureNativeSoldierGunShapes(uint64_t epoch,void* world,void* owner) {
    // Native-owned, zero-mass source bodies follow the soldier's attachment.
    // They are not a held assembly; only native pickup can grant a carrier.
    return configureNativeWeaponCarrierShapes(epoch,world,owner,0,true);
}
