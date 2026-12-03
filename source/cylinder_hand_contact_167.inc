// SPDX-License-Identifier: GPL-3.0-or-later
// Exact source cylinder, separate from the ammunition-only representation.
// Owner-idle publication; Newton callbacks consume immutable mesh packets.
namespace {
std::atomic<uint64_t> cylinderHandCreated167{},cylinderHandDestroyed167{},cylinderHandQueries167{},cylinderHandInvalid167{};
std::atomic<uint64_t> cylinderHandBodyQueries167{};
struct CylinderHandMesh167 {
    const ImmutableMeshWindows windows;
    std::atomic<uintptr_t> peerRaw{},bodyRaw{};
    CylinderHandMesh167():windows(privateRevolverCollision::cylinderVertices,
        sizeof(privateRevolverCollision::cylinderVertices)/sizeof(float)/3,
        privateRevolverCollision::cylinderIndices,privateRevolverCollision::cylinderCounts,
        privateRevolverCollision::cylinderAttributes,privateRevolverCollision::triangleCount){}
    static void collide(PrivateUserMeshDescriptor* descriptor){
        if(!descriptor)return;descriptor->faceCount=0;
        auto* data=static_cast<CylinderHandMesh167*>(descriptor->user);if(!data)return;
        ++cylinderHandQueries167;
        for(unsigned i=0;i<3;++i)if(!std::isfinite(descriptor->lower[i])||!std::isfinite(descriptor->upper[i])||
            descriptor->lower[i]>descriptor->upper[i]){++cylinderHandInvalid167;return;}
        if(descriptor->thread<0||descriptor->thread>64){++cylinderHandInvalid167;return;}
        const auto packet=data->windows.select(descriptor->lower,descriptor->upper);
        descriptor->faceCount=packet.faces;descriptor->stride=12;descriptor->vertices=privateRevolverCollision::cylinderVertices;
        descriptor->indices=packet.indices;descriptor->counts=packet.counts;descriptor->attributes=packet.attributes;
        if(data->peerRaw.load()&&reinterpret_cast<uintptr_t>(descriptor->objectBody)==data->peerRaw.load()&&
           reinterpret_cast<uintptr_t>(descriptor->meshBody)==data->bodyRaw.load())++cylinderHandBodyQueries167;
    }
    static void destroy(void* user){
        // The native collision owns this immutable packet allocation. Never
        // query an engine/world/peer from a collision destruction callback.
        if(auto* data=static_cast<CylinderHandMesh167*>(user)){++cylinderHandDestroyed167;delete data;}
    }
};
bool createCylinderHandBody167(void* world,void*& body,void*& userdata){
    body=userdata=nullptr;const auto module=GetModuleHandleW(L"Newton.dll");
    using Make=void* (*)(const void*,const float*,const float*,void*,void (*)(PrivateUserMeshDescriptor*),void*,void (*)(void*),void*,void*,int);
    const auto make=procedure<Make>(module,"NewtonCreateUserMeshCollision");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    if(!make||!release)return false;
    auto* data=new(std::nothrow) CylinderHandMesh167;if(!data)return false;
    if(!data->windows.valid()){delete data;return false;}
    const auto* lo=privateRevolverCollision::cylinderLower;const auto* hi=privateRevolverCollision::cylinderUpper;
    const Vec3 lower{lo[0],lo[1],lo[2]},upper{hi[0],hi[1],hi[2]};
    const float low[4]{lo[0],lo[1],lo[2],0},high[4]{hi[0],hi[1],hi[2],0};
    // Native material-index interpretation is reserved for userID6; this
    // explicit hand-only role retains the wrapper's native default material.
    auto* raw=make(field<void*>(world,0x240),low,high,data,CylinderHandMesh167::collide,nullptr,
        CylinderHandMesh167::destroy,nullptr,nullptr,9120);
    if(!raw){delete data;return false;}++cylinderHandCreated167;
    body=adoptNativeStaticMeshBody129(world,raw,lower,upper,"BVR_cyl_hand167",release);
    if(!body)return false;userdata=data;return true;
}
void clearCylinderHandContact167(bool teardown){
    if(teardown)clearCylinderPalm181();
    auto& p=cylinderHandContact167;if(!p.body){p={};return;}
    // A registered carrier lends its real body only for pressure observation.
    // Its assembly/native entity owns destruction and all transform writes.
    if(p.borrowedCarrier){p={};return;}
    if(teardown){if(p.data)static_cast<CylinderHandMesh167*>(p.data)->peerRaw=0;p={};return;} // Native bulk destruction owns the allocation.
    if(p.ownerThread!=GetCurrentThreadId())return;
    if(physicsDepth||destructionDepth||grabIntent.busy()){
        p.retiring=true;p.handBody=nullptr;
        if(p.data)static_cast<CylinderHandMesh167*>(p.data)->peerRaw=0;
        return;
    }
    const auto old=p;p={};reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(old.world,old.body);
    if(privatePhysicalRoundSourceFrame()){
        static unsigned reports=0;if(reports++<16)log("Native cylinder hand167 retired: created=%llu destroyed=%llu queries=%llu invalid=%llu bodyQueries=%llu",
            static_cast<unsigned long long>(cylinderHandCreated167.load()),static_cast<unsigned long long>(cylinderHandDestroyed167.load()),
            static_cast<unsigned long long>(cylinderHandQueries167.load()),static_cast<unsigned long long>(cylinderHandInvalid167.load()),
            static_cast<unsigned long long>(cylinderHandBodyQueries167.load()));
    }
}
void retireCylinderHandContact167(void* world,void* body,bool shapeChange){
    auto& p=cylinderHandContact167;if(!body||!p.body||(world&&world!=p.world))return;
    if(body==p.handBody){p.handBody=nullptr;p.joinedStep=p.pressureStep=0;
        if(p.data)static_cast<CylinderHandMesh167*>(p.data)->peerRaw=0;}
    if(body==p.body){
        if(shapeChange){if(p.data)static_cast<CylinderHandMesh167*>(p.data)->peerRaw=0;p.data=nullptr;p.handBody=nullptr;p.retiring=true;}
        else p={};
    }
}
bool cylinderHandOwner167(uint64_t epoch,const EntityIdentity& gun){
    unsigned kind=2;EntityIdentity current;
    return nativePhysicalToolsEnabled()&&scriptGunDisplayOwner(epoch,kind,current)&&kind==0&&current==gun;
}
bool borrowedCylinderLive241(){
    const auto& p=cylinderHandContact167;
    if(!p.borrowedCarrier)return false;
    return borrowedCarrierCylinderLive241(p.world,p.gun,p.body,p.bodyID);
}
bool cylinderHandPeer167(){
    auto& p=cylinderHandContact167;const auto* h=p.side<2?bodyLeases.find(bodyLeases.at(p.side)):nullptr;
    void* peer=h&&h->warmed&&h->epoch==p.epoch&&h->world==reinterpret_cast<uintptr_t>(p.world)?
        reinterpret_cast<void*>(h->body):nullptr;
    if(peer&&!worldContains(p.world,0x20,reinterpret_cast<uintptr_t>(peer)))peer=nullptr;
    if(peer!=p.handBody){p.joinedStep=p.pressureStep=0;p.handBody=peer;}
    if(p.data)static_cast<CylinderHandMesh167*>(p.data)->peerRaw=peer?
        reinterpret_cast<uintptr_t>(field<void*>(peer,0x2b8)):0;
    return peer!=nullptr;
}
void validateCylinderHandContact167(void* world){
    auto& p=cylinderHandContact167;if(!p.body||p.world!=world)return;
    const auto now=GetTickCount64();
    bool valid=p.side<2&&scriptGunPhysicalHand(p.epoch,0)==1-p.side&&
        !p.retiring&&p.ownerThread==GetCurrentThreadId()&&nativeHandWorldReady(p.epoch,world)&&
        now>=p.stamp&&now-p.stamp<=100&&cylinderHandOwner167(p.epoch,p.gun)&&
        worldContains(world,0x20,reinterpret_cast<uintptr_t>(p.body));
    if(valid){
        auto* owner=reinterpret_cast<unsigned char* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&p.gun);
        valid=owner&&!owner[0x610]&&copyEntityIdentity(static_cast<unsigned char*>(p.body)+0x30)==p.bodyID&&
            (!p.borrowedCarrier||borrowedCylinderLive241());
    }
    if(!valid){clearCylinderHandContact167();return;}
    cylinderHandPeer167();
}
bool cylinderHandLive167(uint64_t epoch,const EntityIdentity& gun){
    const auto& p=cylinderHandContact167;const auto now=GetTickCount64();
    return p.side<2&&scriptGunPhysicalHand(epoch,0)==1-p.side&&
        p.body&&(p.data||p.borrowedCarrier)&&!p.retiring&&p.epoch==epoch&&p.gun==gun&&
        p.ownerThread==GetCurrentThreadId()&&now>=p.stamp&&now-p.stamp<=100&&
        nativeHandWorldReady(epoch,p.world)&&cylinderHandOwner167(epoch,gun)&&
        worldContains(p.world,0x20,reinterpret_cast<uintptr_t>(p.body))&&
        copyEntityIdentity(static_cast<unsigned char*>(p.body)+0x30)==p.bodyID&&
        (!p.borrowedCarrier||borrowedCylinderLive241());
}
}
void clearNativeCylinderHandContact167(){
    clearCylinderPalm181();
    if(cylinderHandContact167.ownerThread==GetCurrentThreadId())clearCylinderHandContact167();
}
bool updateNativeCylinderHandContact167(uint64_t epoch,const EntityIdentity& gun,const Matrix& parent,const Matrix& frame,bool active){
    if(physicsDepth||destructionDepth||grabIntent.busy())return false;
    publishCylinderPalm181(epoch,gun,parent,frame,active);
    auto& p=cylinderHandContact167;
    const auto reject=[&](){if(p.epoch==epoch&&p.gun==gun)clearCylinderHandContact167();return false;};
    if(!active)return reject();
    const unsigned holdingSide=scriptGunPhysicalHand(epoch,0);
    if(holdingSide>1)return reject();
    const unsigned side=1-holdingSide;
    Matrix closedFrame;
    if(!rigidMatrix(frame)||!revolverClosedFrame168(parent,closedFrame)||!cylinderHandOwner167(epoch,gun))return reject();
    const auto* h=bodyLeases.find(bodyLeases.at(side));auto* world=h?reinterpret_cast<void*>(h->world):nullptr;
    if(!h||!h->warmed||h->epoch!=epoch||!nativeHandWorldReady(epoch,world))return reject();
    WeaponAssembly* assembly=nullptr;
    for(auto& candidate:weaponAssemblies)if(candidate.world==world&&candidate.identity==gun){
        if(!weaponAssemblyLive(candidate))return reject();
        assembly=&candidate;break;
    }
    auto* owner=reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&gun);
    if(!owner||(physicalWeaponOwnerKind(owner)==0&&!assembly))return reject();
    // A real registered cylinder retains ordinary native filtering. The old
    // off-hand-only proxy must be retired before borrowing its replacement.
    if(p.body&&p.borrowedCarrier!=(assembly!=nullptr))clearCylinderHandContact167();
    if(p.body&&(p.retiring||p.epoch!=epoch||p.gun!=gun||p.world!=world||p.side!=side))clearCylinderHandContact167();
    if(p.retiring)return false;
    if(p.body&&p.ownerThread!=GetCurrentThreadId())return false;
    if(assembly){
        const auto& cylinder=assembly->bodies[5];
        Matrix actual;
        if(!carrierPartPose(*assembly,5,actual))return reject();
        if(!p.body){
            p.world=world;p.body=cylinder.wrapper;p.bodyID=cylinder.identity;
            p.epoch=epoch;p.gun=gun;p.ownerThread=GetCurrentThreadId();
            p.side=side;p.borrowedCarrier=true;
        }
        if(!borrowedCylinderLive241())return reject();
        p.pose=actual;
        p.direction=subtract(Vec3{closedFrame.m[3],closedFrame.m[7],closedFrame.m[11]},
            Vec3{frame.m[3],frame.m[7],frame.m[11]});
        if(!unit(p.direction))p.direction={};
        p.stamp=GetTickCount64();cylinderHandPeer167();return true;
    }
    if(!p.body){
        void* body=nullptr;void* data=nullptr;
        if(!createCylinderHandBody167(world,body,data))return false;
        p.world=world;p.body=body;p.data=data;p.epoch=epoch;p.gun=gun;p.ownerThread=GetCurrentThreadId();
        p.side=side;
        p.bodyID=copyEntityIdentity(static_cast<unsigned char*>(body)+0x30);
    }
    const Matrix pose=multiply(frame,inverseRigid(revolverCylinderRest));
    p.direction=subtract(Vec3{closedFrame.m[3],closedFrame.m[7],closedFrame.m[11]},
        Vec3{frame.m[3],frame.m[7],frame.m[11]});
    if(!unit(p.direction))p.direction={}; // Closed cylinder has no push direction.
    auto* raw=field<void*>(p.body,0x2b8);using Transform=void (*)(const void*,const float*,int);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto set=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    if(!raw||!callback||!set||!rigidMatrix(pose)||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback)return reject();
    if(std::memcmp(p.pose.m,pose.m,sizeof(pose.m))){
        float native[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=pose.m[r*4+c];
        set(raw,native);callback(raw)(raw,native,0);p.pose=pose;
    }
    static_cast<CylinderHandMesh167*>(p.data)->bodyRaw=reinterpret_cast<uintptr_t>(raw);
    p.stamp=GetTickCount64();cylinderHandPeer167();return true;
}
bool nativeCylinderTurnContact(uint64_t epoch,const EntityIdentity& gun,Vec3* point,bool turning,bool maintaining){
    if(physicsDepth||destructionDepth||!cylinderHandLive167(epoch,gun))return false;
    auto& p=cylinderHandContact167;
    const auto* hand=bodyLeases.find(bodyLeases.at(p.side));
    if(!p.borrowedCarrier||!hand||!hand->warmed||hand->body!=reinterpret_cast<uintptr_t>(p.handBody)||
       !handRequests[p.side].tracked||handRequests[p.side].retainedSafe||gameplayHolds[p.side].body||
       !handPhysicsSteps[p.side]||successfulHandSteps[p.side]!=handPhysicsSteps[p.side])return false;
    const auto now=GetTickCount64();
    HandBodyState physical;Matrix rotor;
    bool frames=false;
    if(turning&&handJoints[p.side].snapshot(physical)&&rigidMatrix(physical.pose)){
        const auto raw=field<void*>(p.body,0x2b8);
        if(raw){
            float m[16];getBodyMatrix(raw,m);
            for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j)rotor.m[i*4+j]=m[j*4+i];
            frames=rigidMatrix(rotor);
        }
    }
    NativeHandTouch contacts[128];unsigned count=0;
    if(!readNativeHandTouches(hand->id,handPhysicsSteps[p.side],contacts,count))return false;
    for(unsigned i=0;i<count;++i)if(contacts[i].body==p.body&&finite(contacts[i].position)){
        if(frames){
            p.turnHand=hand->id;p.turnRevision=hand->revision;p.turnTouchAt=now;
            p.turnOnHand=transform(inverseRigid(physical.pose),contacts[i].position);
            p.turnOnCylinder=transform(inverseRigid(rotor),contacts[i].position);
        }
        if(point)*point=contacts[i].position;
        return true;
    }
    // Newton can omit a resting manifold while both contacting surfaces move
    // together. Only a previously grasped contact can survive that interruption.
    if(frames&&maintaining&&p.turnHand==hand->id&&p.turnRevision==hand->revision&&now-p.turnTouchAt<=100){
        const auto onHand=transform(physical.pose,p.turnOnHand),onCylinder=transform(rotor,p.turnOnCylinder);
        const auto gap=subtract(onHand,onCylinder);
        if(privatePhysicalRoundSourceFrame()){
            static unsigned samples=0;
            if(samples++<36)log("Cylinder interrupted grip: separation=%g age=%llu",std::sqrt(dot(gap,gap)),static_cast<unsigned long long>(now-p.turnTouchAt));
        }
        if(dot(gap,gap)<=.002f*.002f){if(point)*point=onCylinder;return true;}
    }
    return false;
}
bool nativeCylinderPressure167(uint64_t epoch,const EntityIdentity& gun){
    if(physicsDepth||destructionDepth||!cylinderHandLive167(epoch,gun))return false;
    auto& p=cylinderHandContact167;const unsigned side=p.side;
    const auto* h=side<2?bodyLeases.find(bodyLeases.at(side)):nullptr;unsigned tool=99;bool warming=true;
    const auto now=GetTickCount64();
    if(!h||!h->warmed||h->body!=reinterpret_cast<uintptr_t>(p.handBody)||gameplayHolds[side].body||
       !handRequests[side].tracked||handRequests[side].retainedSafe||!targetTicks[side]||now<targetTicks[side]||now-targetTicks[side]>100||
       !nativeHandToolObservation130(epoch,side,tool,warming)||tool||warming||!handPhysicsSteps[side]||
       successfulHandSteps[side]!=handPhysicsSteps[side]||p.joinedStep!=handPhysicsSteps[side]||p.pressureStep==p.joinedStep)return false;
    Matrix openPalm181[19];
    if(!cylinderPushPose181(side,openPalm181)||std::memcmp(openPalm181,appliedLocal[side],sizeof(openPalm181)))return false;
    Vec3 inward=p.joinedDirection;if(!unit(inward))return false;
    p.pressureStep=p.joinedStep;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto first=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
    const auto next=procedure<void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
    const auto body0=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody0");
    const auto body1=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody1");
    const auto firstPoint=procedure<void* (*)(const void*)>(module,"NewtonContactJointGetFirstContact");
    const auto nextPoint=procedure<void* (*)(const void*,const void*)>(module,"NewtonContactJointGetNextContact");
    const auto material=procedure<void* (*)(const void*)>(module,"NewtonContactGetMaterial");
    const auto force=procedure<void (*)(const void*,const void*,float*)>(module,"NewtonMaterialGetContactForce");
    if(!first||!next||!body0||!body1||!firstPoint||!nextPoint||!material||!force)return false;
    auto* raw=field<void*>(p.handBody,0x2b8);auto* cylinder=field<void*>(p.body,0x2b8);
    if(!raw||!cylinder||bodyData(raw)!=p.handBody)return false;
    unsigned joints=0,points=0;float pressure=0;
    for(auto* joint=first(raw);joint;joint=next(raw,joint)){
        if(++joints>128)return false;const auto a=body0(joint),b=body1(joint);
        if(!((a==raw&&b==cylinder)||(b==raw&&a==cylinder)))continue;
        for(auto* contact=firstPoint(joint);contact;contact=nextPoint(joint,contact)){
            if(++points>128)return false;auto* value=material(contact);if(!value)return false;
            float f[4]{};force(value,raw,f);const Vec3 reaction{-f[0],-f[1],-f[2]};
            if(!finite(reaction)||dot(reaction,reaction)>1000000.f)return false;
            pressure+=dot(reaction,inward);
        }
    }
    const bool accepted=points&&pressure>.05f;
    if(privatePhysicalRoundSourceFrame()){
        static unsigned reports=0;if((points||accepted)&&reports++<32)
            log("Native cylinder pressure167: step=%llu contacts=%u inwardN=%g accepted=%d",
                static_cast<unsigned long long>(p.joinedStep),points,pressure,accepted);
    }
    return accepted;
}
struct CylinderDepartureCache189 {
    Matrix pose=identity();CylinderContact169 contacts[128]{};unsigned count=0;bool valid=false;
};
// Two adjacent samples, value-only and confined to one owner-idle call. The
// current hand/root/world/cylinder remain fixed for that call. No pointer or
// contact cache survives movement, shape replacement or world destruction.
struct CylinderSample195 {
    Matrix pose=identity();CylinderRawContacts195 raw;NativePenetration primary;bool valid=false;
};
bool cylinderNativeDeparture169(void* world,void* handShape,const Matrix& handPose,void* cylinderShape,
    const Matrix& from,const Matrix& to,unsigned& queries,bool& budget,CylinderDepartureCache189& cache){
    if(!world||!handShape||!cylinderShape||!rigidMatrix(handPose)||!rigidMatrix(from)||!rigidMatrix(to))return false;
    const auto query=procedure<int (*)(const void*,int,const void*,const float*,const void*,const float*,float*,float*,float*,int)>(
        GetModuleHandleW(L"Newton.dll"),"NewtonCollisionCollide");
    auto* rawWorld=field<void*>(world,0x240);auto* rawHand=field<void*>(handShape,0x118);auto* rawCylinder=field<void*>(cylinderShape,0x118);
    if(!query||!rawWorld||!rawHand||!rawCylinder)return false;
    float hand[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)hand[c*4+r]=handPose.m[r*4+c];
    for(unsigned candidate=0;candidate<2;++candidate){
        const auto& pose=candidate?to:from;float part[16]{};
        if(!cache.valid||std::memcmp(cache.pose.m,pose.m,sizeof(pose.m))){
            if(queries>=512){budget=true;return false;}
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)part[c*4+r]=pose.m[r*4+c];
            struct Guarded169 {float points[384]{},normals[384]{},depths[128]{};uint64_t fence=0x32d146cfee9a517bull;} values;
            const int count=query(rawWorld,128,rawHand,hand,rawCylinder,part,values.points,values.normals,values.depths,0);
            ++queries;cache.valid=false;
            if(values.fence!=0x32d146cfee9a517bull||count<=0||count>=128)return false;
            cache.pose=pose;cache.count=unsigned(count);
            for(int i=0;i<count;++i)cache.contacts[i]={{values.points[i*3],values.points[i*3+1],values.points[i*3+2]},
                {values.normals[i*3],values.normals[i*3+1],values.normals[i*3+2]},values.depths[i]};
            cache.valid=true;
        }
        const bool departing=cylinderManifoldDeparture169(from,to,cache.contacts,cache.count,candidate!=0);
        if(privatePhysicalRoundSourceFrame()){
            static unsigned reports=0;if(reports++<32)log("Native cylinder departure169: candidate=%u contacts=%d separating=%d firstDepth=%g firstNormal=(%g,%g,%g)",
                candidate,static_cast<int>(cache.count),departing,cache.contacts[0].depth,cache.contacts[0].normal.x,cache.contacts[0].normal.y,cache.contacts[0].normal.z);
        }
        if(!departing)return false;
    }
    return true;
}
#include "cylinder_query_witness_188.inc"
bool nativeCylinderTravel167(uint64_t epoch,const EntityIdentity& gun,bool closing,float current,
    float wanted,float angle,const Matrix& parent,float& accepted){
    InputIntervalScope143 trace187(epoch,InputInterval143::CylinderTravel187,closing?1:0);
    LARGE_INTEGER start189{};const bool timing189=privateInputTiming143();if(timing189)QueryPerformanceCounter(&start189);
    accepted=current;
    if(physicsDepth||destructionDepth||!std::isfinite(current)||!std::isfinite(wanted)||
       current<0||wanted<current||wanted>1||!std::isfinite(angle))return false;
    // The separate representation covers a free off-hand only. It does not
    // certify the outstanding occupied-hand/world/whole-gun collision paths.
    if(!nativePhysicalToolsEnabled()){accepted=wanted;return true;}
    if(!cylinderHandContact167.body){accepted=wanted;return true;}
    if(!cylinderHandLive167(epoch,gun))return false;
    const auto& p=cylinderHandContact167;const auto* h=bodyLeases.find(bodyLeases.at(p.side));
    if(!h||!h->warmed||h->body!=reinterpret_cast<uintptr_t>(p.handBody))return false;
    auto* shape=field<void*>(p.body,0x130);auto* handShape=field<void*>(p.handBody,0x130);
    const Matrix handPose=field<Matrix>(p.handBody,0x48);
    if(!shape||!handShape||!rigidMatrix(handPose))return false;
    const auto query=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
    const auto frameAt=[&](float progress,Matrix& pose){
        Matrix cylinder,lever,frame;
        if(!revolverMechanismPose(closing,progress,angle,cylinder,lever)||
           !weaponSocketFrame(multiply(parent,cylinder),frame))return false;
        pose=multiply(frame,inverseRigid(revolverCylinderRest));return rigidMatrix(pose);
    };
    unsigned queries=0;bool rawBudget=false;
    const auto rawQuery195=procedure<int (*)(const void*,int,const void*,const float*,const void*,const float*,float*,float*,float*,int)>(
        GetModuleHandleW(L"Newton.dll"),"NewtonCollisionCollide");
    auto* rawWorld195=field<void*>(p.world,0x240);auto* rawHand195=field<void*>(handShape,0x118);auto* rawPart195=field<void*>(shape,0x118);
    bool enabled195=physicsReady&&cylinderNativeReduce195&&rawQuery195&&rawWorld195&&rawHand195&&rawPart195&&
        worldContains(p.world,0x10,reinterpret_cast<uintptr_t>(handShape))&&field<int>(handShape,0x1c)==7&&field<void*>(handShape,0x68)==p.world;
    if(enabled195){
        const auto begin=field<uintptr_t>(handShape,0x128),end=field<uintptr_t>(handShape,0x130),capacity=field<uintptr_t>(handShape,0x138);
        enabled195=begin&&end>=begin&&capacity>=end&&(end-begin)%sizeof(void*)==0&&end-begin>=24*sizeof(void*)&&end-begin<=fittedHandPartCapacity229*sizeof(void*);
    }
    CylinderSample195 samples195[2];unsigned replace195=0,fullQueries195=0;
    float handNative195[16]{};
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)handNative195[c*4+r]=handPose.m[r*4+c];
    const auto sample195=[&](const Matrix& pose)->CylinderSample195* {
        if(!enabled195||!rigidMatrix(pose))return nullptr;
        for(auto& s:samples195)if(s.valid&&!std::memcmp(s.pose.m,pose.m,sizeof(pose.m)))return &s;
        auto& s=samples195[replace195++%2];s.valid=false;float native[16]{};
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=pose.m[r*4+c];
        s.raw={};s.raw.count=rawQuery195(rawWorld195,128,rawHand195,handNative195,rawPart195,native,s.raw.points,s.raw.normals,s.raw.depths,0);
        ++fullQueries195;CylinderNativeContact195 small[128];int count=-1;
        if(!reduceCylinderContacts195(cylinderNativeReduce195,rawWorld195,s.raw,small,count)||!(s.primary=cylinderPrimary195(small,count)).valid){
            enabled195=false;return nullptr; // Entire remaining call uses the old pair-query path.
        }
        s.pose=pose;s.valid=true;return &s;
    };
    const auto penetration=[&](const Matrix& pose){
        if(const auto* s=sample195(pose))return s->primary;
        return queryNativePenetration(query,p.world,handShape,handPose,shape,pose);
    };
    CylinderDepartureCache189 departureCache;
    const auto departure=[&](const Matrix& from,const Matrix& to){
        if(enabled195){
            for(unsigned i=0;i<2;++i){
                const auto* s=sample195(i?to:from);
                if(!s)break;
                if(s->raw.count<=0||s->raw.count>=128)return false;
                CylinderContact169 contacts[128];
                for(int c=0;c<s->raw.count;++c)contacts[c]={{s->raw.points[c*3],s->raw.points[c*3+1],s->raw.points[c*3+2]},
                    {s->raw.normals[c*3],s->raw.normals[c*3+1],s->raw.normals[c*3+2]},s->raw.depths[c]};
                if(!cylinderManifoldDeparture169(from,to,contacts,unsigned(s->raw.count),i!=0))return false;
            }
            if(enabled195)return true;
        }
        return cylinderNativeDeparture169(p.world,handShape,handPose,shape,from,to,queries,rawBudget,departureCache);
    };
    Matrix previous;if(!frameAt(current,previous))return false;
    if(bounds&&field<void*>(handShape,0x118)&&field<void*>(shape,0x118)){
        Matrix parentFrame194;float handNative194[16]{},unitNative194[16]{},hLo194[4]{},hHi194[4]{},pLo194[4]{},pHi194[4]{};
        if(weaponSocketFrame(parent,parentFrame194)){
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){handNative194[c*4+r]=handPose.m[r*4+c];unitNative194[c*4+r]=identity().m[r*4+c];}
            bounds(field<void*>(handShape,0x118),handNative194,hLo194,hHi194);
            bounds(field<void*>(shape,0x118),unitNative194,pLo194,pHi194);
            CylinderBounds194 handBounds194,partBounds194,swept194;
            for(unsigned i=0;i<3;++i){handBounds194.lower[i]=hLo194[i];handBounds194.upper[i]=hHi194[i];
                partBounds194.lower[i]=pLo194[i];partBounds194.upper[i]=pHi194[i];}
            const auto hinge194=transform(parentFrame194,{0,revolverHingeY168*.01f,revolverHingeZ168*.01f});
            const Vec3 axis194{parentFrame194.m[0],parentFrame194.m[4],parentFrame194.m[8]};
            if(cylinderSweptBounds194(partBounds194,previous,hinge194,axis194,
                double(revolverHingeSwing168)*(double(wanted)-double(current)),swept194)&&cylinderBoundsDisjoint194(handBounds194,swept194)){
                accepted=wanted;
                if(timing189){
                    LARGE_INTEGER end194{},frequency194{};QueryPerformanceCounter(&end194);QueryPerformanceFrequency(&frequency194);
                    const double milliseconds194=frequency194.QuadPart?double(end194.QuadPart-start189.QuadPart)*1000./double(frequency194.QuadPart):-1.;
                    static unsigned reports=0;if(reports++<128)log("Private cylinder bounds194: closing=%d from=%g wanted=%g accepted=%g queries=0 milliseconds=%.6f",
                        closing,current,wanted,accepted,milliseconds194);
                }
                return true;
            }
        }
    }
    NativePenetration preceding{};
    // 1078 headset defect #7: the sub-step curve search (cylinderCurve189,
    // ~15 shape queries / 16 Newton collides, measured 48-56 ms per update)
    // ran on every engine update whenever the off-hand was near the swept
    // cylinder, so a 0.22-0.39 s swing stuttered for up to a second. The
    // guard now checks the step endpoint only (1-3 queries): the swing
    // advances when the next pose is clear or departs the existing contact,
    // and holds this step otherwise. A blocked swing stops within one engine
    // step (<= 1/13 of the travel at 60 Hz) of the hand instead of at the
    // exact contact point.
    CylinderGuard167 reason=CylinderGuard167::Clear;NativePenetration rejected;float radius=0;
    {
        Matrix next;if(!frameAt(wanted,next))return false;
        rejected=penetration(next);
        if(!rejected.valid)return false;
        if(!rejected.hit){
            accepted=wanted;
        }else{
            preceding=penetration(previous);
            if(!preceding.valid)return false;
            observeCylinderQuery188(epoch,p.world,handShape,handPose,shape,previous,preceding);
            if(departure(previous,next))accepted=wanted;
            else{accepted=current;reason=rawBudget?CylinderGuard167::Budget:CylinderGuard167::Blocked;}
        }
    }
    if(timing189){
        LARGE_INTEGER end189{},frequency189{};QueryPerformanceCounter(&end189);QueryPerformanceFrequency(&frequency189);
        const double milliseconds189=frequency189.QuadPart?double(end189.QuadPart-start189.QuadPart)*1000./double(frequency189.QuadPart):-1.;
        static unsigned reports=0;if(reports++<128)log("Private cylinder curve189: closing=%d from=%g wanted=%g accepted=%g radius=%g queries=%u reason=%u milliseconds=%.6f",
            closing,current,wanted,accepted,radius,queries,static_cast<unsigned>(reason),milliseconds189);
        static unsigned reports195=0;if(reports195++<128)log("Private cylinder manifold195: enabled=%d fullQueries=%u",enabled195,fullQueries195);
    }
    if(privatePhysicalRoundSourceFrame()&&accepted!=wanted){
        static unsigned reports=0;if(reports++<64)log("Native cylinder travel167: closing=%d from=%g wanted=%g accepted=%g reason=%s queries=%u fromHit=%d fromDepth=%g nextHit=%d nextDepth=%g",closing,current,wanted,accepted,
            reason==CylinderGuard167::Blocked?"contact":reason==CylinderGuard167::Budget?"budget":"unknown",queries,
            preceding.hit,preceding.depth,rejected.hit,rejected.depth);
    }
    return true;
}
