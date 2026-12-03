// SPDX-License-Identifier: GPL-3.0-or-later
// Moving forend surface, scoped to the current physical support hand. Convex
// grouping retains source vertices/boundaries; plane error is bounded at30nm.
namespace {
std::atomic<uint64_t> pumpCreated129{},pumpDestroyed129{},pumpQueries129{},pumpInvalid129{};
struct PumpSurfaceData129 {
    const ImmutableMeshWindows windows;
    std::atomic<uintptr_t> handRaw{},meshRaw{};
    std::atomic<uint64_t> handQueries{};
    PumpSurfaceData129():windows(pumpContact129::vertices,pumpContact129::vertexCount,
        pumpContact135::indices,pumpContact135::counts,pumpContact135::attributes,pumpContact135::faceCount){}
    static void collide(PrivateUserMeshDescriptor* descriptor) {
        if(!descriptor)return;descriptor->faceCount=0;
        auto* data=static_cast<PumpSurfaceData129*>(descriptor->user);if(!data)return;
        ++pumpQueries129;
        for(unsigned i=0;i<3;++i)if(!std::isfinite(descriptor->lower[i])||!std::isfinite(descriptor->upper[i])||
            descriptor->lower[i]>descriptor->upper[i]){++pumpInvalid129;return;}
        if(descriptor->thread<0||descriptor->thread>64){++pumpInvalid129;return;}
        const auto packet=data->windows.select(descriptor->lower,descriptor->upper);
        descriptor->faceCount=packet.faces;descriptor->stride=12;descriptor->vertices=pumpContact129::vertices;
        descriptor->indices=packet.indices;descriptor->counts=packet.counts;descriptor->attributes=packet.attributes;
        if(data->handRaw.load()&&reinterpret_cast<uintptr_t>(descriptor->objectBody)==data->handRaw.load()&&
           reinterpret_cast<uintptr_t>(descriptor->meshBody)==data->meshRaw.load())++data->handQueries;
    }
    static void destroy(void* value) {
        // Native collision owns the allocation. No engine queries at teardown.
        if(auto* data=static_cast<PumpSurfaceData129*>(value)){++pumpDestroyed129;delete data;}
    }
};
// R24 diagnostic: why a gripped pump lost its slide proxy or binding (bounded).
// 1 no hand lease for the pump side, 2 hand epoch/world not ready, 3 gun owner gone,
// 4-8 proxy retiring/epoch/gun/world/side changed, 9 borrowed slide part unreadable,
// 10 borrowed body changed, 11 proxy transform callback, 12 pump hand body retired,
// 13 pump hand shape changed outside the pump pose, 14 script clear.
void pumpClearReason129(int why) {
    if(pumpBinding136.grip.phase()==PumpGripPhase136::Empty)return;
    static unsigned reports=0;
    if(log&&reports++<24)log("Native pump proxy clear: reason=%d phase=%u side=%u holdingSide=%u lease=%llu bindingHand=%llu",why,
        static_cast<unsigned>(pumpBinding136.grip.phase()),pumpContactProxy129.side,scriptGunPhysicalHand(pumpContactProxy129.epoch,1),
        static_cast<unsigned long long>(pumpContactProxy129.side<2?bodyLeases.at(pumpContactProxy129.side):0),
        static_cast<unsigned long long>(pumpBinding136.grip.identity().hand));
}
void clearPumpContactProxy129(bool teardown) {
    auto& proxy=pumpContactProxy129;
    if(!proxy.body){clearPumpBinding136();proxy={};return;}
    if(teardown){clearPumpBinding136();proxy={};return;}
    if(proxy.ownerThread!=GetCurrentThreadId())return;
    if(physicsDepth||destructionDepth||grabIntent.busy()) {
        clearPumpBinding136();
        proxy.retiring=true;proxy.handBody=nullptr;
        if(proxy.data)static_cast<PumpSurfaceData129*>(proxy.data)->handRaw=0;
        return;
    }
    const auto old=proxy;clearPumpBinding136();proxy={};
    if(!old.borrowedCarrier)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(old.world,old.body);
}
void retirePumpContactBody129(void* world,void* body,bool shapeChange) {
    auto& proxy=pumpContactProxy129;
    if(!body||!proxy.body||(world&&world!=proxy.world))return;
    if(body==proxy.handBody) {
        if(!shapeChange||!pumpBinding136.mutation){pumpClearReason129(shapeChange?13:12);clearPumpBinding136();}
        proxy.handBody=nullptr;
        if(proxy.data)static_cast<PumpSurfaceData129*>(proxy.data)->handRaw=0;
    }
    if(body==proxy.body) {
        clearPumpBinding136();
        if(shapeChange){proxy.data=nullptr;proxy.handBody=nullptr;proxy.retiring=true;}
        else proxy={};
    }
}
// R24: drawn every frame the slide proxy is live (display only), so "Show grip
// zones" shows a stable zone on the slide instead of one that appears only
// when every acquisition precondition happens to pass.
Vec3 pumpZoneA129{},pumpZoneB129{};
// The point of the slide's long axis nearest to `p` (the slide centre until
// the axis is known).
Vec3 pumpZonePoint129(const Vec3& p){
    const auto& proxy=pumpContactProxy129;
    const Vec3 ab=subtract(pumpZoneB129,pumpZoneA129);const float length2=dot(ab,ab);
    if(!finite(pumpZoneA129)||!finite(pumpZoneB129)||length2<1e-8f)return proxy.slide;
    const float t=std::clamp(dot(subtract(p,pumpZoneA129),ab)/length2,0.f,1.f);
    return {pumpZoneA129.x+ab.x*t,pumpZoneA129.y+ab.y*t,pumpZoneA129.z+ab.z*t};
}
// R29 diagnostic (bounded): how far the drawn zone tube was moved from the Newton slide
// (the held render shift) and the tube's length, logged while zones are shown.
void logPumpZoneDrawn129(const Vec3& at){
    static unsigned reports=0;static uint64_t last=0;const auto now=GetTickCount64();
    if(reports>=24||now-last<500)return;
    const auto& proxy=pumpContactProxy129;const Vec3 shift=subtract(at,proxy.slide);
    const Vec3 ab=subtract(pumpZoneB129,pumpZoneA129);
    ++reports;last=now;
    log("Pump zone drawn: tube=%.3f shift=%.3f side=%u",std::sqrt(dot(ab,ab)),std::sqrt(dot(shift,shift)),proxy.side);
}void publishPumpZone129() {
    const auto& proxy=pumpContactProxy129;
    if(proxy.body&&!proxy.retiring&&finite(proxy.slide)&&!nativePumpGripHeld136(proxy.epoch,proxy.gun)){
        // R29 (user on 1327: the zone's "location makes absolutely no sense"): the zone was
        // one sphere at the tube section nearest the operating hand, so a hand coming from
        // the receiver drew it at the slide's REAR TIP, below the fore-end. The reach is a
        // tube along the slide; it is now drawn as that tube (rear end, centre, front end).
        Vec3 at=proxy.slide;
        // R29 (user on 1327: the pump zone's "location makes absolutely no sense"): the slide
        // pose here is the Newton gun's, but the gun is drawn on the controller (held render
        // shift). The zone is drawn on the DRAWN slide: the last applied correction of the
        // holding hand maps the Newton pose to the drawn one.
        Matrix drawn=identity();const unsigned holding=proxy.side<2?1-proxy.side:2;
        const bool shifted=holding<2&&heldRenderLastCorrection(proxy.epoch,holding,drawn);
        const Vec3 parts[3]{pumpZoneA129,at,pumpZoneB129};const auto now=GetTickCount64();
        for(unsigned i=0;i<3;++i){
            Vec3 p=finite(parts[i])?parts[i]:at;
            if(i==1){Vec3 shown=p;if(shifted){const Vec3 moved=transform(drawn,p);if(finite(moved))shown=moved;}logPumpZoneDrawn129(shown);}
            // R37 U1 row 14: the tube is published on the Newton gun (frame: the holding hand's held
            // item) and drawn each render with THIS render's correction (was: the last render's
            // correction baked into a world point, one render plus one update behind).
            if(holding<2)publishFramedGripZone(proxy.epoch,static_cast<unsigned>(GripTune::PumpZone),p,gripTune(GripTune::PumpZone),
                holding==0?GripZoneHeldLeft:GripZoneHeldRight,1+i);
            else gripZones().publish(GripTune::PumpZone,p,gripTune(GripTune::PumpZone),now,1+i);
        }
    }
}
void publishPumpHand129() {
    auto& proxy=pumpContactProxy129;if(!proxy.data&&!proxy.borrowedCarrier)return;
    const auto* hand=proxy.side<2?bodyLeases.find(bodyLeases.at(proxy.side)):nullptr;
    auto* body=hand&&hand->epoch==proxy.epoch&&hand->world==reinterpret_cast<uintptr_t>(proxy.world)?
        reinterpret_cast<void*>(hand->body):nullptr;
    if(body&&!worldContains(proxy.world,0x20,reinterpret_cast<uintptr_t>(body)))body=nullptr;
    proxy.handBody=body;
    if(proxy.data)static_cast<PumpSurfaceData129*>(proxy.data)->handRaw=body&&hand->warmed?
        reinterpret_cast<uintptr_t>(field<void*>(body,0x2b8)):0;
}
void validatePumpContactProxy129(void* world) {
    auto& proxy=pumpContactProxy129;if(!proxy.body||proxy.world!=world)return;
    unsigned kind=2;EntityIdentity gun;const auto now=GetTickCount64();
    // R88j (pumpFreezeKept136): while a headset input loss keeps the slide grip (and its settling window after the
    // return), the gun display owner, the physical gun hand and the script refresh are absent by design (no
    // presentation, no interaction); the proxy keeps its identity. The gun entity, world and body checks remain.
    const bool kept=pumpFreezeKept136()&&pumpBinding136.grip.identity().gun==proxy.gun;
    if(kept)gun=proxy.gun;
    bool valid=proxy.side<2&&(kept||scriptGunPhysicalHand(proxy.epoch,1)==1-proxy.side)&&
        !proxy.retiring&&proxy.ownerThread==GetCurrentThreadId()&&nativePhysicalToolsEnabled()&&
        nativeHandWorldReady(proxy.epoch,world)&&(kept||(now>=proxy.stamp&&now-proxy.stamp<=100))&&
        (kept||(scriptGunDisplayOwner(proxy.epoch,kind,gun)&&kind==1&&gun==proxy.gun))&&
        worldContains(world,0x20,reinterpret_cast<uintptr_t>(proxy.body));
    if(valid) {
        auto* fresh=reinterpret_cast<unsigned char* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&gun);
        valid=fresh&&!fresh[0x610];
    }
    if(valid&&proxy.borrowedCarrier)valid=borrowedShotgunPartLive(world,gun,proxy.body,proxy.bodyID);
    if(!valid){clearPumpContactProxy129();return;}
    publishPumpHand129();
}
bool createPumpContactBody129(void* world) {
    const auto module=GetModuleHandleW(L"Newton.dll");
    using Make=void* (*)(const void*,const float*,const float*,void*,void (*)(PrivateUserMeshDescriptor*),void*,void (*)(void*),void*,void*,int);
    const auto make=procedure<Make>(module,"NewtonCreateUserMeshCollision");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    if(!make||!release)return false;
    auto* data=new(std::nothrow) PumpSurfaceData129;if(!data)return false;
    if(!data->windows.valid()){delete data;return false;}
    const Vec3 lo{pumpContact129::lower[0],pumpContact129::lower[1],pumpContact129::lower[2]};
    const Vec3 hi{pumpContact129::upper[0],pumpContact129::upper[1],pumpContact129::upper[2]};
    const float lower[4]{lo.x,lo.y,lo.z,0},upper[4]{hi.x,hi.y,hi.z,0};
    auto* raw=make(field<void*>(world,0x240),lower,upper,data,PumpSurfaceData129::collide,nullptr,
        PumpSurfaceData129::destroy,nullptr,nullptr,9119);
    if(!raw){delete data;return false;}++pumpCreated129;
    auto* body=adoptNativeStaticMeshBody129(world,raw,lo,hi,"BVR_pump129",release);
    if(!body)return false;
    pumpContactProxy129.world=world;pumpContactProxy129.body=body;pumpContactProxy129.data=data;
    pumpContactProxy129.ownerThread=GetCurrentThreadId();return true;
}
}
void clearAllNativePumpContact129(){clearPumpContactProxy129();}
void clearNativePumpContactScript129(uint64_t epoch,const EntityIdentity& gun) {
    if(pumpContactProxy129.epoch==epoch&&pumpContactProxy129.gun==gun)pumpClearReason129(14);
    clearNativePumpContact129(epoch,gun);
}
void clearNativePumpContact129(uint64_t epoch,const EntityIdentity& gun) {
    if(pumpContactProxy129.epoch==epoch&&pumpContactProxy129.gun==gun)clearPumpContactProxy129();
}
bool updateNativePumpContact129(uint64_t epoch,const EntityIdentity& gun,const Matrix& boneWorld) {
    if(physicsDepth||destructionDepth||grabIntent.busy()||!nativePhysicalToolsEnabled()||!rigidMatrix(boneWorld))return false;
    unsigned kind=2;EntityIdentity current;
    if(!scriptGunDisplayOwner(epoch,kind,current)||kind!=1||current!=gun)return false;
    const unsigned holdingSide=scriptGunPhysicalHand(epoch,1);
    if(holdingSide>1)return false;
    const unsigned side=1-holdingSide;
    auto& proxy=pumpContactProxy129;
    // R24: every clear while the pump is gripped records why (bounded).
    const auto reject=[&](int why){pumpClearReason129(why);clearNativePumpContact129(epoch,gun);return false;};
    const auto* hand=bodyLeases.find(bodyLeases.at(side));
    auto* world=hand?reinterpret_cast<void*>(hand->world):nullptr;
    if(!hand)return reject(1);
    if(hand->epoch!=epoch||!nativeHandWorldReady(epoch,world))return reject(2);
    auto* owner=reinterpret_cast<unsigned char* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&gun);
    if(!owner||owner[0x610])return reject(3);
    if(proxy.body&&(proxy.retiring||proxy.epoch!=epoch||proxy.gun!=gun||proxy.world!=world||proxy.side!=side)){
        // Revoke only the old mechanism's hand before its contact role changes.
        // An unexpected owner switch cannot transfer a consumed grip edge.
        if(proxy.side!=side&&pumpBinding136.grip.phase()!=PumpGripPhase136::Empty)
            requestNativeHandRelease(pumpBinding136.grip.identity().hand);
        pumpClearReason129(proxy.retiring?4:proxy.epoch!=epoch?5:proxy.gun!=gun?6:proxy.world!=world?7:8);
        clearPumpContactProxy129();
    }
    if(proxy.retiring)return false;
    {
        // The socket frame has the generated rest rotation (identity); the slide's
        // bounds centre sits at (centre - rest origin) in it.
        const Vec3 centre{(pumpContact129::lower[0]+pumpContact129::upper[0])*.5f-pumpContact129::rest[3],
            (pumpContact129::lower[1]+pumpContact129::upper[1])*.5f-pumpContact129::rest[7],
            (pumpContact129::lower[2]+pumpContact129::upper[2])*.5f-pumpContact129::rest[11]};
        proxy.slide=transform(boneWorld,centre);
        // R27 (user: the zone's "radius didn't match the shotgun pump slide at
        // all"): the zone was one ball on the centre of a 17.4 x 4.3 x 4.6 cm
        // slide. It is now a tube round the slide: the reach is measured to the
        // nearest point of the slide's long axis (pumpZonePoint129).
        const float half[3]{(pumpContact129::upper[0]-pumpContact129::lower[0])*.5f,(pumpContact129::upper[1]-pumpContact129::lower[1])*.5f,
            (pumpContact129::upper[2]-pumpContact129::lower[2])*.5f};
        unsigned longest=0;for(unsigned a=1;a<3;++a)if(half[a]>half[longest])longest=a;
        const float thick=std::max(half[(longest+1)%3],half[(longest+2)%3]);
        Vec3 a=centre,b=centre;const float reach=std::max(0.f,half[longest]-thick);
        (longest==0?a.x:longest==1?a.y:a.z)-=reach;(longest==0?b.x:longest==1?b.y:b.z)+=reach;
        pumpZoneA129=transform(boneWorld,a);pumpZoneB129=transform(boneWorld,b);
    }
    if(physicalWeaponOwnerKind(owner)==1){
        void* body=nullptr;Matrix pose;
        if(!readBorrowedShotgunPart(epoch,world,gun,1,body,pose))return reject(9);
        if(proxy.body&&(!proxy.borrowedCarrier||proxy.body!=body)){pumpClearReason129(10);clearPumpContactProxy129();if(proxy.retiring)return false;}
        proxy.world=world;proxy.body=body;proxy.data=nullptr;proxy.borrowedCarrier=true;
        proxy.bodyID=copyEntityIdentity(static_cast<unsigned char*>(body)+0x30);
        proxy.ownerThread=GetCurrentThreadId();proxy.epoch=epoch;proxy.gun=gun;proxy.side=side;
        proxy.pose=pose;proxy.positioned=true;proxy.stamp=GetTickCount64();publishPumpHand129();publishPumpZone129();return true;
    }
    if(!proxy.body&&!createPumpContactBody129(world))return false;
    proxy.epoch=epoch;proxy.gun=gun;proxy.side=side;
    Matrix rest;std::memcpy(rest.m,pumpContact129::rest,sizeof(rest.m));
    const Matrix pose=multiply(boneWorld,inverseRigid(rest));
    auto* raw=field<void*>(proxy.body,0x2b8);using Transform=void (*)(const void*,const float*,int);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto callback=procedure<Transform (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    const auto set=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    auto* data=static_cast<PumpSurfaceData129*>(proxy.data);
    if(!raw||!data||!callback||!set||!rigidMatrix(rest)||!rigidMatrix(pose)||
       reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback)return reject(11);
    data->meshRaw=reinterpret_cast<uintptr_t>(raw);
    if(!proxy.positioned||std::memcmp(proxy.pose.m,pose.m,sizeof(pose.m))) {
        float native[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=pose.m[r*4+c];
        set(raw,native);callback(raw)(raw,native,0);proxy.pose=pose;proxy.positioned=true;
    }
    proxy.stamp=GetTickCount64();publishPumpHand129();publishPumpZone129();return true;
}
bool pumpZoneReach129(uint64_t epoch,unsigned side,const Matrix& handRoot,float& distance);
bool pumpBlockedTrackedReach129(uint64_t epoch,unsigned side,uint64_t ticket,float& distance);
// R87 diagnostic: which readiness check refused last (1 proxy, 2 stale proxy, 3 hand/tool/travel, 4 not in zone) and the
// physical / tracked reach in mm (-1 not measured); read by the bounded pump refusal log.
unsigned pumpReadyWhy129=0;float pumpReadyReachMm129=-1.f,pumpReadyTrackedMm129=-1.f;
bool nativePumpContactReady129(uint64_t epoch,const EntityIdentity& gun,const Matrix& parent) {
    const auto& proxy=pumpContactProxy129;
    const unsigned side=proxy.side;
    if(side>1||!proxy.body||proxy.retiring||
       proxy.epoch!=epoch||proxy.gun!=gun||proxy.ownerThread!=GetCurrentThreadId()||
       !nativeHandWorldReady(epoch,proxy.world)){pumpReadyWhy129=1;return false;}
    pumpReadyReachMm129=pumpReadyTrackedMm129=-1.f;
    const auto now=GetTickCount64();if(now<proxy.stamp||now-proxy.stamp>100){pumpReadyWhy129=2;return false;}
    const auto* hand=bodyLeases.find(bodyLeases.at(side));unsigned tool=99;bool warming=false;
    Matrix closed,rear;HandBodyState body;Matrix local[19];bool warmed=false;
    if(!hand||!nativeHandToolObservation130(epoch,side,tool,warming)||tool!=0||warming||
       !pumpHandTravel136(appliedFits[side],parent,closed,rear)||
       !readNativeHandBody(hand->id,body,local,warmed)||!warmed){pumpReadyWhy129=3;return false;}
    // R24 (user headset report on 1269: "can't grip it again", "the radius
    // doesn't match the slide"): readiness is the drawn grip zone on the slide,
    // or touching it. The former exact-touch plus 69-degree hand-orientation
    // requirement was rarely met by a real reach; the authored pump pose aligns
    // the hand after acquisition. A fresh grip press is still required by the
    // acquisition (sampleNativePumpGrip136), so nothing grips automatically.
    float distance=-1.f;pumpReadyWhy129=0;
    const bool reach=pumpZoneReach129(epoch,side,body.pose,distance);pumpReadyReachMm129=distance*1000.f;
    if(reach)return true;
    Vec3 point,normal;if(pumpSurfaceTouch136(point,normal))return true;
    // R87 (1802 r87s60a tr-pumpsoundleft): the physical hand was held 19 cm off its controller by the
    // gun the other hand holds ("Free hand stuck ... contact mass 2.98 otherHandHolds=1"), so its points
    // fell outside the zone ("Pump acquisition refused: why=2") although the player's hand is at the slide.
    const bool tracked=pumpBlockedTrackedReach129(epoch,side,hand->id,distance);pumpReadyTrackedMm129=distance*1000.f;
    if(!tracked)pumpReadyWhy129=4;
    return tracked;
}
// R87 (pump_grab_priority.h): the controller-driven hand root is in the pump zone while the physical
// hand is held back by a body of the very shotgun the other hand holds. Distance in metres.
bool pumpBlockedTrackedReach129(uint64_t epoch,unsigned side,uint64_t ticket,float& distance){
    distance=-1.f;const auto& proxy=pumpContactProxy129;
    if(side>1||physicsDepth||destructionDepth||!proxy.body||proxy.retiring||proxy.epoch!=epoch||!finite(proxy.slide)||
       bodyLeases.at(side)!=ticket)return false;
    const auto& other=gameplayHolds[1-side];
    PumpReachInput in;
    in.trackedValid=handRequests[side].tracked&&!handRequests[side].retainedSafe&&rigidMatrix(handRequests[side].target);
    in.otherHandHoldsGun=other.body&&!other.releasePending&&other.epoch==epoch&&other.semantic.entityID==proxy.gun;
    if(!in.trackedValid||!in.otherHandHoldsGun)return false;
    NativeHandTouch contacts[128];unsigned count=0;
    if(readNativeHandTouches(ticket,handPhysicsSteps[side],contacts,count))
        for(const auto& a:weaponAssemblies){
            if(a.world!=proxy.world||a.identity!=proxy.gun||!weaponAssemblyLive(a))continue;
            for(unsigned i=0;i<count&&!in.touchingThatGun;++i)
                for(unsigned p=0;p<a.count;++p)if(contacts[i].body==a.bodies[p].wrapper){in.touchingThatGun=true;break;}
        }
    // The tracked root against the slide as drawn (as pumpZoneReach129), root only: the blocked
    // physical hand's points are exactly what cannot be trusted here.
    Matrix drawn=identity(),back=identity();
    if(heldRenderLastCorrection(epoch,1-side,drawn)&&rigidMatrix(drawn))back=inverseRigid(drawn);
    const Vec3 root=transform(back,heldPosition(handRequests[side].target));
    const Vec3 offset=subtract(root,pumpZonePoint129(root));
    in.trackedDistance=std::sqrt(dot(offset,offset));in.zone=gripTune(GripTune::PumpZone);
    distance=in.trackedDistance;
    return pumpBlockedTrackedReach(in);
}
bool pumpZoneReach129(uint64_t epoch,unsigned side,const Matrix& handRoot,float& distance){
    const auto& proxy=pumpContactProxy129;distance=-1.f;
    if(side>1||!proxy.body||proxy.retiring||proxy.epoch!=epoch||!finite(proxy.slide))return false;
    const float zone=gripTune(GripTune::PumpZone);
    // R29: the slide is reached where it is DRAWN (the gun follows the controller by
    // the held render shift); hand points are mapped into the Newton gun's frame.
    Matrix drawn=identity(),back=identity();
    if(heldRenderLastCorrection(epoch,1-side,drawn)&&rigidMatrix(drawn))back=inverseRigid(drawn);
    const Vec3 rootPoint=transform(back,{handRoot.m[3],handRoot.m[7],handRoot.m[11]});
    const Vec3 section=pumpZonePoint129(rootPoint);
    const Vec3 root=subtract(rootPoint,section);
    distance=std::sqrt(dot(root,root));
    HandPoints hand;float nearest=-1.f;
    if(readNativeHandPoints(epoch,side,hand)){
        for(auto& point:hand.point)point=transform(back,point);
        const int chosen=hand.select(section,-1,nearest);
        if(chosen>=0){
            const Vec3 d=subtract(hand.point[chosen],pumpZonePoint129(hand.point[chosen]));
            distance=std::min(distance,std::sqrt(dot(d,d)));
        }
    }
    return distance<=zone;
}
bool readNativePumpContact129(uint64_t epoch,Matrix& pose,uint64_t& queries,uint64_t& created,
    uint64_t& destroyed,uint64_t& invalid) {
    pose=identity();queries=0;created=pumpCreated129.load();destroyed=pumpDestroyed129.load();invalid=pumpInvalid129.load();
    const auto& proxy=pumpContactProxy129;
    if(!proxy.body||(!proxy.data&&!proxy.borrowedCarrier)||proxy.retiring||proxy.ownerThread!=GetCurrentThreadId()||
       physicsDepth||destructionDepth||proxy.epoch!=epoch||!nativeHandWorldReady(epoch,proxy.world)||
       !worldContains(proxy.world,0x20,reinterpret_cast<uintptr_t>(proxy.body)))return false;
    const auto raw=field<void*>(proxy.body,0x2b8);
    const auto get=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMatrix");
    if(!raw||!get)return false;float native[16]{};get(raw,native);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=native[c*4+r];
    queries=proxy.data?static_cast<PumpSurfaceData129*>(proxy.data)->handQueries.load():0;
    return rigidMatrix(pose);
}
