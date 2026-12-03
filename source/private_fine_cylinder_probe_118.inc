// SPDX-License-Identifier: GPL-3.0-or-later
// Actual HPL/committed-ammo cylinder. Whole-gun/hand/world contact is separate.
// No duplicate Newton contact hook: the existing ammo kernel stays unchanged.
namespace {
std::atomic<uint64_t> fineCreated118{},fineDestroyed118{},fineQueries118{},fineInvalid118{};
std::atomic<uint64_t> fineBodyQueries118{};
std::atomic<uint64_t> fineFaces121{};
struct FineContactMesh127 {
    const float* vertices;unsigned vertexCount;
    const int* indices;const int* counts;const int* attributes;unsigned faces;
    const float* lower;const float* upper;
};
struct FineCylinderData118 {
    const uint64_t serial;
    const bool diagnostic;
    const float* const vertices;
    const unsigned sourceFaces;
    const bool boundedPacket159;
    const ImmutableMeshWindows::Packet original159;
    const ImmutableMeshWindows windows;
    std::atomic<uintptr_t> roundRaw{},meshRaw{};
    std::atomic<uint64_t> targetQueries{};
    std::atomic<unsigned> nonemptyReports122{};
    FineContactCounters157* const counters;
    explicit FineCylinderData118(uint64_t value,bool capture,const FineContactMesh127& mesh,FineContactCounters157* stats=nullptr)
        :serial(value),diagnostic(capture),vertices(mesh.vertices),sourceFaces(mesh.faces),boundedPacket159(stats!=nullptr),
            original159{static_cast<int>(mesh.faces),mesh.indices,mesh.counts,mesh.attributes},windows(mesh.vertices,mesh.vertexCount,
            mesh.indices,mesh.counts,mesh.attributes,stats?0:mesh.faces),counters(stats){}
    static void collide(PrivateUserMeshDescriptor* descriptor) {
        if(!descriptor)return;descriptor->faceCount=0;
        auto* data=static_cast<FineCylinderData118*>(descriptor->user);
        if(!data)return;
        const auto query=++fineQueries118;
        if(data->roundRaw.load()&&reinterpret_cast<uintptr_t>(descriptor->objectBody)==data->roundRaw.load()&&
           reinterpret_cast<uintptr_t>(descriptor->meshBody)==data->meshRaw.load()) {
            ++fineBodyQueries118;++data->targetQueries;
            if(data->counters)++data->counters->queries;
        }
        for(unsigned i=0;i<3;++i)if(!std::isfinite(descriptor->lower[i])||!std::isfinite(descriptor->upper[i])||
            descriptor->lower[i]>descriptor->upper[i]){++fineInvalid118;return;}
        if(descriptor->thread<0||descriptor->thread>64){++fineInvalid118;return;}
        //157 receiver clusters contain atmost128exact source faces. Their
        // native body AABBs select spatial work; no per-query scratch or
        // approximation is needed. Existing revolver windows are unchanged.
        const auto packet=data->boundedPacket159?data->original159:data->windows.select(descriptor->lower,descriptor->upper);
        fineFaces121+=packet.faces;
        descriptor->faceCount=packet.faces;
        descriptor->stride=12;descriptor->vertices=data->vertices;
        descriptor->attributes=packet.attributes;
        descriptor->counts=packet.counts;
        descriptor->indices=packet.indices;
        if(data->diagnostic&&((packet.faces&&data->nonemptyReports122.fetch_add(1)<12)||(!packet.faces&&query<=4))) {
            struct FP {unsigned value=_mm_getcsr();~FP(){_mm_setcsr(value);}} fp;
            log("Fine packet121: query=%llu faces=%d original=%u lower=(%g,%g,%g) upper=(%g,%g,%g) thread=%d",
                static_cast<unsigned long long>(query),packet.faces,data->sourceFaces,
                descriptor->lower[0],descriptor->lower[1],descriptor->lower[2],
                descriptor->upper[0],descriptor->upper[1],descriptor->upper[2],descriptor->thread);
        }
    }
    static void destroy(void* user) {
        // Newton owns this allocation after successful collision creation.
        // No game/world/physics reference is queried during destruction.
        auto* data=static_cast<FineCylinderData118*>(user);
        if(data){++fineDestroyed118;if(data->counters)++data->counters->destroyed;delete data;}
    }
};
bool fineProbeEnabled118() {
    wchar_t option[4]{};
    for(const auto name:{L"BUNKER_VR_BACKGROUND_TEST",L"BUNKER_VR_FINE_CYLINDER_PROBE"})
        if(GetEnvironmentVariableW(name,option,4)!=1||option[0]!=L'1')return false;
    return true;
}
void traceFineHold119(const char* reason,unsigned side,uint64_t ticket,const HeldServoInput* input) {
    if(side>=2)return;
    const bool legacy119=fineCreated118.load()&&fineProbeEnabled118();
    // Presenter probes may ask both ammo kinds while only one is held. Those
    // expected selector misses must not exhaust a failure-event capture.
    if(!legacy119&&(!(privateHandRouteTrace216()||weaponContactTrace246())||!gameplayHolds[side].body||std::strcmp(reason,"round-route-or-owner")==0))return;
    static unsigned reports=0;if(reports++>=40)return;
    struct FP {unsigned value=_mm_getcsr();~FP(){_mm_setcsr(value);}} fp;
    const auto& hold=gameplayHolds[side];const auto* hand=bodyLeases.find(hold.hand);
    const auto* body=heldBodies.find(ticket);const auto* state=scriptLifecycle();const auto now=GetTickCount64();
    const auto age=targetTicks[side]&&now>=targetTicks[side]?now-targetTicks[side]:UINT64_MAX;
    log("Fine held boundary119: reason=%s side=%u ticket=%llu holdBody=%llu hand=%llu epoch=%llu current=%llu enabled=%d releasePending=%d handFound=%d warmed=%d bodyFound=%d age=%llu step=%llu",
        reason,side,static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(hold.body),
        static_cast<unsigned long long>(hold.hand),static_cast<unsigned long long>(hold.epoch),
        static_cast<unsigned long long>(state?state->epoch:0),state&&bvr_world_interaction_enabled(state),hold.releasePending,
        hand!=nullptr,hand&&hand->warmed,body!=nullptr,static_cast<unsigned long long>(age),
        static_cast<unsigned long long>(handPhysicsSteps[side]));
    log("Held continuity221: reason=%s side=%u inventory=%d tool=%u inventoryPressHeld=%d tracked=%d retained=%d mode=%u pumpPhase=%u pumpHand=%llu input=%llu press=%lld physicsDepth=%u destructionDepth=%u",
        reason,side,hold.inventoryOrigin,unsigned(hold.inventoryTool),
        hold.body&&inventoryGripEdges[side].holding(hold.hand,hold.inputEpoch,hold.press,now),
        handRequests[side].tracked,handRequests[side].retainedSafe,unsigned(handModes[side]),unsigned(pumpBinding136.grip.phase()),
        static_cast<unsigned long long>(pumpBinding136.grip.identity().hand),static_cast<unsigned long long>(hold.inputEpoch),
        static_cast<long long>(hold.press),physicsDepth,destructionDepth);
    if(input) {
        std::ostringstream values;values<<std::setprecision(9);
        values<<"reason="<<reason<<" physicalRigid="<<rigidMatrix(input->physical)<<" targetRigid="<<rigidMatrix(input->target)
            <<" dt="<<input->dt<<" mass="<<input->mass<<" inertia="<<input->inertia.x<<","<<input->inertia.y<<","<<input->inertia.z
            <<" velocity="<<input->velocity.x<<","<<input->velocity.y<<","<<input->velocity.z
            <<" omega="<<input->omega.x<<","<<input->omega.y<<","<<input->omega.z<<" physical=";
        for(unsigned i=0;i<16;++i)values<<(i?",":"")<<input->physical.m[i];
        log("Fine held values119: %s",values.str().c_str());
    }
}
void clearFineCylinderProbe118(bool teardown) {
    auto& current=fineCylinderProbe118;
    if(!fineRoundContactBodies127()){current={};return;}
    if(teardown){current={};return;} // Native bulk destruction owns the body.
    if(physicsDepth||destructionDepth||grabIntent.busy()) {
        current.roundBody=nullptr;current.retiring=true;
        if(current.data)static_cast<FineCylinderData118*>(current.data)->roundRaw=0;
        for(const auto& part:current.chambers)if(part.data)static_cast<FineCylinderData118*>(part.data)->roundRaw=0;
        // No body destruction or collision mutation inside a native borrower.
        return;
    }
    const auto old=current;current={};
    for(const auto& part:old.chambers)if(part.body)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(old.world,part.body);
    if(old.body&&!old.borrowedCarrier)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(old.world,old.body);
    static unsigned reports=0;
    if(log&&reports++<96)log("Native fine cylinder118 retired: created=%llu destroyed=%llu queries=%llu invalid=%llu faces121=%llu",
        static_cast<unsigned long long>(fineCreated118.load()),static_cast<unsigned long long>(fineDestroyed118.load()),
        static_cast<unsigned long long>(fineQueries118.load()),static_cast<unsigned long long>(fineInvalid118.load()),
        static_cast<unsigned long long>(fineFaces121.load()));
}
void retireFineCylinderBody118(void* world,void* body,bool shapeChange) {
    auto& current=fineCylinderProbe118;
    if(!body||(!fineRoundContactBodies127()&&!current.retiring)||(world&&current.world!=world))return;
    if(current.roundBody==body){
        current.roundBody=nullptr;
        if(current.data)static_cast<FineCylinderData118*>(current.data)->roundRaw=0;
        for(const auto& part:current.chambers)if(part.data)static_cast<FineCylinderData118*>(part.data)->roundRaw=0;
    }
    for(auto& part:current.chambers)if(part.body==body) {
        if(shapeChange){part.data=nullptr;current.retiring=true;}
        else part={};
    }
    if(current.body==body) {
        if(shapeChange){current.data=nullptr;current.roundBody=nullptr;current.retiring=true;}
        else {
            // An external cylinder-body retirement must not lose the other
            // HPL-owned parts. Defer their destruction outside the borrower.
            current.body=nullptr;current.data=nullptr;current.roundBody=nullptr;current.retiring=true;
            for(const auto& part:current.chambers)if(part.data)static_cast<FineCylinderData118*>(part.data)->roundRaw=0;
        }
    }
}
void validateFineCylinderProbe118(void* world) {
    auto& current=fineCylinderProbe118;if((!current.body&&!current.retiring)||current.world!=world)return;
    const auto* lifecycle=scriptLifecycle();const auto now=GetTickCount64();
    unsigned kind=2;EntityIdentity gun;
    EntityIdentity held;
    const bool producer=current.production?nativePhysicalToolsEnabled():fineProbeEnabled118();
    bool valid=!current.retiring&&producer&&lifecycle&&lifecycle->epoch==current.epoch&&
        bvr_world_interaction_enabled(lifecycle)&&now>=current.stamp&&now-current.stamp<=100&&
        scriptGunDisplayOwner(current.epoch,kind,gun)&&kind==0&&gun==current.gun;
    const bool initial402=valid;
    valid=valid&&current.side<2;
    if(current.production){
        valid=valid&&scriptGunPhysicalHand(current.epoch,0)==1-current.side;
        // This check runs before Newton advances. Production contact belongs
        // to the live world resource, not to a controller grip. Otherwise a
        // released round loses its cylinder/occupied-hole collision for every
        // physics step even though the script republishes it afterwards.
        auto* owner=valid?reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&current.round):nullptr;
        // Unlike publication, this native boundary is outside script execution.
        // Read the already-published domain; never call the script-only refresh
        // path or create/rebind a resource from a physics validation callback.
        const auto* domain=nativeAmmoDomains100.find(reinterpret_cast<uintptr_t>(world));
        valid=valid&&owner&&!field<uint8_t>(owner,0x610)&&current.roundBody&&domain&&
            domain->serial==current.resourceWorldSerial403&&domain->native==field<uintptr_t>(world,0x240)&&
            worldContains(world,0x20,reinterpret_cast<uintptr_t>(current.roundBody));
        const auto* resource=valid?nativeAmmoResources100.committed(*domain,current.round):nullptr;
        valid=valid&&resource&&!resource->terminal&&resource->handle&&resource->factory.pending.profile==0&&
            resource->factory.pending.body==current.roundID&&
            resource->factory.pending.bodyWrapper==reinterpret_cast<uintptr_t>(current.roundBody);
        if(valid){
            auto* raw=field<void*>(current.roundBody,0x2b8);
            valid=copyEntityIdentity(static_cast<unsigned char*>(current.roundBody)+0x30)==current.roundID&&
                field<void*>(current.roundBody,0x128)==world&&raw&&
                resource->factory.pending.rawBody==reinterpret_cast<uintptr_t>(raw)&&bodyData(raw)==current.roundBody&&
                resource->factory.pending.root==reinterpret_cast<uintptr_t>(bodyCollision(raw));
        }
    }else valid=valid&&nativeHeldEntityIdentity(current.epoch,current.side,held)&&held==current.round;
    const bool resource402=valid;
    if(valid) {
        auto* fresh=reinterpret_cast<unsigned char* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&gun);
        valid=fresh&&!fresh[0x610]&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(current.body))&&
            (!current.borrowedCarrier||borrowedCarrierCylinderLive241(world,current.gun,current.body,current.carrierBodyID));
    }
    if(!valid){
        static unsigned reports402=0;
        if(privatePhysicalRoundSourceFrame()&&reports402++<16)
            log("Fine validator402: initial=%d resource=%d final=%d production=%d retiring=%d side=%u kind=%u epochMatch=%d interaction=%d age=%llu gunMatch=%d",
                initial402,resource402,valid,current.production,current.retiring,current.side,kind,
                lifecycle&&lifecycle->epoch==current.epoch,lifecycle&&bvr_world_interaction_enabled(lifecycle),
                static_cast<unsigned long long>(now>=current.stamp?now-current.stamp:UINT64_MAX),gun==current.gun);
        clearFineCylinderProbe118();
    }
}
bool createFineContactBody127(void* world,const FineContactMesh127& mesh,const char* bodyName,void*& bodyOut,void*& dataOut,FineContactCounters157* counters=nullptr) {
    bodyOut=nullptr;dataOut=nullptr;
    if(counters&&(!mesh.faces||mesh.faces>128))return false;
    using Make=void* (*)(const void*,const float*,const float*,void*,void (*)(PrivateUserMeshDescriptor*),void*,void (*)(void*),void*,void*,int);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto make=procedure<Make>(module,"NewtonCreateUserMeshCollision");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    if(!make||!release)return false;
    const Vec3 lower{mesh.lower[0],mesh.lower[1],mesh.lower[2]};
    const Vec3 upper{mesh.upper[0],mesh.upper[1],mesh.upper[2]};
    const float low[4]{lower.x,lower.y,lower.z,0},high[4]{upper.x,upper.y,upper.z,0};
    auto* rawWorld=field<void*>(world,0x240);
    // Bounded receiver packets need owner-level slow-step capture, not up to
    // twelve worker log writes for each of their117source clusters.
    auto* data=new(std::nothrow) FineCylinderData118(fineCreated118.load()+1,fineProbeEnabled118()&&!counters,mesh,counters);if(!data)return false;
    if(!data->boundedPacket159&&!data->windows.valid()){delete data;return false;}
    if(data->diagnostic)log("Fine immutable packets121: bytes=%llu serial=%llu",
        static_cast<unsigned long long>(data->windows.bytes()),static_cast<unsigned long long>(data->serial));
    // Bunker744d20 interprets face attributes as material-table indices only
    // for Newton userID6.9118 deliberately retains this wrapper's native
    // default material; immutable source-face IDs are not material indices.
    auto* raw=make(rawWorld,low,high,data,FineCylinderData118::collide,nullptr,FineCylinderData118::destroy,nullptr,nullptr,9118);
    if(!raw){delete data;return false;}++fineCreated118;
    if(counters)++counters->created;
    auto* body=adoptNativeStaticMeshBody129(world,raw,lower,upper,bodyName,release);
    if(!body)return false;
    bodyOut=body;dataOut=data;
    return true;
}
bool createFineCylinderBody118(void* world,bool production) {
    const FineContactMesh127 mesh{privateRevolverCollision::cylinderVertices,
        sizeof(privateRevolverCollision::cylinderVertices)/sizeof(float)/3,
        privateRevolverCollision::cylinderIndices,privateRevolverCollision::cylinderCounts,
        privateRevolverCollision::cylinderAttributes,privateRevolverCollision::triangleCount,
        privateRevolverCollision::cylinderLower,privateRevolverCollision::cylinderUpper};
    void* body=nullptr;void* data=nullptr;
    if(!createFineContactBody127(world,mesh,"BVR_fine_cyl118",body,data))return false;
    fineCylinderProbe118.world=world;fineCylinderProbe118.body=body;fineCylinderProbe118.data=data;
    fineCylinderProbe118.production=production;return true;
}
}
bool nativeFineCylinderDiagnostic119(){return fineCreated118.load()!=0&&fineProbeEnabled118();}
void clearNativeFineCylinderProbe118(){
    if(!fineRoundContactBodies127()&&!fineCylinderProbe118.retiring)return;
    if(nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return;
    clearFineCylinderProbe118();
}
static bool updateFineCylinderContact126(uint64_t epoch,void* world,const EntityIdentity& gun,
    const Matrix& cylinderWorld,void* roundBody,void* roundOwner,const EntityIdentity& round,const EntityIdentity& bodyID,bool production) {
    const bool enabled=production?nativePhysicalToolsEnabled():fineProbeEnabled118();
    if(!enabled||physicsDepth||destructionDepth||grabIntent.busy()||!nativeHandWorldReady(epoch,world)||
       !rigidMatrix(cylinderWorld))return false;
    unsigned kind=2;EntityIdentity currentGun;
    if(!scriptGunDisplayOwner(epoch,kind,currentGun)||kind!=0||currentGun!=gun||
       !refreshNativeRoundResource112(epoch,world,roundBody,roundOwner,round,bodyID))return false;
    ammo::WorldKey key;if(!currentAmmoWorld100(world,key))return false;
    const auto* committed=nativeAmmoResources100.committed(key,round);
    if(!committed||committed->terminal||committed->factory.pending.profile!=0)return false;
    // Native731dc0 requires BOTH body+226 gates before material impact/slide
    // effects. The canonical held ammo is authored with effects disabled;
    // fail closed if that verified peer policy no longer holds. No flag write.
    if(field<unsigned char>(roundBody,0x226)!=0)return false;
    EntityIdentity held;
    const unsigned gunSide=production?scriptGunPhysicalHand(epoch,0):1;
    if(gunSide>=2)return false;
    const unsigned side=1-gunSide;
    // Private held-body diagnostics retain their original restriction.
    // Production already proved a genuine current-world live-round resource;
    // its contact surfaces must remain available after grip release.
    if(!production&&(!nativeHeldEntityIdentity(epoch,side,held)||held!=round))return false;
    auto& proxy=fineCylinderProbe118;
    WeaponAssembly* assembly=nullptr;
    if(production)for(auto& candidate:weaponAssemblies)if(candidate.world==world&&candidate.identity==gun){
        if(!weaponAssemblyLive(candidate))return false;
        assembly=&candidate;break;
    }
    auto* gunOwner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&gun);
    if(!gunOwner||(production&&physicalWeaponOwnerKind(gunOwner)==0&&!assembly))return false;
    if(proxy.body&&proxy.borrowedCarrier!=(assembly!=nullptr))clearFineCylinderProbe118();
    if(proxy.body&&(proxy.retiring||proxy.side!=side||proxy.world!=world||proxy.epoch!=epoch||proxy.gun!=gun||proxy.production!=production))clearFineCylinderProbe118();
    if(proxy.retiring)return false;
    if(assembly){
        // The physical compound already supplies cylinder/round collision.
        // Keep only the separate occupied-chamber blockers, which represent
        // seated rounds; never duplicate or teleport the real cylinder.
        const auto& cylinder=assembly->bodies[5];Matrix actual;
        if(!carrierPartPose(*assembly,5,actual))return false;
        proxy.world=world;proxy.body=cylinder.wrapper;proxy.carrierBodyID=cylinder.identity;
        proxy.production=true;proxy.borrowedCarrier=true;
        proxy.epoch=epoch;proxy.gun=gun;proxy.round=round;proxy.roundID=bodyID;proxy.resourceWorldSerial403=key.serial;
        proxy.roundBody=roundBody;proxy.side=side;proxy.pose=actual;proxy.positioned=true;
        proxy.stamp=GetTickCount64();
        if(!borrowedCarrierCylinderLive241(world,gun,proxy.body,proxy.carrierBodyID))return false;
        for(const auto& part:proxy.chambers)if(part.data)
            static_cast<FineCylinderData118*>(part.data)->roundRaw=
                reinterpret_cast<uintptr_t>(field<void*>(roundBody,0x2b8));
        return true;
    }
    const bool created=!proxy.body;
    if(created&&!createFineCylinderBody118(world,production))return false;
    const Matrix pose=multiply(cylinderWorld,inverseRigid(revolverCylinderRest));
    auto* raw=field<void*>(proxy.body,0x2b8);using Transform=void (*)(const void*,const float*,int);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto set=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    if(!raw||!callback||!set||!rigidMatrix(pose)||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback) {
        clearFineCylinderProbe118();return false;
    }
    // Primitive publication and native transformation contain no script calls.
    proxy.epoch=epoch;proxy.gun=gun;proxy.round=round;proxy.roundID=bodyID;proxy.resourceWorldSerial403=key.serial;proxy.roundBody=roundBody;proxy.side=side;
    auto* data=static_cast<FineCylinderData118*>(proxy.data);
    if(!data){clearFineCylinderProbe118();return false;}
    data->roundRaw=reinterpret_cast<uintptr_t>(field<void*>(roundBody,0x2b8));data->meshRaw=reinterpret_cast<uintptr_t>(raw);
    for(const auto& part:proxy.chambers)if(part.data)
        static_cast<FineCylinderData118*>(part.data)->roundRaw=data->roundRaw.load();
    if(!proxy.positioned||std::memcmp(proxy.pose.m,pose.m,sizeof(pose.m))) {
        float native[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=pose.m[r*4+c];
        set(raw,native);callback(raw)(raw,native,0);proxy.pose=pose;proxy.positioned=true;
    }
    proxy.stamp=GetTickCount64();
    if(created){static unsigned reports=0;if(reports++<64)log("Native revolver round contact126: production=%d created=%llu epoch=%llu ownedRound=1 saved=0",
        production,static_cast<unsigned long long>(fineCreated118.load()),static_cast<unsigned long long>(epoch));}
    return true;
}
bool updateNativeFineCylinderProbe118(uint64_t epoch,void* world,const EntityIdentity& gun,
    const Matrix& cylinderWorld,void* roundBody,void* roundOwner,const EntityIdentity& round,const EntityIdentity& bodyID) {
    return updateFineCylinderContact126(epoch,world,gun,cylinderWorld,roundBody,roundOwner,round,bodyID,false);
}
void clearNativeRevolverRoundContact126(uint64_t epoch,const EntityIdentity& gun) {
    const auto& proxy=fineCylinderProbe118;
    if(proxy.production&&proxy.epoch==epoch&&proxy.gun==gun)clearNativeFineCylinderProbe118();
}
bool updateNativeRevolverRoundContact126(uint64_t epoch,void* world,const EntityIdentity& gun,const Matrix& cylinderWorld) {
    if(physicsDepth||destructionDepth||!nativePhysicalToolsEnabled()||!nativeHandWorldReady(epoch,world)||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId())return false;
    unsigned kind=2;EntityIdentity currentGun;
    if(!scriptGunDisplayOwner(epoch,kind,currentGun)||kind!=0||currentGun!=gun)return false;
    const auto reject=[&](){clearNativeRevolverRoundContact126(epoch,gun);return false;};
    const unsigned gunSide=scriptGunPhysicalHand(epoch,0);
    if(gunSide>=2)return reject();
    const unsigned side=1-gunSide;
    const auto loose=[&](){
        for(unsigned index=0;index<128;++index){
            EntityIdentity actorID,bodyID;Matrix pose;
            if(!nativeWorldRoundCandidate397(epoch,world,index,actorID,bodyID,pose))continue;
            ammo::WorldKey key;if(!currentAmmoWorld100(world,key))return reject();
            const auto* row=nativeAmmoResources100.committed(key,actorID);if(!row)continue;
            auto* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&actorID);
            auto* wrapper=reinterpret_cast<void*>(row->factory.pending.bodyWrapper);
            if(owner&&updateFineCylinderContact126(epoch,world,gun,cylinderWorld,wrapper,owner,actorID,bodyID,true))return true;
        }
        return reject();
    };
    EntityIdentity round;
    if(!nativeHeldEntityIdentity(epoch,side,round))return loose();
    const auto& hold=gameplayHolds[side];const auto* body=heldBodies.find(hold.body);
    if(hold.releasePending||hold.inventoryTool!=HandTool::RevolverRound||
       (!hold.inventoryOrigin&&hold.roundRecovery.phase()!=RoundRecoveryPhase::Ready)||
       !body||body->epoch!=epoch||body->world!=reinterpret_cast<uintptr_t>(world))return loose();
    auto* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&round);
    auto* wrapper=reinterpret_cast<void*>(body->wrapper);
    if(!owner||reinterpret_cast<uintptr_t>(owner)!=body->owner||
       !nativeInteractionOwnerLive(epoch,world,wrapper,owner)||field<uintptr_t>(wrapper,0x2b8)!=body->raw)return reject();
    // Membership and current ownership were established before reading ID.
    const auto bodyID=copyEntityIdentity(static_cast<unsigned char*>(wrapper)+0x30);
    if(!updateFineCylinderContact126(epoch,world,gun,cylinderWorld,wrapper,owner,round,bodyID,true))return reject();
    return true;
}
static void clearFineChamberContact127(unsigned chamber) {
    if(chamber>=6)return;
    auto& proxy=fineCylinderProbe118;const auto part=proxy.chambers[chamber];
    proxy.chambers[chamber]={};
    if(part.body)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(proxy.world,part.body);
}
bool updateNativeRevolverChamberContact127(uint64_t epoch,const EntityIdentity& gun,unsigned chamber,
    bool occupied,const Matrix& boneWorld) {
    auto& proxy=fineCylinderProbe118;
    if(chamber>=6||physicsDepth||destructionDepth||grabIntent.busy()||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId()||
       !proxy.production||proxy.epoch!=epoch||proxy.gun!=gun)return false;
    if(!occupied){clearFineChamberContact127(chamber);return true;}
    unsigned kind=2;EntityIdentity currentGun;const auto now=GetTickCount64();
    if(!proxy.body||proxy.retiring||!proxy.roundBody||!nativePhysicalToolsEnabled()||
       !nativeHandWorldReady(epoch,proxy.world)||now<proxy.stamp||now-proxy.stamp>100||
       !scriptGunDisplayOwner(epoch,kind,currentGun)||kind!=0||currentGun!=gun||
       proxy.side>=2||scriptGunPhysicalHand(epoch,0)!=1-proxy.side||
       !rigidMatrix(boneWorld)) {
        clearFineChamberContact127(chamber);return false;
    }
    auto* roundOwner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&proxy.round);
    if(!roundOwner||!refreshNativeRoundResource112(epoch,proxy.world,proxy.roundBody,roundOwner,proxy.round,proxy.roundID)){
        clearFineChamberContact127(chamber);return false;
    }
    const auto& source=occupiedRevolverContact127::meshes[chamber];
    const FineContactMesh127 mesh{source.vertices,source.vertexCount,source.indices,source.counts,source.attributes,
        source.faces,source.lower,source.upper};
    auto& part=proxy.chambers[chamber];const bool created=!part.body;
    if(created) {
        const char* names[]{"BVR_seated0_127","BVR_seated1_127","BVR_seated2_127","BVR_seated3_127","BVR_seated4_127","BVR_seated5_127"};
        if(!createFineContactBody127(proxy.world,mesh,names[chamber],part.body,part.data))return false;
    }
    Matrix rest;std::memcpy(rest.m,source.rest,sizeof(rest.m));
    const Matrix pose=multiply(boneWorld,inverseRigid(rest));
    auto* raw=field<void*>(part.body,0x2b8);using Transform=void (*)(const void*,const float*,int);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto set=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    auto* data=static_cast<FineCylinderData118*>(part.data);
    if(!raw||!callback||!set||!data||!rigidMatrix(rest)||!rigidMatrix(pose)||
       reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback) {
        clearFineChamberContact127(chamber);return false;
    }
    data->roundRaw=reinterpret_cast<uintptr_t>(field<void*>(proxy.roundBody,0x2b8));
    data->meshRaw=reinterpret_cast<uintptr_t>(raw);
    if(!part.positioned||std::memcmp(part.pose.m,pose.m,sizeof(pose.m))) {
        float native[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=pose.m[r*4+c];
        set(raw,native);callback(raw)(raw,native,0);part.pose=pose;part.positioned=true;
    }
    if(created){static unsigned reports=0;if(reports++<96)
        log("Native occupied chamber contact127: chamber=%u epoch=%llu ownedRound=1 saved=0",chamber,static_cast<unsigned long long>(epoch));}
    return true;
}
bool readNativeRevolverChamberContact127(uint64_t epoch,unsigned chamber,Matrix& bodyWorld,uint64_t& queries) {
    bodyWorld=identity();queries=0;
    const auto& proxy=fineCylinderProbe118;
    if(chamber>=6||physicsDepth||destructionDepth||proxy.retiring||epoch!=proxy.epoch||
       nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId()||
       !nativeHandWorldReady(epoch,proxy.world))return false;
    const auto& part=proxy.chambers[chamber];
    if(!part.body||!part.data||!worldContains(proxy.world,0x20,reinterpret_cast<uintptr_t>(part.body)))return false;
    const auto* data=static_cast<FineCylinderData118*>(part.data);queries=data->targetQueries.load();
    const auto raw=field<void*>(part.body,0x2b8);
    const auto get=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMatrix");
    if(!raw||!get)return false;float native[16]{};get(raw,native);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)bodyWorld.m[r*4+c]=native[c*4+r];
    return rigidMatrix(bodyWorld);
}
unsigned readNativeFineCylinderProbe118(uint64_t epoch,Matrix& pose,uint64_t& queries,uint64_t& created,uint64_t& destroyed,uint64_t& invalid,uint64_t& bodyQueries) {
    pose=identity();queries=fineQueries118.load();created=fineCreated118.load();destroyed=fineDestroyed118.load();invalid=fineInvalid118.load();
    bodyQueries=fineBodyQueries118.load();
    const auto& proxy=fineCylinderProbe118;
    if(nativeAmmoOwnerThread108.load(std::memory_order_acquire)!=GetCurrentThreadId()||
       physicsDepth||destructionDepth||epoch!=proxy.epoch||!proxy.body||proxy.retiring||
       !nativeHandWorldReady(epoch,proxy.world)||!worldContains(proxy.world,0x20,reinterpret_cast<uintptr_t>(proxy.body)))return 0;
    const auto raw=field<void*>(proxy.body,0x2b8);
    const auto get=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMatrix");
    if(!raw||!get)return 0;float native[16]{};get(raw,native);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=native[c*4+r];
    return rigidMatrix(pose)?(proxy.roundBody?3u:1u):0;
}
