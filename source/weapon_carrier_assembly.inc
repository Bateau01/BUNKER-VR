// SPDX-License-Identifier: GPL-3.0-or-later
// Native Newton links belonging to a single mod-authored prop. Unlike the
// hand attachment, these links ARE part of the held prop's connected graph.
// Native HPL joints remain enumerated unchanged; these five actual user-joint
// identities supplement only the exact registered six-body weapon entity.
namespace {
struct WeaponAssemblyBody {
    WeaponQueryBounds queryBounds;
    void* wrapper=nullptr;
    void* raw=nullptr;
    void* shape=nullptr;
    const void* collision=nullptr;
    EntityIdentity identity{};
};
struct WeaponReleaseReceipt {
    uint64_t serial=0,epoch=0,hand=0,input=0,stamp=0;
    int64_t press=0,frame=0;
    unsigned side=2;
    unsigned reason=0; // 1=fresh intentional release; 2=completed ownership cleanup.
};
uint64_t weaponReleaseSerial=0;
uint64_t weaponAuxSerial241=0;
struct WeaponAssembly {
    void* world=nullptr;
    void* owner=nullptr;
    EntityIdentity identity{};
    WeaponAssemblyBody bodies[9];
    NewtonWeaponJoint links[9]; // The explicit frame index has no self-joint.
    unsigned kind=2,count=0,frame=0;
    bool committed=false;
    // R27 (user: "the pump slide keeps displacing"; natively it is an animated
    // bone, rigid to the gun). The fore-end body is a dynamic Newton body on a
    // spring joint, and the visible j_pump bone was pinned to that body, so
    // every joint error, contact push and one-step lag showed as the slide
    // moving on the gun. The DISPLAYED slide is now the frame body's pose times
    // the commanded joint target (the pose the motor is driving to): rigid on
    // the gun by construction. The Newton body keeps its collision role.
    Matrix pumpCommand=::bvr::identity();bool pumpCommandValid=false;
    // R27 one-hand fore-end hold: the native travel model (pump_inertia.h)
    // owns the command while it runs; a script target of the previous update
    // must not pull the slide back (tick of the last native step).
    uint64_t foreEndBoneTick=0;
    // R35: every shotgun moving part's commanded pose on the frame (the bone
    // pose the script drove); snapShotgunMovingParts353 places the bodies there.
    Matrix partCommand[9]{};bool partCommandValid[9]{};
    // R37 debug 2a item 2 (L6): whether the mechanism script has commanded this part since the
    // assembly was built (the construction command is the body's spawn pose).
    bool partScripted[9]{};
    WeaponReleaseReceipt release;
    RevolverAuxMotion241 auxiliary;
    ShotgunAuxMotion242 shotgunAuxiliary;
};
WeaponAssembly weaponAssemblies[8];

bool weaponAssemblyLive(const WeaponAssembly& a) {
    if(a.kind>1||a.count!=(a.kind==0?6u:9u)||a.frame!=(a.kind==0?2u:7u))return false;
    if(!a.committed||!a.world||!a.owner||!bodyData||
       reinterpret_cast<void* (*)(const EntityIdentity*)>(imageBase+bvr::retail::entity_resolve_id)(&a.identity)!=a.owner)return false;
    if(field<uint8_t>(a.owner,0x610))return false;
    for(unsigned i=0;i<a.count;++i){
        const auto& b=a.bodies[i];
        if(!b.wrapper||!worldContains(a.world,0x20,reinterpret_cast<uintptr_t>(b.wrapper))||
           field<uintptr_t>(b.wrapper,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(b.wrapper,0x128)!=a.world||
           field<void*>(b.wrapper,0x2b8)!=b.raw||!b.raw||bodyData(b.raw)!=b.wrapper||
           copyEntityIdentity(static_cast<unsigned char*>(b.wrapper)+0x30)!=b.identity||
           reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::physics_body_get_lux_owner)(b.wrapper)!=a.owner)return false;
        if(i!=a.frame&&!a.links[i].owns(b.raw,a.bodies[a.frame].raw))return false;
    }
    return true;
}
static int registeredIndexWeaponPart(void* world,const void* raw,void* wrapper,void* shape) {
    for(const auto& assembly:weaponAssemblies){
        if(!assembly.committed||assembly.world!=world||assembly.count>9)continue;
        for(unsigned i=0;i<assembly.count;++i){
            const auto& part=assembly.bodies[i];
            if(part.wrapper==wrapper&&part.raw==raw&&part.shape==shape&&
               part.collision==bodyCollision(raw)&&weaponAssemblyLive(assembly))return static_cast<int>(i);
        }
    }
    return -1;
}
void clearWeaponAssembly(WeaponAssembly& a) {
    // Called BEFORE the native world/body destructor. Do not dereference
    // saved bodies; the joint destructor owns its own synchronous retirement.
    weaponCollisionGroups247.retire(static_cast<unsigned>(&a-weaponAssemblies));
    a.committed=false;
    for(auto& link:a.links)link.release();
    for(auto& body:a.bodies)body={};
    a.world=a.owner=nullptr;a.identity={};
    a.release={};
    a.auxiliary={};
    a.shotgunAuxiliary={};
    // R35: a reused slot must not snap a new gun's parts to the previous gun's commands.
    a.pumpCommand=identity();a.pumpCommandValid=false;a.foreEndBoneTick=0;
    for(unsigned i=0;i<9;++i){a.partCommand[i]=identity();a.partCommandValid[i]=false;a.partScripted[i]=false;}
    a.kind=2;a.count=a.frame=0;
}
}

void retireNativeWeaponAssembly(void* world,void* body) {
    if(!body)flushPrivateWeaponStep754();
    if(!body)weaponPickupLease.retireWorld(reinterpret_cast<uintptr_t>(world));
    if(!body&&weaponPickupConstruction.world==reinterpret_cast<uintptr_t>(world))weaponPickupConstruction={};
    for(auto& a:weaponAssemblies){
        if(a.world!=world)continue;
        bool retire=body==nullptr;
        for(const auto& b:a.bodies)retire=retire||b.wrapper==body;
        if(retire){
            if(body){
                // A part can retire independently. Release every hand owning
                // this exact assembly while all other bodies are still valid;
                // unrelated held props retain their leases and flags.
                for(unsigned side=0;side<2;++side){
                    auto& hold=gameplayHolds[side];
                    if(hold.body&&hold.world==reinterpret_cast<uintptr_t>(world)&&
                       hold.semantic.entityID==a.identity){
                        hold.releasePending=true;
                        releaseGameplayHold(side,__FILE__,__LINE__);
                    }
                }
            }
            clearWeaponAssembly(a);
        }
    }
}

void finishNativeWeaponMotorStep(void* world) {
    if(physicsDepth||destructionDepth)return;
    for(auto& assembly:weaponAssemblies)if(assembly.world==world)
        for(auto& link:assembly.links)link.finishStep();
}

bool nativeWeaponAssemblyJointCount(void* world,void* body,unsigned& count) {
    count=0;
    for(const auto& a:weaponAssemblies){
        if(a.world!=world)continue;
        for(unsigned i=0;i<a.count;++i)if(a.bodies[i].wrapper==body){
            if(!weaponAssemblyLive(a))return false;
            count=i==a.frame?a.count-1:1;return true;
        }
    }
    return true; // Ordinary native props have no added link or changed route.
}

bool nativeWeaponAssemblyJoint(void* world,void* body,unsigned index,HeldGraphJoint& out) {
    out={};
    for(const auto& a:weaponAssemblies){
        if(a.world!=world)continue;
        for(unsigned i=0;i<a.count;++i)if(a.bodies[i].wrapper==body){
            if(!weaponAssemblyLive(a))return false;
            unsigned part=i;
            if(i==a.frame){if(index>=a.count-1)return false;part=index<a.frame?index:index+1;}
            else if(index)return false;
            out.identity=reinterpret_cast<uintptr_t>(a.links[part].nativeIdentity());
            out.parent=reinterpret_cast<uintptr_t>(a.bodies[a.frame].wrapper);
            out.child=reinterpret_cast<uintptr_t>(a.bodies[part].wrapper);
            return out.identity!=0;
        }
    }
    return false;
}

bool stageNativeWeaponAssembly(uint64_t epoch,void* world,void* owner,void* const* bodies,unsigned kind) {
    if(kind>1)return false;
    const unsigned count=kind==0?6:9,frame=kind==0?2:7;
    // The exact-file constructor above has already resolved all current bodies,
    // verified shapes/mass and required inactive state, in this same call.
    const auto* state=scriptLifecycle();
    if(!world||!owner||!bodies||!state||state->epoch!=epoch||!scriptExecutionScope()||
       physicsDepth||destructionDepth||!getBodyMatrix||
       !NewtonWeaponJoint::initialize(GetModuleHandleW(L"Newton.dll")))return false;
    const auto ownerID=copyEntityIdentity(static_cast<unsigned char*>(owner)+0x140);
    WeaponAssembly* slot=nullptr;
    for(auto& a:weaponAssemblies){
        if(a.world==world&&a.owner==owner&&a.identity==ownerID){
            if(a.kind!=kind||!weaponAssemblyLive(a))return false;
            for(unsigned i=0;i<count;++i)if(a.bodies[i].wrapper!=bodies[i])return false;
            return true;
        }
        if(!a.world&&!slot)slot=&a;
    }
    if(!slot)return false;
    auto& a=*slot;a.world=world;a.owner=owner;a.identity=ownerID;
    a.kind=kind;a.count=count;a.frame=frame;
    Matrix pose[9];
    for(unsigned i=0;i<count;++i){
        auto& b=a.bodies[i];b.wrapper=bodies[i];b.raw=field<void*>(b.wrapper,0x2b8);
        b.shape=field<void*>(b.wrapper,0x130);b.collision=bodyCollision(b.raw);
        b.identity=copyEntityIdentity(static_cast<unsigned char*>(b.wrapper)+0x30);
        float native[16]{};getBodyMatrix(b.raw,native);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose[i].m[r*4+c]=native[c*4+r];
        if(!rigidMatrix(pose[i])){clearWeaponAssembly(a);return false;}
    }
    const Matrix rootInverse=inverseRigid(pose[frame]);
    for(unsigned i=0;i<count;++i){
        if(i==frame)continue;
        const Matrix relative=multiply(rootInverse,pose[i]);
        // R36 (user on 1404, screenshot: a shotgun held loosely by the stock drew its slide
        // beside the barrel near the muzzle; "have it permanently adhered to the shotgun as one
        // unit, still retaining the animated bone"): a moving part had a commanded pose only once
        // the mechanism script drove it (the authored grip), so before that the slide hung on its
        // spring joint. Every shotgun part now starts with its authored rest pose on the frame as
        // its command, so snapShotgunMovingParts353 keeps it there in every state (world, loose
        // grab, dropped) until the mechanism commands another pose.
        if(kind==1){a.partCommand[i]=relative;a.partCommandValid[i]=true;if(i==3){a.pumpCommand=relative;a.pumpCommandValid=true;}}
        Matrix childAnchor;
        if(!NewtonWeaponJoint::centerFrame(a.bodies[i].raw,childAnchor)||
           !a.links[i].attach(field<void*>(world,0x240),a.bodies[i].raw,a.bodies[frame].raw,
                childAnchor,multiply(relative,childAnchor))){
            clearWeaponAssembly(a);return false;
        }
        // R49: the revolver cylinder and hammer moved off their targets in
        // Newton during proximity sprint. The hard rows constrain both parts
        // to the mechanism's live targets while keeping solid external contact.
        a.links[i].setRigid(true);
    }
    // Brace the shotgun fore-end to its rail (SOMA hinge-brace principle).
    if(a.kind==1&&count>3){
        Matrix start,end;
        if(shotgunPumpPose(0,start)&&shotgunPumpPose(1,end)){
            const auto& parent=shotgunCarrierFrames::parent[3];const auto& inverse=shotgunCarrierFrames::inverseBone[3];
            if(!a.links[3].setBrace(multiply(multiply(parent,start),inverse),multiply(multiply(parent,end),inverse)))
                log("Shotgun fore-end brace unavailable; spring rows retained");
        }
    }
    a.committed=true;
    if(!weaponAssemblyLive(a)){clearWeaponAssembly(a);return false;}
    uintptr_t members[9]{};
    for(unsigned i=0;i<count;++i)members[i]=reinterpret_cast<uintptr_t>(a.bodies[i].wrapper);
    if(!weaponCollisionGroups247.publish(static_cast<unsigned>(&a-weaponAssemblies),members,count)){
        clearWeaponAssembly(a);return false;
    }
    return true;
}

bool inspectNativeWeaponCarrier(uint64_t epoch,const EntityIdentity& owner,bool active,unsigned kind) {
    if(kind>1)return false;
    const auto* state=scriptLifecycle();
    if(!state||!epoch||state->epoch!=epoch||!scriptExecutionScope()||
       physicsDepth||destructionDepth||!getBodyMatrix)return false;
    // Construction/restore inspection does not require an XR hand to exist.
    // The current native map and exact registered assembly establish lifetime;
    // callers that grant input retain their separate gameplay/hand gates.
    void* map=weaponPickupCurrentMap();if(!map)return false;
    for(const auto& a:weaponAssemblies)if(a.world&&a.identity==owner){
        if(a.kind!=kind||field<void*>(map,0x378)!=a.world||!weaponAssemblyLive(a))return false;
        if(active&&weaponContactTrace246()){
            static unsigned reports=0;
            for(unsigned i=0;i<a.count&&reports<128;++i)if(i!=a.frame){
                Vec3 linear,angular;float pose[16]{};getBodyMatrix(a.bodies[a.frame].raw,pose);
                const bool observed=a.links[i].alignmentError(linear,angular);++reports;
                log("Gun assembly248: kind=%u part=%u rootX=%g observed=%u linear=(%g,%g,%g) angular=(%g,%g,%g)",
                    kind,i,pose[12],unsigned(observed),linear.x,linear.y,linear.z,angular.x,angular.y,angular.z);
            }
        }
        for(unsigned i=0;i<a.count;++i){const auto& b=a.bodies[i];
            // Compare current live body fields before dereferencing the shape.
            // This is a construction/activation gate, not a held-body query:
            // holding deliberately changes some of the flags checked here.
            if(field<void*>(b.wrapper,0x130)!=b.shape||bodyCollision(b.raw)!=b.collision||
               !worldContains(a.world,0x10,reinterpret_cast<uintptr_t>(b.shape))||
               field<void*>(b.shape,0x68)!=a.world||
               !weaponCollisionPolygonsEqual(field<void*>(b.shape,0x118),b.collision,
                   kind==0?32768:authoredShotgunRigid::groups[i].triangleFaces)||
               bool(field<uint8_t>(b.wrapper,0xdc))!=active||
               bool(field<uint8_t>(b.wrapper,0x2b0))!=active||
               bool(field<uint8_t>(b.wrapper,0x2d4))!=active)return false;
            float values[16]{};getBodyMatrix(b.raw,values);Matrix pose;
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=values[c*4+r];
            if(!rigidMatrix(pose))return false;
        }
        return true;
    }
    return false;
}
bool inspectNativeRevolverCarrier(uint64_t epoch,const EntityIdentity& owner,bool active) {
    return inspectNativeWeaponCarrier(epoch,owner,active,0);
}
bool inspectNativeShotgunCarrier(uint64_t epoch,const EntityIdentity& owner,bool active) {
    return inspectNativeWeaponCarrier(epoch,owner,active,1);
}

bool driveNativeRevolverCarrierPart(uint64_t epoch,const EntityIdentity& owner,unsigned part,const Matrix& relative) {
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||!scriptExecutionScope()||
       physicsDepth||destructionDepth||part>=6||part==2||!rigidMatrix(relative))return false;
    for(auto& a:weaponAssemblies)if(a.identity==owner&&a.world){
        if(a.kind!=0||!nativeHandWorldReady(epoch,a.world)||!weaponAssemblyLive(a))return false;
        return a.links[part].target(a.bodies[part].raw,a.bodies[2].raw,relative,true);
    }
    return false;
}

static bool sampleWeaponCarrierFrame(uint64_t epoch,const EntityIdentity& owner,Matrix& pose,unsigned kind) {
    pose=identity();const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!bvr_world_ready(state)||
       physicsDepth||destructionDepth||!getBodyMatrix)return false;
    for(const auto& a:weaponAssemblies)if(a.world&&a.identity==owner){
        if(a.kind!=kind||!weaponAssemblyLive(a))return false;
        // Read-only presentation is allowed while paused. It is never an
        // input/grip grant and never substitutes a tracked controller pose.
        float values[16]{};getBodyMatrix(a.bodies[a.frame].raw,values);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=values[c*4+r];
        return rigidMatrix(pose);
    }
    return false;
}
bool readNativeWeaponDisplayFrame(uint64_t epoch,unsigned side,uint64_t hand,const EntityIdentity& owner,unsigned kind,Matrix& pose){
    return nativeOwnedWeaponFrameKind(epoch,side,hand)==kind&&sampleWeaponCarrierFrame(epoch,owner,pose,kind);
}
bool readNativeWeaponCarrierPose(uint64_t epoch,const EntityIdentity& owner,Matrix& pose,unsigned kind){
    return scriptExecutionScope()&&sampleWeaponCarrierFrame(epoch,owner,pose,kind);
}
bool readNativeRevolverCarrierPose(uint64_t epoch,const EntityIdentity& owner,Matrix& pose) {
    return readNativeWeaponCarrierPose(epoch,owner,pose,0);
}
bool readNativeShotgunCarrierPose(uint64_t epoch,const EntityIdentity& owner,Matrix& pose) {
    return readNativeWeaponCarrierPose(epoch,owner,pose,1);
}

namespace {
bool carrierPartPose(const WeaponAssembly& a,unsigned part,Matrix& pose);
// The fore-end body pose to DRAW (see WeaponAssembly::pumpCommand). While a
// hand slides it on the rail (foreEndGrip, placed kinematically each step) or
// before any command exists, the actual body is the display.
bool shotgunPumpDisplayBody(const WeaponAssembly& a,Matrix& pose){
    Matrix frame;
    if(a.kind==1&&a.pumpCommandValid&&!a.links[3].slidingMode()&&carrierPartPose(a,a.frame,frame)){
        pose=multiply(frame,a.pumpCommand);
        if(rigidMatrix(pose))return true;
    }
    return carrierPartPose(a,3,pose);
}
// R35 (user on 1395: "The shotgun pump slide still displaces and lags behind
// when I move my character ... use how Bunker natively handles this", i.e. the
// animated j_pump bone; STATUS R27a had left "remove the remaining Newton
// fore-end body/joint" open). After each outer physics step, every moving part
// of a shotgun with a commanded pose (slide, receiver parts, hammer) is placed
// exactly at frame x command, moving with the frame: it behaves as a bone on
// the gun. The bodies keep their collision for hands and shells, but no spring
// or motor lag and no contact displacement survives a step, so the mechanism's
// detents (nativeShotgunCarrierBoneAtPose) are met as soon as they are commanded.
// The one-hand fore-end hold is excluded: there the slide is the held body and
// stepForeEndBone moves the other parts.
// R37 fix pass 3 (group B diagnostic only): a body's centre of mass (NewtonBodyGetCentreOfMass) in
// world space at `pose`, for the bounded "snap split" log. (Rigid velocities computed about the
// COMs instead of the shared body origin were tried on 1467/1468 and changed nothing: identical
// 19.46 mm peak; reverted.)
static Vec3 bodyCentreWorld353(void* raw,const Matrix& pose){
    static const auto centre=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetCentreOfMass");
    float c[4]{};if(centre&&raw)centre(raw,c);
    if(!std::isfinite(c[0]+c[1]+c[2]))c[0]=c[1]=c[2]=0;
    return transform(pose,Vec3{c[0],c[1],c[2]});
}
void snapShotgunMovingParts353(void* world){
    if(!world||!getBodyMatrix)return;
    static const auto module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    static const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    static const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    static const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    static const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    static const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    static const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    if(!callback||!setMatrix||!getVelocity||!getOmega||!setVelocity||!setOmega)return;
    static unsigned snaps=0,reports=0,peakPart=0;static float peakMm=0;static uint64_t since=0;
    for(auto& a:weaponAssemblies){
        if(a.kind!=1||a.world!=world||a.count!=9||a.frame>=a.count||!weaponAssemblyLive(a))continue;
        if(a.links[3].slidingMode())continue;
        bool foreEnd=false,oneHandForeEnd=false;
        for(unsigned side=0;side<2&&!foreEnd;++side){
            const auto& hold=gameplayHolds[side];const auto* body=hold.foreEndGrip?heldBodies.find(hold.body):nullptr;
            foreEnd=body&&body->wrapper==reinterpret_cast<uintptr_t>(a.bodies[3].wrapper);
            const auto& other=gameplayHolds[1-side];
            oneHandForeEnd=foreEnd&&heldFlags.users(hold.body,HeldGravity)==(1u<<side)&&
                !(other.body&&other.semantic.entityID==a.identity);
        }
        if(foreEnd&&!oneHandForeEnd)continue;   // the fore-end and another hand on this gun: unchanged
        // R37 debug 2a item 1 (r37u3d tr-pumpflick: a one-hand flick with the gun held by its
        // fore-end reached the rear, travel 1.0 on two updates, with no detent, rack or sound).
        // Cause (code): this assembly was skipped whole during the one-hand fore-end hold, so the
        // receiver parts (pump chamber, chamber box, shell guard) reached their per-update command
        // only through the hard rows, and the fore-end/frame relation carried the solver error;
        // BunkerVRShotgunDetentReached needs every one of them within 1.5 mm / 0.025 rad of its
        // detent pose, which a 0.13 s stroke never met. Now, in that hold, the slide stays the held
        // body (never moved here) and the rest of the gun is placed rigidly on it at the commanded
        // travel (frame = slide x pumpCommand^-1, as stepForeEndBone's travel model defines it),
        // then every other part on the frame at its command: the native bone behaviour, as in the
        // two-hand and loose routes.
        if(foreEnd&&a.partCommandValid[3]&&a.bodies[3].raw&&a.bodies[a.frame].raw&&
           reinterpret_cast<uintptr_t>(callback(a.bodies[a.frame].raw))==imageBase+bvr::retail::physics_transform_callback){
            Matrix pump;
            if(carrierPartPose(a,3,pump)){
                const Matrix desired=multiply(pump,inverseRigid(a.partCommand[3]));
                float pv[4]{},pw[4]{};getVelocity(a.bodies[3].raw,pv);getOmega(a.bodies[3].raw,pw);
                if(rigidMatrix(desired)&&std::isfinite(pv[0]+pv[1]+pv[2]+pw[0]+pw[1]+pw[2])){
                    float m[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m[c*4+r]=desired.m[r*4+c];
                    void* frameRaw=a.bodies[a.frame].raw;
                    setMatrix(frameRaw,m);callback(frameRaw)(frameRaw,m,0);
                    const Vec3 arm{desired.m[3]-pump.m[3],desired.m[7]-pump.m[7],desired.m[11]-pump.m[11]};
                    const Vec3 spin=cross(Vec3{pw[0],pw[1],pw[2]},arm);
                    const float fv[4]{pv[0]+spin.x,pv[1]+spin.y,pv[2]+spin.z,0};setVelocity(frameRaw,fv);setOmega(frameRaw,pw);
                }
            }
        }
        Matrix frame;if(!carrierPartPose(a,a.frame,frame))continue;
        void* frameRaw=a.bodies[a.frame].raw;
        float v[4]{},w[4]{};getVelocity(frameRaw,v);getOmega(frameRaw,w);
        if(!std::isfinite(v[0]+v[1]+v[2]+w[0]+w[1]+w[2]))continue;
        for(unsigned part=0;part<a.count;++part){
            void* raw=a.bodies[part].raw;
            if(foreEnd&&part==3)continue;   // the held slide
            if(part==a.frame||!a.partCommandValid[part]||!raw||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback)continue;
            const Matrix desired=multiply(frame,a.partCommand[part]);Matrix actual;
            if(!rigidMatrix(desired)||!carrierPartPose(a,part,actual))continue;
            const Vec3 offset{actual.m[3]-desired.m[3],actual.m[7]-desired.m[7],actual.m[11]-desired.m[11]};
            const Vec3 angle=handRotationError(actual,desired);
            if(dot(offset,offset)<=1e-8f&&dot(angle,angle)<=4e-6f)continue;   // 0.1 mm, 2 mrad: already there
            {const float mm=1000.f*std::sqrt(dot(offset,offset));if(mm>peakMm){peakMm=mm;peakPart=part;}
             // R37 fix pass 3 (group B diagnostic, bounded 24): a > 10 mm snap split into its centre-of-mass
             // error and its turn (all shotgun body origins are the gun's origin, up to 0.5 m off the part).
             static unsigned split=0;
             if(mm>10.f&&log&&split<24){++split;const Vec3 ce=subtract(bodyCentreWorld353(raw,actual),bodyCentreWorld353(raw,desired));
                 float fw[4]{};getOmega(frameRaw,fw);float pw[4]{};getOmega(raw,pw);
                 log("Shotgun part snap split: part=%u originMm=%.1f comMm=%.2f turnDeg=%.2f frameOmega=%.2f partOmega=%.2f",part,mm,
                     1000.f*std::sqrt(dot(ce,ce)),57.29578f*std::sqrt(dot(angle,angle)),std::sqrt(fw[0]*fw[0]+fw[1]*fw[1]+fw[2]*fw[2]),
                     std::sqrt(pw[0]*pw[0]+pw[1]*pw[1]+pw[2]*pw[2]));}
             // R37 U3 L6 (1421: part 2 snapped back 156 mm every step after holster round trips):
             // which constraint disagrees with the command (bounded). jointMm = the link's own
             // target error (0 = the joint is satisfied there, i.e. its target is not the command).
             static unsigned detail=0;
             if(mm>20.f&&log&&detail<32){++detail;Vec3 jl,ja;const bool joint=a.links[part].alignmentError(jl,ja);
                 bool held=false;for(unsigned s=0;s<2;++s)held=held||gameplayHolds[s].semantic.entityID==a.identity;
                 log("Shotgun part off its command: part=%u mm=%.1f jointMm=%.1f jointOk=%d rows=%u rigid=%d sliding=%d held=%d frameActive=%d partActive=%d",
                     part,mm,joint?1000.f*std::sqrt(dot(jl,jl)):-1.f,int(joint),a.links[part].rowsSubmitted(),int(a.links[part].rigidMode()),
                     int(a.links[part].slidingMode()),int(held),int(field<uint8_t>(a.bodies[a.frame].wrapper,0xdc)),int(field<uint8_t>(a.bodies[part].wrapper,0xdc)));}}
            float m[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m[c*4+r]=desired.m[r*4+c];
            setMatrix(raw,m);callback(raw)(raw,m,0);
            // Rigid motion with the frame: v + w x (part - frame).
            const Vec3 arm{desired.m[3]-frame.m[3],desired.m[7]-frame.m[7],desired.m[11]-frame.m[11]};
            const Vec3 spin=cross(Vec3{w[0],w[1],w[2]},arm);
            const float pv[4]{v[0]+spin.x,v[1]+spin.y,v[2]+spin.z,0};setVelocity(raw,pv);setOmega(raw,w);
            ++snaps;
        }
    }
    const auto now=GetTickCount64();if(!since)since=now;
    if(now-since>=2000){
        if(snaps&&log&&reports<40){++reports;log("Shotgun parts snapped to bone poses: snaps=%u in 2 s peakMm=%.2f part=%u",snaps,peakMm,peakPart);}
        snaps=0;peakMm=0;since=now;
    }
}
// R37 fix pass 3 (group B): `other` is a part of the same live shotgun assembly as `held`, and not
// its fore-end slide (part 3). Value identities only (wrappers compared, never dereferenced).
bool heldShotgunPartExceptSlide(uintptr_t held,uintptr_t other){
    if(!held||!other||held==other)return false;
    for(const auto& a:weaponAssemblies){
        if(a.kind!=1||a.count!=9||!weaponAssemblyLive(a))continue;
        bool hasHeld=false,hasOther=false;
        for(unsigned p=0;p<a.count;++p){
            const auto w=reinterpret_cast<uintptr_t>(a.bodies[p].wrapper);
            if(w==held)hasHeld=true;
            if(w==other&&p!=3)hasOther=true;
        }
        if(hasHeld)return hasOther;
    }
    return false;
}
// R36 (shotgunloose on 1408 with the diagnostic: the Newton slide body exactly on the frame,
// bodyRelMm 0.0, but the DRAWN j_pump bone 30-40 mm off the drawn frame bone sideways, varying
// with the swing, while the held render shift moved the gun): j_pump is written as a local
// matrix after each physics step (refreshHeldShotgunPump) relative to a parent the render shift
// does not move, so it stayed where the physics had it while the gun was drawn on the hand.
// The authored grip's render lease re-pins it every render; a loose hold had nothing. This
// writes j_pump at `correction` x its display pose (the render's held-shift correction, or
// identity when the shift is restored) relative to its parent as it now is, and refreshes it.
void refreshHeldGunBonesAfterStep360(void* world){
    for(unsigned side=0;side<2;++side){
        const auto& hold=gameplayHolds[side];
        if(!hold.body||hold.releasePending||hold.world!=reinterpret_cast<uintptr_t>(world)||!liveGameplayOwner(hold))continue;
        if(side==1&&gameplayHolds[0].body&&gameplayHolds[0].semantic.owner==hold.semantic.owner)continue;   // once per gun
        const WeaponAssembly* found=nullptr;
        for(const auto& a:weaponAssemblies)if(a.world==world&&a.identity==hold.semantic.entityID&&weaponAssemblyLive(a))found=&a;
        static unsigned traces=0;
        // R37 U3 (1421: logged six times for a left-hand prop hold): only a held GUN carrier
        // without its assembly is worth reporting; any other held item has none by design.
        if(!found){if(log&&traces<6&&physicalWeaponOwnerKind(reinterpret_cast<void*>(hold.semantic.owner))<2){++traces;
            log("Held gun bones after step: side=%u no live assembly for the held owner",side);}continue;}
        auto* mesh=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::entity_mesh_accessor_thunk)(reinterpret_cast<void*>(hold.semantic.owner));
        if(!mesh)continue;
        // R36 DIAGNOSTIC: the frame bone against the frame body before and after the update.
        const auto rel=[&](Vec3& out)->bool{
            ProbeName name;std::strcpy(name.text,found->kind==1?"j_trench_shotgun":"j_revolver");name.length=std::strlen(name.text);
            void* bone=reinterpret_cast<void* (*)(void*,const ProbeName*)>(imageBase+bvr::retail::mesh_bone_by_name)(mesh,&name);
            Matrix fb,bw;if(!bone||!carrierPartPose(*found,found->frame,fb)||!weaponSocketFrame(field<Matrix>(bone,0x7c),bw))return false;
            const Matrix r=multiply(inverseRigid(fb),bw);out={r.m[3],r.m[7],r.m[11]};return true;};
        Vec3 before{},after{};const bool okBefore=rel(before);
        auto* mb=static_cast<unsigned char*>(mesh);const unsigned physics=mb[0x3b1],counter=*reinterpret_cast<const int*>(mb+0x3c4);
        // (r36l: skeleton fade flag 0 and weight 1.0 throughout: the engine fade is NOT the cause.)
        const unsigned fading=mb[0x3b2];const float weightBefore=*reinterpret_cast<const float*>(mb+0x3bc),target=*reinterpret_cast<const float*>(mb+0x3c0);
        // R36 (r36k/r36m: the gun's part bones trailed their own physics bodies, closing ~28% of the
        // gap per step: 0-57 mm in Henri's grip during a swing; the engine's own dt-0 mesh update did
        // not change them): every part bone of a held gun is placed exactly on its body after the
        // step, keeping the bone's own basis (model scale and axes): W' = body x inv(socket(W)) x W.
        // Bones parented to a part bone follow it. At rest the socket frame equals the body (r36k 0.0 mm).
        static const char* const shotgunBones[9]={"j_chamber_box","j_chamber_shell_guard","j_hammer","j_pump",
            "j_pump_chamber","j_ring_front","j_ring_stock","j_trench_shotgun","j_trigger"};
        static const char* const revolverBones[6]={"j_hammer","j_release","j_revolver","j_ring","j_trigger","j_cylinder"};
        void* partNode[9]{};Matrix partWorld[9];unsigned parts=0;
        // r36o: placing EVERY part bone moved the slide's rail parent with the stroke (the pump sample
        // reads the rail from j_pump's parent bone), so strokes measured ~1 cm. Only the FRAME bone
        // (the gun's body, the visible lag) is placed; the moving parts keep their mechanism-driven
        // locals and follow it rigidly, and j_pump is drawn by refreshHeldShotgunPump.
        Matrix frameBody;
        if(!carrierPartPose(*found,found->frame,frameBody))continue;
        for(unsigned i=0;i<found->count&&i<9;++i){
            // At rest these two revolver bones otherwise inherit a stale
            // skeleton-physics sample, moving several mm across a sprint step.
            // Draw the authored joint target only within measured solver play.
            const bool settledPart=found->kind==0 && i!=found->frame;
            if(i!=found->frame&&!settledPart)continue;
            ProbeName name;std::strcpy(name.text,found->kind==1?shotgunBones[i]:revolverBones[i]);name.length=std::strlen(name.text);
            void* bone=reinterpret_cast<void* (*)(void*,const ProbeName*)>(imageBase+bvr::retail::mesh_bone_by_name)(mesh,&name);
            if(!bone)continue;
            if(settledPart){
                Matrix actual,display;
                // The lanyard ring has a fixed joint and no player-driven
                // travel. Present its attachment even under load at a wall.
                if(!carrierPartPose(*found,i,actual)||!found->links[i].settledDisplayBody(frameBody,actual,display,i==3))continue;
                partWorld[i]=multiply(display,multiply(carrierFrames::parent[i],carrierFrames::restLocal[i]));
            }else{
                const Matrix W=field<Matrix>(bone,0x7c);
                Matrix F;if(!weaponSocketFrame(W,F))continue;
                partWorld[i]=multiply(multiply(frameBody,inverseRigid(F)),W);
            }
            partNode[i]=bone;++parts;
        }
        if(parts){
            static HeldMeshShift order;order=HeldMeshShift{};
            collectNodes360(reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::mesh_bone_state_root)(mesh),order,0);
            const auto setLocal=reinterpret_cast<void (*)(void*,const Matrix*,bool)>(imageBase+bvr::retail::node_set_matrix);
            const auto refresh=reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::node_force_world_refresh);
            for(unsigned n=0;n<order.count;++n)for(unsigned i=0;i<9;++i)if(partNode[i]&&partNode[i]==order.nodes[n]){
                const Matrix local=multiply(inverseAffine360(nodeParentWorld360(order.nodes[n])),partWorld[i]);
                setLocal(order.nodes[n],&local,false);refresh(order.nodes[n]);
            }
            if(void* root=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::mesh_bone_state_root)(mesh))refreshNodeTree360(root,0);
            reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::mesh_reset_graphics_updated)(mesh);
        }
        const unsigned reskin=parts;
        const bool okAfter=rel(after);
        if(log&&traces<24&&okBefore&&okAfter){++traces;
            log("Held gun bones after step: side=%u kind=%u skeletonPhysics=%u counter=%u reskin=%u fading=%u weight=%.3f target=%.3f frameBoneInBodyMm before=(%.1f,%.1f,%.1f) after=(%.1f,%.1f,%.1f)",
                side,found->kind,physics,counter,reskin,fading,weightBefore,target,before.x*1000.f,before.y*1000.f,before.z*1000.f,after.x*1000.f,after.y*1000.f,after.z*1000.f);}
    }
}
bool writeShotgunPumpBoneShifted(uintptr_t world,const EntityIdentity& gun,const Matrix& correction){
    if(!rigidMatrix(correction))return false;
    for(const auto& a:weaponAssemblies){
        if(reinterpret_cast<uintptr_t>(a.world)!=world||a.kind!=1||a.identity!=gun||!weaponAssemblyLive(a))continue;
        auto* mesh=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::entity_mesh_accessor_thunk)(a.owner);if(!mesh)return false;
        ProbeName name;std::strcpy(name.text,"j_pump");name.length=6;
        auto* bone=reinterpret_cast<void* (*)(void*,const ProbeName*)>(imageBase+bvr::retail::mesh_bone_by_name)(mesh,&name);
        if(!bone)return false;
        Matrix physical;if(!shotgunPumpDisplayBody(a,physical))return false;
        physical=multiply(correction,physical);
        void* parent=field<void*>(bone,0x178);void* entityParent=field<void*>(bone,0x180);
        const Matrix parentWorld=parent?field<Matrix>(parent,0x7c):(entityParent?field<Matrix>(entityParent,0x88):identity());
        Matrix parentFrame;if(!weaponSocketFrame(parentWorld,parentFrame))return false;
        Matrix local=multiply(inverseRigid(parentFrame),multiply(physical,shotgunPumpRest));
        for(unsigned row=0;row<3;++row)local.m[4*row+3]*=100.f;
        if(!rigidMatrix(local))return false;
        reinterpret_cast<void (*)(void*,const Matrix*,bool)>(imageBase+bvr::retail::node_set_matrix)(bone,&local,false);
        reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::node_force_world_refresh)(bone);
        reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::mesh_reset_graphics_updated)(mesh);
        return true;
    }
    return false;
}
void refreshHeldShotgunPump(void* world){
    const auto* state=scriptLifecycle();
    if(!state||!bvr_world_ready(state)||!world||state->pause)return;
    for(const auto& hold:gameplayHolds){
        if(!hold.body||hold.releasePending||hold.epoch!=state->epoch||hold.world!=reinterpret_cast<uintptr_t>(world))continue;
        for(const auto& a:weaponAssemblies){
            if(a.world!=world||a.kind!=1||a.identity!=hold.semantic.entityID||!weaponAssemblyLive(a))continue;
            auto* mesh=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::entity_mesh_accessor_thunk)(a.owner);
            if(!mesh)return;
            ProbeName name;std::strcpy(name.text,"j_pump");name.length=6;
            auto* bone=reinterpret_cast<void* (*)(void*,const ProbeName*)>(imageBase+bvr::retail::mesh_bone_by_name)(mesh,&name);
            if(!bone)return;
            const auto before=field<Matrix>(bone,0x7c);
            // The inactive physical bone can still hold the previous step's
            // local matrix. Refreshing that matrix's world cache alone leaves
            // the visible wood one step behind the actual fore-end.
            Matrix physical;
            bool wroteLocal=false;
            void* parent=field<void*>(bone,0x178);
            if(shotgunPumpDisplayBody(a,physical)){
                void* entityParent=field<void*>(bone,0x180);
                // Match this build's three branches in 140317d50, including
                // the unattached node whose local matrix is its world matrix.
                const Matrix parentWorld=parent?field<Matrix>(parent,0x7c):
                    (entityParent?field<Matrix>(entityParent,0x88):identity());
                Matrix parentFrame;
                if(weaponSocketFrame(parentWorld,parentFrame)){
                    // HPL bone locals are in centimetres. Both bone world
                    // matrices include model scale, physics matrices do not.
                    Matrix local=multiply(inverseRigid(parentFrame),multiply(physical,shotgunPumpRest));
                    for(unsigned row=0;row<3;++row)local.m[4*row+3]*=100.f;
                    if(rigidMatrix(local)){
                        reinterpret_cast<void (*)(void*,const Matrix*,bool)>(imageBase+bvr::retail::node_set_matrix)(bone,&local,false);
                        wroteLocal=true;
                    }
                }
            }
            // Bunker's mesh post-update uses this world-only refresh. It
            // preserves pending local animation and never drives Newton.
            reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::node_force_world_refresh)(bone);
            const auto after=field<Matrix>(bone,0x7c);
            if(std::memcmp(&before,&after,sizeof(Matrix))){
                reinterpret_cast<void (*)(void*)>(imageBase+bvr::retail::mesh_reset_graphics_updated)(mesh);
            }
            if(privatePumpCapture132()){
                Matrix actual;
                if(carrierPartPose(a,3,actual)){
                    const auto expected=transform(actual,heldPosition(shotgunPumpRest));
                    const float oldGap=heldLength(subtract(expected,heldPosition(before)));
                    const float newGap=heldLength(subtract(expected,heldPosition(after)));
                    static unsigned reports=0;
                    if((oldGap>.002f||newGap>.002f)&&reports++<20)
                        log("Pump world refresh: old=%g new=%g applied=%d",oldGap,newGap,wroteLocal);
                }
            }
            return;
        }
    }
}

bool carrierBoneDelta(unsigned part,const Matrix& local,Matrix& delta) {
    if(part>=6||part==2)return false;
    for(float value:local.m)if(!std::isfinite(value))return false;
    delta=multiply(multiply(carrierFrames::parent[part],local),carrierFrames::inverseBone[part]);
    return rigidMatrix(delta);
}
WeaponAssembly* currentCarrierMechanism(uint64_t epoch,const EntityIdentity& owner,unsigned kind=0) {
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||!scriptExecutionScope()||
       physicsDepth||destructionDepth||!getBodyMatrix)return nullptr;
    for(auto& a:weaponAssemblies)if(a.world&&a.identity==owner)
        return a.kind==kind&&nativeHandWorldReady(epoch,a.world)&&weaponAssemblyLive(a)?&a:nullptr;
    return nullptr;
}
bool carrierPartPose(const WeaponAssembly& a,unsigned part,Matrix& pose) {
    if(part>=a.count)return false;
    float values[16]{};getBodyMatrix(a.bodies[part].raw,values);
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=values[c*4+r];
    return rigidMatrix(pose);
}
bool borrowedCarrierCylinderLive241(void* world,const EntityIdentity& gun,void* body,
    const EntityIdentity& bodyID) {
    for(const auto& a:weaponAssemblies)if(a.world==world&&a.identity==gun){
        if(a.kind!=0||!weaponAssemblyLive(a))return false;
        const auto& cylinder=a.bodies[5];
        return cylinder.wrapper==body&&cylinder.identity==bodyID&&
            field<void*>(body,0x130)==cylinder.shape&&bodyCollision(cylinder.raw)==cylinder.collision;
    }
    return false;
}
}

bool readBorrowedShotgunPart(uint64_t epoch,void* world,const EntityIdentity& gun,unsigned bone,void*& body,Matrix& pose) {
    body=nullptr;pose=identity();
    constexpr unsigned parts[]{7,3,8,4,6,5,0,1,2};
    if(bone>=9||!getBodyMatrix||!nativeHandWorldReady(epoch,world))return false;
    for(const auto& a:weaponAssemblies)if(a.world==world&&a.identity==gun){
        if(a.kind!=1||!weaponAssemblyLive(a))return false;
        const auto& part=a.bodies[parts[bone]];
        if(field<void*>(part.wrapper,0x130)!=part.shape||bodyCollision(part.raw)!=part.collision||
           !carrierPartPose(a,parts[bone],pose))return false;
        body=part.wrapper;return true;
    }
    return false;
}

bool readNativeRevolverChamber(uint64_t epoch,const EntityIdentity& owner,unsigned chamber,Matrix& pose){
    pose=identity();
    static constexpr Matrix sockets[]{revolverChamber0Rest,revolverChamber1Rest,revolverChamber2Rest,
        revolverChamber3Rest,revolverChamber4Rest,revolverChamber5Rest};
    if(chamber>=6)return false;
    const auto* assembly=currentCarrierMechanism(epoch,owner);
    Matrix cylinder;
    if(!assembly||!carrierPartPose(*assembly,5,cylinder))return false;
    pose=multiply(cylinder,sockets[chamber]);return true;
}
bool sampleShotgunPumpSurface(uint64_t epoch,const EntityIdentity& owner,Matrix& pose){
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!bvr_world_ready(state)||physicsDepth||destructionDepth)return false;
    for(const auto& a:weaponAssemblies){
        if(a.kind!=1||a.identity!=owner||!nativeHandWorldReady(epoch,a.world)||!weaponAssemblyLive(a))continue;
        Matrix body;
        if(!shotgunPumpDisplayBody(a,body))return false;
        // R36: during a render in which the held render shift drew this gun on the controller
        // (its mesh moved by `correction`, see shiftHeldOwnerMesh360), the surface is the shifted one.
        for(unsigned side=0;side<2;++side)
            if(heldRenderApplied[side].frame==heldRenderFrame&&heldRenderApplied[side].epoch==epoch&&
               gameplayHolds[side].semantic.entityID==owner){body=multiply(heldRenderApplied[side].correction,body);break;}
        pose=multiply(body,shotgunPumpRest);
        return true;
    }
    return false;
}
// R27 measurement of what the player SEES: where the fore-end surface must be
// drawn (the frame body's ENTITY matrix as currently presented, including any
// held render shift, times the commanded target), and how far the Newton
// fore-end body is from its commanded place on the Newton frame (what the
// display showed before R27).
bool readShotgunPumpPresentation(uint64_t epoch,const EntityIdentity& owner,Matrix& expectedSurface,float& bodyErrorMm){
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!bvr_world_ready(state)||physicsDepth||destructionDepth)return false;
    for(const auto& a:weaponAssemblies){
        if(a.kind!=1||a.identity!=owner||!nativeHandWorldReady(epoch,a.world)||!weaponAssemblyLive(a))continue;
        Matrix frame,pump;
        if(!a.pumpCommandValid||a.links[3].slidingMode()||!carrierPartPose(a,a.frame,frame)||!carrierPartPose(a,3,pump))return false;
        const Matrix presented=field<Matrix>(a.bodies[a.frame].wrapper,0x48);
        if(!rigidMatrix(presented))return false;
        expectedSurface=multiply(multiply(presented,a.pumpCommand),shotgunPumpRest);
        const Matrix commanded=multiply(frame,a.pumpCommand);
        bodyErrorMm=1000.f*heldLength(subtract(heldPosition(pump),heldPosition(commanded)));
        return rigidMatrix(expectedSurface)&&std::isfinite(bodyErrorMm);
    }
    return false;
}
// For the held render shift: the pose to draw for this assembly part (the
// fore-end's display pose; every other part its own body).
// R88u (bounded troubleshooting, user on 1906: "When I pump the shotgun, there's a small jitter", video 1:07:00, log
// 11320: a two-hand pump with the display-only pump grip). Per rendered held-shift: the drawn pose of every shotgun
// part against the drawn frame x its command (fore-end: x pumpCommand), and the physics pose against the physics frame
// x its command, in a two-hand hold (fore-end held by the other hand) or under the display-only pump grip. One summary
// per second while it lasts, at most 40 lines: render count, the largest drawn and physics deviations and their parts.
void traceShotgunTwoHandRender353(uintptr_t world,unsigned count,void* const* raws,const Matrix* drawn){
    if(!log||!raws||!drawn||count<2)return;
    const WeaponAssembly* found=nullptr;unsigned map[9];
    for(const auto& a:weaponAssemblies){
        if(a.kind!=1||reinterpret_cast<uintptr_t>(a.world)!=world||a.count!=9||a.frame>=a.count||!weaponAssemblyLive(a))continue;
        bool all=true;
        for(unsigned p=0;p<a.count&&all;++p){map[p]=9;for(unsigned i=0;i<count;++i)if(raws[i]==a.bodies[p].raw){map[p]=i;break;}all=map[p]<9;}
        if(all){found=&a;break;}
    }
    if(!found)return;
    const auto& a=*found;
    bool foreEndHold=false;
    for(unsigned side=0;side<2&&!foreEndHold;++side){
        const auto& hold=gameplayHolds[side];const auto* body=hold.foreEndGrip?heldBodies.find(hold.body):nullptr;
        foreEndHold=body&&body->wrapper==reinterpret_cast<uintptr_t>(a.bodies[3].wrapper)&&gameplayHolds[1-side].body&&
            gameplayHolds[1-side].semantic.entityID==a.identity;
    }
    const bool pumpDisplay=nativePumpDisplayGrip353();
    if(!foreEndHold&&!pumpDisplay)return;
    static unsigned renders=0,reports=0,drawnPart=9,physicsPart=9;static float drawnMax=0,physicsMax=0;static uint64_t since=0;
    const Matrix& drawnFrame=drawn[map[a.frame]];Matrix physicsFrame;const bool physicsOk=carrierPartPose(a,a.frame,physicsFrame);
    for(unsigned p=0;p<a.count;++p){
        if(p==a.frame)continue;
        const bool pump=p==3&&a.pumpCommandValid;
        if(!pump&&!a.partCommandValid[p])continue;
        const Matrix& command=pump?a.pumpCommand:a.partCommand[p];
        const Matrix want=multiply(drawnFrame,command);const Matrix& got=drawn[map[p]];
        const float dm=1000.f*std::sqrt((got.m[3]-want.m[3])*(got.m[3]-want.m[3])+(got.m[7]-want.m[7])*(got.m[7]-want.m[7])+(got.m[11]-want.m[11])*(got.m[11]-want.m[11]));
        if(std::isfinite(dm)&&dm>drawnMax){drawnMax=dm;drawnPart=p;}
        Matrix actual;
        if(physicsOk&&carrierPartPose(a,p,actual)){
            const Matrix expect=multiply(physicsFrame,command);
            const float pm=1000.f*std::sqrt((actual.m[3]-expect.m[3])*(actual.m[3]-expect.m[3])+(actual.m[7]-expect.m[7])*(actual.m[7]-expect.m[7])+(actual.m[11]-expect.m[11])*(actual.m[11]-expect.m[11]));
            if(std::isfinite(pm)&&pm>physicsMax){physicsMax=pm;physicsPart=p;}
        }
    }
    ++renders;
    const auto now=GetTickCount64();if(!since)since=now;
    if(now-since>=1000){
        if(reports<40){++reports;
            log("Shotgun two-hand render deviation: renders=%u drawnMaxMm=%.2f drawnPart=%u physicsMaxMm=%.2f physicsPart=%u foreEndHold=%d pumpDisplay=%d",
                renders,drawnMax,drawnPart,physicsMax,physicsPart,int(foreEndHold),int(pumpDisplay));}
        renders=0;drawnMax=physicsMax=0;drawnPart=physicsPart=9;since=now;
    }
}
bool heldAssemblyDisplayPose(uintptr_t world,const void* raw,Matrix& pose){
    for(const auto& a:weaponAssemblies)
        if(a.kind==1&&reinterpret_cast<uintptr_t>(a.world)==world&&a.count>3&&a.bodies[3].raw==raw&&weaponAssemblyLive(a))
            return shotgunPumpDisplayBody(a,pose);
    return false;
}
bool borrowedShotgunPartLive(void* world,const EntityIdentity& gun,void* body,const EntityIdentity& bodyID) {
    if(!body)return false;
    for(const auto& a:weaponAssemblies)if(a.world==world&&a.identity==gun){
        if(a.kind!=1||!weaponAssemblyLive(a))return false;
        for(unsigned i=0;i<a.count;++i){const auto& part=a.bodies[i];
            if(part.wrapper==body)return part.identity==bodyID&&field<void*>(body,0x130)==part.shape&&
                bodyCollision(part.raw)==part.collision;
        }
    }
    return false;
}

// R37 debug 2a items 1/2: one hand holds this shotgun by its fore-end and no other hand holds it.
static bool oneHandForeEndAssembly(const WeaponAssembly& a){
    if(a.kind!=1||a.count!=9||a.links[3].slidingMode())return false;
    for(unsigned side=0;side<2;++side){
        const auto& hold=gameplayHolds[side];const auto* body=hold.foreEndGrip&&!hold.releasePending?heldBodies.find(hold.body):nullptr;
        if(!body||body->wrapper!=reinterpret_cast<uintptr_t>(a.bodies[3].wrapper))continue;
        const auto& other=gameplayHolds[1-side];
        return heldFlags.users(hold.body,HeldGravity)==(1u<<side)&&!(other.body&&other.semantic.entityID==a.identity);
    }
    return false;
}
// Places a commanded shotgun part body at frame x target now (rigid motion with the frame),
// outside the physics step; logs a first command's move from the spawn pose (bounded).
static void placeShotgunPartOnCommand(WeaponAssembly& a,unsigned part,const Matrix& previous,const Matrix& target,bool first){
    if(part>=a.count||part==a.frame||physicsDepth||destructionDepth||!getBodyMatrix||!a.bodies[part].raw||!a.bodies[a.frame].raw)return;
    static const auto module=GetModuleHandleW(L"Newton.dll");
    using TransformCallback=void (*)(const void*,const float*,int);
    static const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
    static const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
    static const auto getVelocity=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetVelocity");
    static const auto getOmega=procedure<void (*)(const void*,float*)>(module,"NewtonBodyGetOmega");
    static const auto setVelocity=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetVelocity");
    static const auto setOmega=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetOmega");
    void* raw=a.bodies[part].raw;void* frameRaw=a.bodies[a.frame].raw;
    Matrix frame,actual;
    if(!callback||!setMatrix||!getVelocity||!getOmega||!setVelocity||!setOmega||
       reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback||
       !carrierPartPose(a,a.frame,frame)||!carrierPartPose(a,part,actual))return;
    const Matrix desired=multiply(frame,target);
    float v[4]{},w[4]{};getVelocity(frameRaw,v);getOmega(frameRaw,w);
    if(!rigidMatrix(desired)||!std::isfinite(v[0]+v[1]+v[2]+w[0]+w[1]+w[2]))return;
    const Vec3 offset{actual.m[3]-desired.m[3],actual.m[7]-desired.m[7],actual.m[11]-desired.m[11]};
    const float originMm=1000.f*std::sqrt(dot(offset,offset));
    const Vec3 turn=handRotationError(previous,target);
    const float angleDeg=57.29578f*std::sqrt(dot(turn,turn));
    float m[16]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)m[c*4+r]=desired.m[r*4+c];
    setMatrix(raw,m);callback(raw)(raw,m,0);
    const Vec3 arm{desired.m[3]-frame.m[3],desired.m[7]-frame.m[7],desired.m[11]-frame.m[11]};
    const Vec3 spin=cross(Vec3{w[0],w[1],w[2]},arm);
    const float pv[4]{v[0]+spin.x,v[1]+spin.y,v[2]+spin.z,0};setVelocity(raw,pv);setOmega(raw,w);
    static unsigned reports=0;
    if(first&&log&&reports<48&&(originMm>1.f||angleDeg>.5f)){++reports;
        log("Shotgun part first command placed: part=%u originMm=%.1f commandTurnDeg=%.2f (spawn pose -> mechanism state)",part,originMm,angleDeg);}
}
bool driveNativeShotgunCarrierBone(uint64_t epoch,const EntityIdentity& owner,unsigned part,const Matrix& local) {
    if(part>=9||part==7)return false;
    for(float value:local.m)if(!std::isfinite(value))return false;
    auto* a=currentCarrierMechanism(epoch,owner,1);if(!a)return false;
    const Matrix target=multiply(multiply(shotgunCarrierFrames::parent[part],local),shotgunCarrierFrames::inverseBone[part]);
    if(!rigidMatrix(target))return false;
    if(part==3){
        if(a->foreEndBoneTick&&GetTickCount64()-a->foreEndBoneTick<=100)return true;   // the native travel model owns it
        a->pumpCommand=target;a->pumpCommandValid=true;
    }
    const Matrix previous=a->partCommand[part];const bool first=!a->partScripted[part];
    a->partCommand[part]=target;a->partCommandValid[part]=true;a->partScripted[part]=true;
    const bool accepted=a->links[part].target(a->bodies[part].raw,a->bodies[a->frame].raw,target);
    // R37 debug 2a item 2 (L6: "Shotgun part off its command: part=2 mm=156.2 jointMm=11.1" once
    // after each carrier construction, i.e. every pickup and holster draw; U3 read it as the joint
    // target and the command disagreeing by ~150 mm). Re-read: jointMm is the link's error at the
    // part's centre of mass, mm the distance of the body ORIGIN, which for every shotgun part is
    // the gun's origin (all bodies WorldPos 0 in shotgun_physical.ent), up to ~0.5 m from the
    // part. A part ROTATED away from its command shows a large origin error with a small COM
    // error. The carrier spawns its bodies at the entity's bind pose; the mechanism's FIRST
    // command (the saved hammer cocking, receiver state) then differs from that pose and the
    // body met it only at the next post-step snap. The first command after construction now
    // places the body there at once (rigid with the frame), and the move is logged.
    // R37 debug 2a item 1: during a ONE-HAND fore-end hold every receiver command is also placed at
    // once (the gun is rigid on the held slide there), so the script's detent check in the same
    // update sees the parts at the travel it just commanded (a flick at the rear for one update racks).
    if(accepted&&part!=3&&(first||oneHandForeEndAssembly(*a)))placeShotgunPartOnCommand(*a,part,previous,target,first);
    return accepted;
}
// R27 one-hand fore-end hold, called in the physics pre-step right after the
// gun was seated rigidly on the hand (the fore-end body is on the hand). The
// travel model advances; every other part is moved along the rail so the
// fore-end sits at that travel on the receiver; the joint target and the
// displayed/commanded position are that travel. Returns false if unavailable
// (the gun then simply stays rigid at its current travel).
bool stepForeEndBone(uintptr_t world,const EntityIdentity& owner,const void* pumpRaw,PumpInertia& state,float dt,const Vec3* hand){
    if(physicsDepth>1||destructionDepth||!getBodyMatrix)return false;
    for(auto& a:weaponAssemblies){
        if(a.kind!=1||a.identity!=owner||reinterpret_cast<uintptr_t>(a.world)!=world||a.count!=9||a.bodies[3].raw!=pumpRaw||!weaponAssemblyLive(a))continue;
        Matrix frame,pump,start,end;
        if(!carrierPartPose(a,a.frame,frame)||!carrierPartPose(a,3,pump)||!shotgunPumpPose(0,start)||!shotgunPumpPose(1,end))return false;
        start=multiply(multiply(shotgunCarrierFrames::parent[3],start),shotgunCarrierFrames::inverseBone[3]);
        end=multiply(multiply(shotgunCarrierFrames::parent[3],end),shotgunCarrierFrames::inverseBone[3]);
        Vec3 rail{end.m[3]-start.m[3],end.m[7]-start.m[7],end.m[11]-start.m[11]};
        const float length=std::sqrt(dot(rail,rail));
        if(!std::isfinite(length)||length<.01f||length>.2f)return false;
        rail={rail.x/length,rail.y/length,rail.z/length};
        const Matrix actual=multiply(inverseRigid(frame),pump);
        const float before=std::clamp(dot(Vec3{actual.m[3]-start.m[3],actual.m[7]-start.m[7],actual.m[11]-start.m[11]},rail),0.f,length);
        if(!state.initialised())state.seat(before);
        const Vec3 axis=rotateVector(frame,rail);
        const float travel=state.step(axis,length,hand?*hand:heldPosition(pump),dt);
        Matrix relative=start;
        relative.m[3]+=rail.x*travel;relative.m[7]+=rail.y*travel;relative.m[11]+=rail.z*travel;
        const float move=travel-before;
        if(std::fabs(move)>1e-6f){
            const auto module=GetModuleHandleW(L"Newton.dll");
            using TransformCallback=void (*)(const void*,const float*,int);
            const auto callback=procedure<TransformCallback (*)(const void*)>(module,"NewtonBodyGetTransformCallback");
            const auto setMatrix=procedure<void (*)(const void*,const float*)>(module,"NewtonBodySetMatrix");
            if(!callback||!setMatrix)return false;
            // The fore-end stays on the hand; the receiver and everything on it
            // move the other way along the rail.
            const Vec3 shift{-axis.x*move,-axis.y*move,-axis.z*move};
            for(unsigned i=0;i<a.count;++i){
                if(i==3)continue;
                void* raw=a.bodies[i].raw;
                if(!raw||reinterpret_cast<uintptr_t>(callback(raw))!=imageBase+bvr::retail::physics_transform_callback)return false;
            }
            for(unsigned i=0;i<a.count;++i){
                if(i==3)continue;
                void* raw=a.bodies[i].raw;float m[16]{};getBodyMatrix(raw,m);
                m[12]+=shift.x;m[13]+=shift.y;m[14]+=shift.z;
                setMatrix(raw,m);callback(raw)(raw,m,0);
            }
        }
        a.links[3].lockSlide();
        a.pumpCommand=relative;a.pumpCommandValid=true;a.foreEndBoneTick=GetTickCount64();
        a.partCommand[3]=relative;a.partCommandValid[3]=true;
        a.links[3].target(a.bodies[3].raw,a.bodies[a.frame].raw,relative);
        static unsigned reports=0;static float peak=0;
        if(travel>peak+.02f||(travel<.002f&&peak>.02f)){
            if(log&&reports++<60)log("Fore-end bone: travel=%.3f of %.3f m (peak %.3f)",travel,length,std::max(peak,travel));
            peak=travel<.002f?0.f:travel;
        }
        return true;
    }
    return false;
}
bool nativeForeEndGrip(uint64_t epoch,unsigned side,uint64_t hand){
    if(side>1||!hand)return false;
    const auto& hold=gameplayHolds[side];
    return hold.foreEndGrip&&!hold.releasePending&&hold.epoch==epoch&&hold.hand==hand&&bodyLeases.at(side)==hand;
}
void lockReleasedForeEnd(uintptr_t world,const EntityIdentity& owner){
    for(auto& a:weaponAssemblies)
        if(a.kind==1&&a.identity==owner&&reinterpret_cast<uintptr_t>(a.world)==world)a.links[3].lockSlide();
}
bool heldPumpRail(uintptr_t world,const EntityIdentity& owner,void* raw,Vec3& axis,float& position,float& length){
    for(const auto& a:weaponAssemblies)
        if(a.kind==1&&a.identity==owner&&reinterpret_cast<uintptr_t>(a.world)==world&&
           a.bodies[3].raw==raw&&weaponAssemblyLive(a))
            return a.links[3].slideRange(axis,position,length);
    return false;
}
// R12 #4: the fore-end's exact pose at a rail position, plus the frame body.
bool heldPumpRailPose(uintptr_t world,const EntityIdentity& owner,void* raw,float position,Matrix& pose,const void*& frame){
    for(const auto& a:weaponAssemblies)
        if(a.kind==1&&a.identity==owner&&reinterpret_cast<uintptr_t>(a.world)==world&&
           a.bodies[3].raw==raw&&weaponAssemblyLive(a)){
            frame=a.links[3].parentBody();
            return frame&&a.links[3].railChildPose(position,pose);
        }
    return false;
}
unsigned shotgunForeEndMode(uint64_t epoch,const EntityIdentity& owner,bool permitted){
    auto* a=currentCarrierMechanism(epoch,owner,1);if(!a)return 2;
    auto& link=a->links[3];
    link.lockSlide();
    if(!permitted)return 2;
    for(unsigned side=0;side<2;++side){
        const auto& hold=gameplayHolds[side];
        const auto* body=heldBodies.find(hold.body);
        if(!hold.foreEndGrip||hold.releasePending||hold.epoch!=epoch||hold.semantic.entityID!=owner||
           !body||body->wrapper!=reinterpret_cast<uintptr_t>(a->bodies[3].wrapper)||
           !nativeHandGripHolding(hold.hand,hold.inputEpoch,hold.press))continue;
        // R27: with ONE hand on the gun (this fore-end hold alone) the slide is
        // not a free joint: its travel is the native bone model
        // (stepForeEndBone) and the joint stays locked at that travel. The
        // script still learns which hand holds the fore-end.
        if(heldFlags.users(hold.body,HeldGravity)==(1u<<side))return side;
        Matrix start,end;
        if(!shotgunPumpPose(0,start)||!shotgunPumpPose(1,end))break;
        const auto& parent=shotgunCarrierFrames::parent[3];
        const auto& inverse=shotgunCarrierFrames::inverseBone[3];
        if(link.setSlide(multiply(multiply(parent,start),inverse),multiply(multiply(parent,end),inverse)))return side;
    }
    return 2;
}
bool nativeShotgunCarrierBoneAtPose(uint64_t epoch,const EntityIdentity& owner,unsigned part,const Matrix& local) {
    if(part>=9||part==7)return false;
    for(float value:local.m)if(!std::isfinite(value))return false;
    auto* a=currentCarrierMechanism(epoch,owner,1);if(!a)return false;
    const Matrix target=multiply(multiply(shotgunCarrierFrames::parent[part],local),shotgunCarrierFrames::inverseBone[part]);
    Matrix frame,body;
    if(!rigidMatrix(target)||!carrierPartPose(*a,a->frame,frame)||!carrierPartPose(*a,part,body)||
       !a->links[part].rowsSubmitted()||a->links[part].rejectedSubmissions())return false;
    const Matrix desired=multiply(frame,target);
    const Vec3 position{body.m[3]-desired.m[3],body.m[7]-desired.m[7],body.m[11]-desired.m[11]};
    const Vec3 angle=handRotationError(body,desired);
    return dot(position,position)<=.0015f*.0015f&&dot(angle,angle)<=.025f*.025f;
}

namespace {
bool measureShotgunPumpPosition(const WeaponAssembly* a,float& progress) {
    progress=0;if(!a||a->kind!=1)return false;
    Matrix frame,pump,start,end;
    if(!carrierPartPose(*a,a->frame,frame)||!carrierPartPose(*a,3,pump)||
       !shotgunPumpPose(0,start)||!shotgunPumpPose(1,end)||
       !a->links[3].rowsSubmitted()||a->links[3].rejectedSubmissions())return false;
    start=multiply(multiply(shotgunCarrierFrames::parent[3],start),shotgunCarrierFrames::inverseBone[3]);
    end=multiply(multiply(shotgunCarrierFrames::parent[3],end),shotgunCarrierFrames::inverseBone[3]);
    // R27 (user 2026-11-14: "can we just use an animated bone instead of
    // giving it full physics, like how it's done natively?"): while no hand
    // slides the fore-end on its rail (the one-hand fore-end hold keeps real
    // physics), the slide's position IS the commanded travel, as a bone's
    // would be. It is no longer read back from the Newton fore-end body, whose
    // spring error, contact pushes and off-rail tolerance (1.5 mm) made the
    // position fail or lag under fast motion and dropped the pump grip.
    if(a->pumpCommandValid&&!a->links[3].slidingMode()){
        const Vec3 rail{end.m[3]-start.m[3],end.m[7]-start.m[7],end.m[11]-start.m[11]};
        const Vec3 at{a->pumpCommand.m[3]-start.m[3],a->pumpCommand.m[7]-start.m[7],a->pumpCommand.m[11]-start.m[11]};
        const float rail2=dot(rail,rail);
        if(std::isfinite(rail2)&&rail2>=1e-6f){
            const float commanded=dot(at,rail)/rail2;
            if(std::isfinite(commanded)){progress=std::clamp(commanded,0.f,1.f);return true;}
        }
    }
    const Matrix actual=multiply(inverseRigid(frame),pump);
    const Vec3 axis{end.m[3]-start.m[3],end.m[7]-start.m[7],end.m[11]-start.m[11]};
    const Vec3 offset{actual.m[3]-start.m[3],actual.m[7]-start.m[7],actual.m[11]-start.m[11]};
    const float length2=dot(axis,axis);if(!std::isfinite(length2)||length2<1e-6f)return false;
    const float raw=dot(offset,axis)/length2;
    const Vec3 transverse{offset.x-axis.x*raw,offset.y-axis.y*raw,offset.z-axis.z*raw};
    const Vec3 rotation=handRotationError(actual,start);
    if(!std::isfinite(raw)||raw<-.04f||raw>1.04f||dot(transverse,transverse)>.0015f*.0015f||
       dot(rotation,rotation)>.025f*.025f){
        if(privateInputTiming143()){
            static unsigned failures=0;
            if(failures++<8 || (failures<8192 && failures%96==0))
                log("Private shotgun rail rejection: sample=%u travel=%.5f transverse_mm=%.3f rotation_rad=%.5f",
                    failures,raw,1000.f*std::sqrt(dot(transverse,transverse)),std::sqrt(dot(rotation,rotation)));
        }
        return false;
    }
    progress=std::clamp(raw,0.f,1.f);return true;
}
}
bool readNativeShotgunPumpPosition(uint64_t epoch,const EntityIdentity& owner,float& progress) {
    return measureShotgunPumpPosition(currentCarrierMechanism(epoch,owner,1),progress);
}
bool readBorrowedShotgunPumpPosition(uint64_t epoch,void* world,const EntityIdentity& gun,float& progress) {
    progress=0;
    if(physicsDepth||destructionDepth||!getBodyMatrix||!nativeHandWorldReady(epoch,world))return false;
    for(const auto& a:weaponAssemblies)if(a.world==world&&a.identity==gun)
        return a.kind==1&&weaponAssemblyLive(a)&&measureShotgunPumpPosition(&a,progress);
    return false;
}

bool driveNativeRevolverCarrierCylinder(uint64_t epoch,const EntityIdentity& owner,
    const Matrix& cylinder,const Matrix& release) {
    Matrix cylinderDelta,releaseDelta;
    if(!carrierBoneDelta(5,cylinder,cylinderDelta)||!carrierBoneDelta(1,release,releaseDelta))return false;
    auto* a=currentCarrierMechanism(epoch,owner);if(!a)return false;
    // Both identities and targets have been checked before either assignment.
    // target() publishes matrices and may wake the child's native island.
    // It does not advance simulation or dispatch script between these writes.
    return a->links[5].target(a->bodies[5].raw,a->bodies[2].raw,cylinderDelta,true)&&
        a->links[1].target(a->bodies[1].raw,a->bodies[2].raw,releaseDelta,true);
}

uint64_t beginNativeRevolverAux(uint64_t epoch,const EntityIdentity& owner,bool weights,bool layers){
    auto* a=currentCarrierMechanism(epoch,owner);
    if(!a||weaponAuxSerial241==UINT64_MAX)return 0;
    a->auxiliary={};auto& pending=a->auxiliary;
    pending.token=++weaponAuxSerial241;pending.scope=scriptExecutionScope();pending.epoch=epoch;
    pending.normalizeWeights=weights;pending.normalizeLayers=layers;return pending.token;
}
bool addNativeRevolverAux(uint64_t epoch,const EntityIdentity& owner,uint64_t token,
    unsigned clip,float time,float weight,bool loop){
    if(!token||physicsDepth||destructionDepth||!scriptExecutionScope())return false;
    const auto* state=scriptLifecycle();if(!state||state->epoch!=epoch)return false;
    for(auto& a:weaponAssemblies)if(a.identity==owner&&a.auxiliary.token==token){
        auto& pending=a.auxiliary;
        if(pending.scope!=scriptExecutionScope()||pending.epoch!=epoch)return false;
        if(pending.add(clip,time,weight,loop))return true;
        pending={};return false;
    }
    return false;
}
bool commitNativeRevolverAux(uint64_t epoch,const EntityIdentity& owner,uint64_t token){
    auto* a=currentCarrierMechanism(epoch,owner);
    if(!a||!token||a->auxiliary.token!=token||a->auxiliary.scope!=scriptExecutionScope()||
       a->auxiliary.epoch!=epoch)return false;
    const auto pending=a->auxiliary;a->auxiliary={};
    Matrix local[2],hammer,ring;
    if(!pending.poses(local)||!carrierBoneDelta(0,local[0],hammer)||!carrierBoneDelta(3,local[1],ring))return false;
    // Registry validation proved both links. Target publication may wake the
    // child island, but cannot advance physics or script between assignments.
    return a->links[0].target(a->bodies[0].raw,a->bodies[2].raw,hammer,true)&&
        a->links[3].target(a->bodies[3].raw,a->bodies[2].raw,ring);
}

uint64_t beginNativeShotgunAux(uint64_t epoch,const EntityIdentity& owner,bool weights,bool layers){
    auto* a=currentCarrierMechanism(epoch,owner,1);
    if(!a||weaponAuxSerial241==UINT64_MAX)return 0;
    a->shotgunAuxiliary={};auto& pending=a->shotgunAuxiliary;
    pending.token=++weaponAuxSerial241;pending.scope=scriptExecutionScope();pending.epoch=epoch;
    pending.normalizeWeights=weights;pending.normalizeLayers=layers;return pending.token;
}
bool addNativeShotgunAux(uint64_t epoch,const EntityIdentity& owner,uint64_t token,
    unsigned clip,float time,float weight,bool loop){
    if(!token||physicsDepth||destructionDepth||!scriptExecutionScope())return false;
    const auto* state=scriptLifecycle();if(!state||state->epoch!=epoch)return false;
    for(auto& a:weaponAssemblies)if(a.kind==1&&a.identity==owner&&a.shotgunAuxiliary.token==token){
        auto& pending=a.shotgunAuxiliary;
        if(pending.scope!=scriptExecutionScope()||pending.epoch!=epoch)return false;
        if(pending.add(clip,time,weight,loop))return true;
        pending={};return false;
    }
    return false;
}
bool commitNativeShotgunAux(uint64_t epoch,const EntityIdentity& owner,uint64_t token){
    auto* a=currentCarrierMechanism(epoch,owner,1);
    if(!a||!token||a->shotgunAuxiliary.token!=token||a->shotgunAuxiliary.scope!=scriptExecutionScope()||
       a->shotgunAuxiliary.epoch!=epoch)return false;
    const auto pending=a->shotgunAuxiliary;a->shotgunAuxiliary={};
    Matrix local[2],targets[2];constexpr unsigned parts[]{5,6};
    if(!pending.poses(local))return false;
    for(unsigned i=0;i<2;++i){const auto part=parts[i];
        targets[i]=multiply(multiply(shotgunCarrierFrames::parent[part],local[i]),shotgunCarrierFrames::inverseBone[part]);
        if(!rigidMatrix(targets[i]))return false;
    }
    // R37 debug 2a item 2: the sling rings' auxiliary motion is a command too. It moved only the
    // joint targets, so snapShotgunMovingParts353 put the ring bodies back on their construction
    // pose after every step against the joint ("part=5 mm=75.8 jointMm=0.1": on the joint target,
    // 76 mm from the stale command). The command now follows the auxiliary target.
    bool first[2]{};Matrix previous[2];
    for(unsigned i=0;i<2;++i){previous[i]=a->partCommand[parts[i]];first[i]=!a->partScripted[parts[i]];
        a->partCommand[parts[i]]=targets[i];a->partCommandValid[parts[i]]=true;a->partScripted[parts[i]]=true;}
    const bool accepted=a->links[5].target(a->bodies[5].raw,a->bodies[a->frame].raw,targets[0])&&
        a->links[6].target(a->bodies[6].raw,a->bodies[a->frame].raw,targets[1]);
    // The rings are animated bones (the auxiliary sway clip): every auxiliary command is placed at
    // once (1452 holsterpump: a 19.6 mm post-step snap while they swung), the first one logged as
    // the bone drive's.
    for(unsigned i=0;i<2;++i)if(accepted)placeShotgunPartOnCommand(*a,parts[i],previous[i],targets[i],first[i]);
    return accepted;
}

bool driveNativeRevolverCarrierBone(uint64_t epoch,const EntityIdentity& owner,
    unsigned part,const Matrix& local) {
    Matrix delta;if(!carrierBoneDelta(part,local,delta))return false;
    return driveNativeRevolverCarrierPart(epoch,owner,part,delta);
}

bool nativeRevolverCarrierCylinderAtPose(uint64_t epoch,const EntityIdentity& owner,
    const Matrix& cylinder,const Matrix& release) {
    Matrix expected[2],root,actual;
    if(!carrierBoneDelta(5,cylinder,expected[0])||!carrierBoneDelta(1,release,expected[1]))return false;
    auto* a=currentCarrierMechanism(epoch,owner);if(!a||!carrierPartPose(*a,2,root))return false;
    const unsigned parts[2]={5,1};
    for(unsigned i=0;i<2;++i){
        // Hidden construction bodies at rest are not evidence of a completed
        // physical action. Require active bodies and actual native joint rows.
        if(!field<uint8_t>(a->bodies[2].wrapper,0xdc)||
           !field<uint8_t>(a->bodies[parts[i]].wrapper,0xdc)||
           !a->links[parts[i]].rowsSubmitted())return false;
        if(!carrierPartPose(*a,parts[i],actual))return false;
        const Matrix desired=multiply(root,expected[i]);
        const auto position=subtract(heldPosition(actual),heldPosition(desired));
        const auto angle=worldRotationVector(actual,desired);
        if(weaponContactTrace246()&&i==0){static unsigned calls263=0;
            if((calls263++%30)==0&&calls263<=360){
                Vec3 motorPosition,motorAngle;const bool motor=a->links[parts[i]].alignmentError(motorPosition,motorAngle);
                log("Gun cylinder response263: rows=%u motor=%d endpointAngle=(%g,%g,%g) motorAngle=(%g,%g,%g) position=(%g,%g,%g)",
                    a->links[parts[i]].rowsSubmitted(),motor,angle.x,angle.y,angle.z,motorAngle.x,motorAngle.y,motorAngle.z,
                    position.x,position.y,position.z);
                log("Gun cylinder step264: dt=%g linearSpeedLimit=%g angularSpeedLimit=%g",
                    a->links[parts[i]].lastSubmissionDelta(),
                    field<float>(a->bodies[parts[i]].wrapper,0x2d8),
                    field<float>(a->bodies[parts[i]].wrapper,0x2dc));
            }
        }
        // Candidate physical endpoint tolerance, not a target-time certificate.
        // Runtime obstruction/slow-motion coverage remains mandatory.
        if(dot(position,position)>.0015f*.0015f||dot(angle,angle)>.025f*.025f){
            if(weaponContactTrace246()){static unsigned reports256=0;if(reports256++<8)log(
                "Gun endpoint256: part=%u position=(%g,%g,%g) angle=(%g,%g,%g)",
                parts[i],position.x,position.y,position.z,angle.x,angle.y,angle.z);}
            return false;
        }
    }
    return true;
}

static bool onWeaponHandle(unsigned kind,Vec3 point,double tolerance=.012){
    if(kind<2&&finite(point)&&tolerance>0){
        using namespace capsule_triangle_detail;
        const auto p=v(point);
        const Vec3 (*surface)[3]=kind==0?revolverHandleSurface:shotgunHandleSurface;
        const size_t count=kind==0?sizeof(revolverHandleSurface)/sizeof(revolverHandleSurface[0]):
            sizeof(shotgunHandleSurface)/sizeof(shotgunHandleSurface[0]);
        for(size_t i=0;i<count;++i){const auto& face=surface[i];
            const auto a=v(face[0]),b=v(face[1]),c=v(face[2]);
            const auto n=cross(sub(b,a),sub(c,a));
            if(pointTriangle(p,a,b,c,n,dot(n,n))<=tolerance*tolerance){
                return true;
            }
        }
    }
    return false;
}
unsigned nativeWeaponCarrierHand(uint64_t epoch,const EntityIdentity& owner,unsigned kind) {
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!scriptExecutionScope()||physicsDepth||destructionDepth)return 2;
    for(const auto& a:weaponAssemblies)if(a.world&&a.identity==owner){
        if(a.kind!=kind||!nativeHandWorldReady(epoch,a.world)||!weaponAssemblyLive(a))return 2;
        for(unsigned side=0;side<2;++side){
            EntityIdentity held;
            if(!nativeHeldEntityIdentity(epoch,side,held)||held!=owner)continue;
            const auto& hold=gameplayHolds[side];const auto* grip=heldGrips.at(side);
            const auto* body=heldBodies.find(hold.body);
            if(!grip||!body||grip->body!=hold.body||grip->epoch!=epoch||
               grip->world!=reinterpret_cast<uintptr_t>(a.world)||grip->owner!=reinterpret_cast<uintptr_t>(a.owner))continue;
            bool member=false;for(const auto& b:a.bodies)member=member||body->wrapper==reinterpret_cast<uintptr_t>(b.wrapper);
            if(!member)continue;
            // Topology is proven above. The original initiating full-drive
            // hand wins over a later support grip, including on the same body.
            if(heldGrips.role(side,*grip,HeldPairRelation::Connected)==HeldDriveRole::Full)return side;
        }
        return 2;
    }
    return 2;
}
unsigned nativeRevolverCarrierHand(uint64_t epoch,const EntityIdentity& owner) {
    return nativeWeaponCarrierHand(epoch,owner,0);
}
unsigned nativeShotgunCarrierHand(uint64_t epoch,const EntityIdentity& owner) {
    return nativeWeaponCarrierHand(epoch,owner,1);
}

bool nativeRegisteredWeaponGrip(uint64_t epoch,unsigned side,uint64_t hand,
    const EntityIdentity& owner,unsigned kind,bool support) {
    // Owner-thread call sites only, including the native simulation callback.
    // No script-scope requirement: presentation reads the same live registry.
    // Exact assembly kind is required; another weapon's frame never substitutes.
    const auto* state=scriptLifecycle();
    if(kind>1||(support&&kind!=0)||side>=2||!hand||destructionDepth||!state||state->epoch!=epoch||
       !bvr_world_ready(state))return false;
    const auto& hold=gameplayHolds[side];const auto* lease=bodyLeases.find(hand);
    const auto* body=heldBodies.find(hold.body);const auto* grip=heldGrips.at(side);
    if(!lease||!body||!grip||bodyLeases.at(side)!=hand||hold.hand!=hand||hold.releasePending||
       hold.inventoryOrigin||hold.epoch!=epoch||hold.semantic.entityID!=owner||
       lease->epoch!=epoch||lease->world!=hold.world||body->epoch!=epoch||body->world!=hold.world||
       body->owner!=hold.semantic.owner||grip->body!=hold.body||grip->epoch!=epoch||
       grip->world!=hold.world||grip->owner!=hold.semantic.owner)return false;
    for(const auto& a:weaponAssemblies)if(a.identity==owner&&reinterpret_cast<uintptr_t>(a.world)==hold.world){
        // Handle regrip owns the frame. An arbitrary moving part grip does not
        // inherit its authored frame or disable that part's degree of freedom.
        const bool registered=a.kind==kind&&weaponAssemblyLive(a)&&reinterpret_cast<uintptr_t>(a.owner)==hold.semantic.owner&&
            body->wrapper==reinterpret_cast<uintptr_t>(a.bodies[a.frame].wrapper)&&
            body->raw==reinterpret_cast<uintptr_t>(a.bodies[a.frame].raw);
        if(!registered)return false;
        const auto role=heldGrips.role(side,*grip,HeldPairRelation::Connected);
        if(!support)return !hold.weaponSupport&&role==HeldDriveRole::Full;
        // A fully adopted support grip survives primary release. It does not
        // become a trigger grip, nor does it acquire another inventory item.
        if(role==HeldDriveRole::Full)return hold.weaponSupport&&
            hold.weaponRecovery.phase()==RoundRecoveryPhase::Ready;
        const auto& peer=gameplayHolds[1-side];const auto* peerGrip=heldGrips.at(1-side);
        return role==HeldDriveRole::Passive&&peerGrip&&peer.body==hold.body&&
            peer.epoch==epoch&&peer.world==hold.world&&peer.semantic.entityID==owner&&
            !peer.releasePending&&!peer.weaponSupport&&
            peer.weaponRecovery.phase()==RoundRecoveryPhase::Ready&&
            heldGrips.role(1-side,*peerGrip,HeldPairRelation::Connected)==HeldDriveRole::Full&&
            nativeRegisteredWeaponGrip(epoch,1-side,peer.hand,owner,kind,false);
    }
    return false;
}

unsigned nativeOwnedWeaponFrameKind(uint64_t epoch,unsigned side,uint64_t hand) {
    if(side>=2)return 2;
    const auto& hold=gameplayHolds[side];
    for(unsigned kind=0;kind<2;++kind)
        if(nativeRegisteredWeaponGrip(epoch,side,hand,hold.semantic.entityID,kind,hold.weaponSupport))return kind;
    return 2;
}
bool nativeWeaponGripInput(uint64_t epoch,unsigned side,uint64_t hand) {
    if(side>=2)return false;
    const auto& hold=gameplayHolds[side];const auto& id=hold.weaponRecovery.binding();
    return hold.weaponRecovery.physicalTarget()&&id.epoch==epoch&&id.hand==hand&&
        id.body==hold.body&&id.input==hold.inputEpoch&&id.press==hold.press&&
        nativeRegisteredWeaponGrip(epoch,side,hand,id.owner,id.kind,hold.weaponSupport);
}
void observeNativeWeaponPause(uint64_t epoch,bool paused) {
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!bvr_world_ready(state)||physicsDepth||destructionDepth)return;
    for(unsigned side=0;side<2;++side){
        auto& hold=gameplayHolds[side];
        if(nativeOwnedWeaponFrameKind(epoch,side,hold.hand)<2)
            hold.weaponRecovery.observePause(hold.weaponRecovery.binding(),GetTickCount64(),paused);
    }
}
bool readNativeOwnedWeaponActionPose(uint64_t epoch,unsigned side,uint64_t hand,
    const EntityIdentity& owner,unsigned kind,Matrix& pose) {
    pose=identity();const auto* state=scriptLifecycle();
    if(side>=2||kind>=2||!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||
       physicsDepth||destructionDepth||!getBodyMatrix||reinterpret_cast<uint8_t (*)()>(imageBase+bvr::retail::get_game_paused)()!=0||
       !nativeRegisteredWeaponGrip(epoch,side,hand,owner,kind,false))return false;
    const auto& hold=gameplayHolds[side];const auto* lease=bodyLeases.find(hand);
    // A real firing-handle grip owns the shot before its authored presentation
    // finishes aligning. A departing pump hand can delay that alignment, but
    // cannot veto this hand's trigger. Read the live gun frame in every phase;
    // arbitrary frame/barrel grips still lack verified handle eligibility.
    if(!lease||!nativeHandWorldReady(epoch,reinterpret_cast<void*>(lease->world))||
       !hold.weaponHandleChecked||!hold.weaponHandleEligible||hold.weaponGripRejected||
       hold.weaponRecovery.phase()==RoundRecoveryPhase::Empty||
       !handRequests[side].tracked||handRequests[side].retainedSafe||
       !gripEdges[side].holding(hand,hold.inputEpoch,hold.press,GetTickCount64()))return false;
    for(const auto& a:weaponAssemblies)if(a.identity==owner&&a.kind==kind&&weaponAssemblyLive(a)){
        float values[16]{};getBodyMatrix(a.bodies[a.frame].raw,values);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=values[c*4+r];
        return rigidMatrix(pose);
    }
    return false;
}

// R88e: which term of readNativeOwnedWeaponActionPose refuses (bounded trigger diagnostics only;
// grants nothing). 0 = readable. Bits follow the order of the gates above.
unsigned nativeOwnedWeaponActionPoseRefusal(uint64_t epoch,unsigned side,uint64_t hand,const EntityIdentity& owner,unsigned kind){
    const auto* state=scriptLifecycle();
    if(side>=2||kind>=2||!state||state->epoch!=epoch)return 1u;
    unsigned why=0;
    if(!bvr_world_interaction_enabled(state))why|=2u;
    if(physicsDepth||destructionDepth||!getBodyMatrix)why|=4u;
    if(reinterpret_cast<uint8_t (*)()>(imageBase+bvr::retail::get_game_paused)()!=0)why|=8u;
    if(!nativeRegisteredWeaponGrip(epoch,side,hand,owner,kind,false))why|=16u;
    const auto& hold=gameplayHolds[side];const auto* lease=bodyLeases.find(hand);
    if(!lease||!nativeHandWorldReady(epoch,reinterpret_cast<void*>(lease->world)))why|=32u;
    if(!hold.weaponHandleChecked||!hold.weaponHandleEligible)why|=64u;
    if(hold.weaponGripRejected)why|=128u;
    if(hold.weaponRecovery.phase()==RoundRecoveryPhase::Empty)why|=256u;
    if(!handRequests[side].tracked)why|=512u;
    if(handRequests[side].retainedSafe)why|=1024u;
    if(!gripEdges[side].holding(hand,hold.inputEpoch,hold.press,GetTickCount64()))why|=2048u;
    bool assembly=false;
    for(const auto& a:weaponAssemblies)if(a.identity==owner&&a.kind==kind&&weaponAssemblyLive(a))assembly=true;
    if(!assembly)why|=4096u;
    return why;
}
// R37 U1 row 2 (render-time reticle): the same frame body's Newton pose without the
// trigger/grip gates (read during a render: display only, grants nothing).
bool readNativeWeaponFrameNewton(uint64_t epoch,const EntityIdentity& owner,unsigned kind,Matrix& pose) {
    pose=identity();const auto* state=scriptLifecycle();
    if(kind>=2||!state||state->epoch!=epoch||physicsDepth||destructionDepth||!getBodyMatrix)return false;
    for(const auto& a:weaponAssemblies)if(a.identity==owner&&a.kind==kind&&weaponAssemblyLive(a)){
        float values[16]{};getBodyMatrix(a.bodies[a.frame].raw,values);
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=values[c*4+r];
        return rigidMatrix(pose);
    }
    return false;
}
bool nativeWeaponSupportGripInput(uint64_t epoch,unsigned side,uint64_t hand) {
    return side<2&&gameplayHolds[side].weaponSupport&&nativeWeaponGripInput(epoch,side,hand);
}

bool nativeAcceptedRevolverSupport(uint64_t epoch,unsigned side,uint64_t hand,EntityIdentity& owner) {
    if(side>1||physicsDepth||destructionDepth)return false;
    const auto& hold=gameplayHolds[side];
    if(!(hold.supportZone||hold.weaponSupport)||hold.hand!=hand||hold.releasePending||
       !nativeRegisteredWeaponGrip(epoch,side,hand,hold.semantic.entityID,0,true)||
       !nativeHandGripHolding(hand,hold.inputEpoch,hold.press))return false;
    owner=hold.semantic.entityID;
    return true;
}

bool driveWeaponSupportHand(unsigned side,uint64_t hand,const HandIdleInput& request,HandIdleInput& output) {
    if(side>=2)return false;
    const auto& hold=gameplayHolds[side];
    if(!hold.weaponSupport||hold.hand!=hand)return true;
    if(!nativeWeaponSupportGripInput(hold.epoch,side,hand)||!request.tracked||request.retainedSafe)return false;
    const auto* grip=heldGrips.at(side);const auto* body=heldBodies.find(hold.body);
    if(!grip||!body)return false;
    // Once the primary releases, the surviving authored anchor drives the
    // gun from this hand normally. Do not feed its own body pose back as input.
    if(heldGrips.role(side,*grip,HeldPairRelation::Connected)==HeldDriveRole::Full)return true;
    float values[16]{};getBodyMatrix(reinterpret_cast<void*>(body->raw),values);
    Matrix object;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
    if(!rigidMatrix(object))return false;
    const Matrix target=multiply(object,inverseRigid(hold.weaponRecovery.handToBody()));
    // Reach is an admission test. A live support lease follows the same
    // gun through locomotion and wall contact until the grip opens.
    if(!rigidMatrix(target))return false;
    output.target=target;output.trackedOmegaValid=false;
    return true;
}

bool nativeWeaponGripPresented(uint64_t epoch,unsigned side,uint64_t hand,
    const EntityIdentity& owner,unsigned kind) {
    if(!nativeWeaponGripInput(epoch,side,hand)||gameplayHolds[side].weaponSupport)return false;
    const auto& recovery=gameplayHolds[side].weaponRecovery;
    return recovery.binding().owner==owner&&recovery.binding().kind==kind&&
        (recovery.phase()==RoundRecoveryPhase::Staged||recovery.phase()==RoundRecoveryPhase::Ready);
}

// A two-handed pumping grip already has native authorization, a consumed
// squeeze edge and an authored hand pose. Transfer only that exact grip.
// R35: the hand that took the gun from a display-only slide grip (its collision shape is Free).
uint64_t displayForeEndHand353=0;
bool nativeDisplayForeEndHand353(uint64_t hand){return hand&&hand==displayForeEndHand353;}
static unsigned foreEndTransferRefusal(const WeaponAssembly& assembly,unsigned side,const GameplayHold& primary){
    const auto& binding=pumpBinding136.grip;
    const auto& id=binding.identity();
    // R28 (r28f tr-pumpflick: the handle hand let go 0.77 s after a regrab of
    // the slide and the whole gun fell; r28e, same script, kept it): a grip
    // that is granted but still ALIGNING its authored pose (a rebuilt hand takes
    // longer) is the same authorized grip, so it takes the gun as well. Every
    // refusal is logged (bounded) with its reason.
    const bool granted=binding.phase()==PumpGripPhase136::Active||binding.phase()==PumpGripPhase136::Aligning;
    return assembly.kind!=1||side>1||side!=pumpSide136()?1u:!pumpContactProxy129.borrowedCarrier?2u:!granted?3u:
        !pumpOriginalHeld136()?4u:(id.epoch!=primary.epoch||id.world!=primary.world||id.gun!=assembly.identity)?5u:
        (gameplayHolds[side].body||heldGrips.at(side))?6u:(grabIntent.busy()||grabOwnerPreparation.reservation)?7u:0u;
}
bool nativeShotgunForeEndTransferReady(uint64_t epoch,unsigned firingSide){
    if(firingSide>1||physicsDepth||destructionDepth)return false;
    const auto& primary=gameplayHolds[firingSide];
    if(!primary.body||primary.releasePending||primary.epoch!=epoch||primary.foreEndGrip||!readyWeaponHand(firingSide))return false;
    for(const auto& assembly:weaponAssemblies)
        if(reinterpret_cast<uintptr_t>(assembly.world)==primary.world&&assembly.identity==primary.semantic.entityID&&
           weaponAssemblyLive(assembly))return !foreEndTransferRefusal(assembly,1-firingSide,primary);
    return false;
}
static bool transferShotgunForeEnd(WeaponAssembly& assembly,unsigned side,const GameplayHold& primary){
    const auto& binding=pumpBinding136.grip;
    const auto id=binding.identity();
    const unsigned refusal=foreEndTransferRefusal(assembly,side,primary);
    if(refusal){
        static unsigned reports=0;
        // 1 / 3 with no grip at all = the ordinary one-hand release, not worth a line.
        if(log&&refusal!=1&&!(refusal==3&&binding.phase()==PumpGripPhase136::Empty)&&reports++<24)log("Shotgun fore-end transfer refused: side=%u reason=%u phase=%u",side,refusal,unsigned(binding.phase()));
        return false;
    }
    const auto& pump=assembly.bodies[3];
    if(pump.wrapper!=pumpContactProxy129.body)return false;
    Matrix object;HandBodyState hand;
    if(!carrierPartPose(assembly,3,object)||!handJoints[side].snapshot(hand)||!rigidMatrix(hand.pose))return false;
    // R35: the display-only slide grip never put the physical hand on the slide (it is free on
    // its controller, out of collision with this gun). The fore-end hold is anchored as if the
    // hand were at the authored grip on the slide at its current travel, so the slide goes
    // into the hand (the gun moves by the grab offset when the handle hand lets go).
    {Matrix onSlide;
     if(binding.phase()==PumpGripPhase136::Active&&
        binding.physicalTarget(pumpBinding136.closed,pumpBinding136.rear,std::clamp(pumpBinding136.current,0.f,1.f),onSlide)&&rigidMatrix(onSlide)){
         hand.pose=onSlide;displayForeEndHand353=id.hand;}}
    GameplayHold next;
    next.semantic=primary.semantic;next.hand=id.hand;next.epoch=id.epoch;next.world=id.world;
    next.inputEpoch=id.inputGeneration;next.press=id.press;
    next.foreEndGrip=true;next.weaponHandleChecked=true;
    const Vec3 point{hand.pose.m[3],hand.pose.m[7],hand.pose.m[11]};
    next.localPoint=transform(inverseRigid(object),point);
    auto reservation=grabOwners.reserve(next.semantic,side);
    if(!reservation.token)return false;
    if(reservation.kind!=GrabOwners::Begin::AdditionalHand||!grabOwners.commit(reservation.token)){
        grabOwners.abort(reservation.token);return false;
    }
    next.body=replaceNativeHeldGraph(id.epoch,side,assembly.world,pump.wrapper,assembly.owner);
    if(!next.body){grabOwners.released(side);return false;}
    if(!next.anchor.capture(id.epoch,next.body,handRequests[side].target,hand.pose,object,point)){
        next.releasePending=true;gameplayHolds[side]=next;releaseGameplayHold(side,__FILE__,__LINE__);return false;
    }
    next.acquisitionCommitted=true;gameplayHolds[side]=next;
    assembly.release={};clearPumpBinding136();
    {static unsigned reports=0;if(log&&reports++<24)log("Shotgun fore-end ownership transferred: side=%u",side);}
    return true;
}
void observeNativeWeaponRelease(unsigned side,uint64_t hand,uint64_t input,int64_t frame,
    uint64_t now,bool valid,float squeeze) {
    if(side>=2||physicsDepth||destructionDepth)return;
    const auto* state=scriptLifecycle();const auto& hold=gameplayHolds[side];
    if(!state||!bvr_world_interaction_enabled(state)||!hold.body||hold.releasePending||
       hold.epoch!=state->epoch||hold.hand!=hand||hold.inputEpoch!=input||hold.inventoryOrigin)return;
    const auto* body=heldBodies.find(hold.body);const auto* grip=heldGrips.at(side);
    if(!body||!grip||grip->body!=hold.body||grip->epoch!=hold.epoch||
       body->epoch!=hold.epoch||body->world!=hold.world||body->owner!=hold.semantic.owner)return;
    for(auto& a:weaponAssemblies){
        if(a.identity!=hold.semantic.entityID||reinterpret_cast<uintptr_t>(a.world)!=hold.world)continue;
        if(!weaponAssemblyLive(a))return;
        bool member=false;
        for(const auto& part:a.bodies)member=member||
            (body->wrapper==reinterpret_cast<uintptr_t>(part.wrapper)&&body->raw==reinterpret_cast<uintptr_t>(part.raw));
        if(!member)return;
        // Any new acquisition of this assembly invalidates its previous release.
        // The old serial can never be used to remove a newly recovered gun.
        if(a.release.serial&&(a.release.hand!=hand||a.release.input!=input||a.release.press!=hold.press)&&
           gripEdges[side].holding(hand,input,hold.press,now))a.release={};
        const auto& peer=gameplayHolds[1-side];
        if(peer.body&&peer.world==hold.world&&peer.semantic.entityID==a.identity&&
           gripEdges[1-side].holding(peer.hand,peer.inputEpoch,peer.press,now))return;
        if(!gripEdges[side].releasing(hand,input,hold.press,frame,now,valid,squeeze))return;
        if(transferShotgunForeEnd(a,1-side,hold))return;
        if(a.release.serial||weaponReleaseSerial==UINT64_MAX)return;
        a.release={++weaponReleaseSerial,hold.epoch,hand,input,now,hold.press,frame,side,1};
        return;
    }
}

// R12 #12 (guns from the ground not in Henri's grip): the brief allows a free
// grab only when a gun is INITIALLY retrieved from its designated place. A gun
// the player has held and released in this world session adopts the authored
// handle grip on any later grab. Identities only; never dereferenced. A new
// world/epoch (including a save load) forgets them.
struct ReleasedWeapon {uint64_t epoch=0;EntityIdentity identity{};};
ReleasedWeapon releasedWeapons[8];unsigned releasedWeaponCursor=0;
bool releasedWeaponGrip(uint64_t epoch,const EntityIdentity& identity){
    if(!epoch)return false;
    for(const auto& r:releasedWeapons)if(r.epoch==epoch&&r.identity==identity)return true;
    return false;
}
void noteReleasedWeapon(uint64_t epoch,const EntityIdentity& identity){
    if(epoch&&!releasedWeaponGrip(epoch,identity))releasedWeapons[releasedWeaponCursor++%8]={epoch,identity};
}
void recordNativeWeaponDetachment(unsigned side,uint64_t epoch,uintptr_t world,
    uintptr_t owner,const EntityIdentity& identity,uint64_t hand,uint64_t input,int64_t press) {
    // This is a completed physical-ownership change, NOT a fabricated input
    // edge. The script can reconcile only its exact current native held actor
    // after interaction resumes. No callback runs from the physics cleanup.
    if(side>=2||!epoch||!world||!owner||!hand||!input||press<=0)return;
    noteReleasedWeapon(epoch,identity);
    for(const auto& peer:gameplayHolds)
        if(peer.body&&peer.world==world&&peer.semantic.entityID==identity)return;
    for(auto& a:weaponAssemblies)if(a.committed&&reinterpret_cast<uintptr_t>(a.world)==world&&
        reinterpret_cast<uintptr_t>(a.owner)==owner&&a.identity==identity){
        if(a.release.serial||weaponReleaseSerial==UINT64_MAX)return;
        a.release={++weaponReleaseSerial,epoch,hand,input,GetTickCount64(),press,0,side,2};
        log("Physical weapon ownership cleanup pending: epoch=%llu side=%u receipt=%llu",
            epoch,side,a.release.serial);
        return;
    }
}

uint64_t readNativeWeaponRelease(uint64_t epoch,const EntityIdentity& owner,unsigned& side) {
    side=2;const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||!scriptExecutionScope()||
       physicsDepth||destructionDepth)return 0;
    for(auto& a:weaponAssemblies)if(a.world&&a.identity==owner){
        auto& r=a.release;const auto now=GetTickCount64();
        if(!r.serial)return 0;
        // The input edge or completed detachment was validated when recorded. Cleanup and
        // pause can delay delivery; wall-clock expiry would strand the free
        // physical actor in its logical inventory slot. Assembly lifetime and
        // a successful new acquisition bound this completed event instead.
        if(r.epoch!=epoch||now<r.stamp){r={};return 0;}
        if(!nativeHandWorldReady(epoch,a.world)||!weaponAssemblyLive(a))return 0;
        for(unsigned h=0;h<2;++h){
            const auto& hold=gameplayHolds[h];
            if(!hold.body||hold.world!=reinterpret_cast<uintptr_t>(a.world)||hold.semantic.entityID!=owner)continue;
            // Acquisition cancels at successful handoff. Do not mistake the
            // other ORIGINAL released hand, awaiting flag restoration, for a
            // new acquisition simply because its press identity differs.
            return 0; // Includes both released hands waiting for flag cleanup.
        }
        for(unsigned i=0;i<a.count;++i){
            const auto& part=a.bodies[i];
            const auto* id=heldBodies.findWrapper(reinterpret_cast<uintptr_t>(part.wrapper));
            if(id&&heldFlags.owned(id->ticket))return 0;
            // A construction scaffold or still gravity-suppressed body cannot
            // become a recoverable world item merely because input ended.
            if(!field<uint8_t>(part.wrapper,0xdc)||!field<uint8_t>(part.wrapper,0x2b0)||
               !field<uint8_t>(part.wrapper,0x2d4)){
                if(weaponContactTrace246()){static unsigned reports256=0;if(reports256++<8)log(
                    "Gun release256: part=%u active=%u collide=%u gravity=%u",i,
                    field<uint8_t>(part.wrapper,0xdc),field<uint8_t>(part.wrapper,0x2b0),field<uint8_t>(part.wrapper,0x2d4));}
                return 0;
            }
        }
        if(field<uint8_t>(a.owner,0x3f8)){
            if(weaponContactTrace246()){static unsigned reports256=0;if(reports256++<8)log("Gun release256: semantic owner still interacted");}
            return 0;
        }
        side=r.side;return r.serial;
    }
    return 0;
}

void invalidateNativeWeaponReleaseForGrip(void* world,void* owner,const EntityIdentity& identity) {
    // Called only after successful physical handoff. Compare value identity;
    // do not dereference a borrowed actor or invalidate on a failed attempt.
    for(auto& a:weaponAssemblies)if(a.world==world&&a.owner==owner&&a.identity==identity)
        a.release={};
}

bool consumeNativeWeaponRelease(uint64_t epoch,const EntityIdentity& owner,uint64_t receipt) {
    unsigned side=2;
    if(!receipt||readNativeWeaponRelease(epoch,owner,side)!=receipt)return false;
    for(auto& a:weaponAssemblies)if(a.world&&a.identity==owner&&a.release.serial==receipt){
        a.release={};return true;
    }
    return false;
}

// R36 fixture probe (read-only; user on 1404: the slide drawn beside the barrel while the
// shotgun was carried by the stock; no test measured the DRAWN slide outside the authored
// two-hand grip). Each render, after the hands and the held render shift, every live
// shotgun's j_pump bone as it will be skinned, in its j_trench_shotgun bone frame (both
// world matrices as cached for drawing, model scale removed). A slide fixed on the gun keeps
// this relation constant while the gun is carried, walked or swung: `spread` is the extent of
// the relation's translation since the reset (mm), `along` the slide's travel component along
// the barrel (j_ring_stock -> j_ring_front, mm extent). Not called by production paths.
struct ShotgunDrawnProbe {uint64_t epoch=0;unsigned renders=0,reports=0;float lo[3]{},hi[3]{},alongLo=0,alongHi=0,flo[3]{},fhi[3]{};bool armed=false;} shotgunDrawnProbe;
static void resetShotgunDrawnProbe(uint64_t epoch){
    auto& p=shotgunDrawnProbe;p=ShotgunDrawnProbe{};p.epoch=epoch;
    for(unsigned i=0;i<3;++i){p.lo[i]=1e9f;p.hi[i]=-1e9f;p.flo[i]=1e9f;p.fhi[i]=-1e9f;}p.alongLo=1e9f;p.alongHi=-1e9f;
}
void sampleNativeShotgunDrawnParts(uint64_t epoch){
    auto& p=shotgunDrawnProbe;
    if(p.epoch!=epoch)resetShotgunDrawnProbe(epoch);
    const auto* state=scriptLifecycle();
    if(!state||state->epoch!=epoch||physicsDepth||destructionDepth)return;
    for(const auto& a:weaponAssemblies){
        if(a.kind!=1||!a.world||!weaponAssemblyLive(a))continue;
        auto* mesh=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::entity_mesh_accessor_thunk)(a.owner);if(!mesh)continue;
        const auto bone=[&](const char* n)->void*{ProbeName name;std::strcpy(name.text,n);name.length=std::strlen(n);
            return reinterpret_cast<void* (*)(void*,const ProbeName*)>(imageBase+bvr::retail::mesh_bone_by_name)(mesh,&name);};
        void* pump=bone("j_pump");void* frame=bone("j_trench_shotgun");void* front=bone("j_ring_front");void* stock=bone("j_ring_stock");
        if(!pump||!frame)continue;
        Matrix f,s;
        if(!weaponSocketFrame(field<Matrix>(frame,0x7c),f)||!weaponSocketFrame(field<Matrix>(pump,0x7c),s))continue;
        const Matrix rel=multiply(inverseRigid(f),s);
        if(!rigidMatrix(rel))continue;
        const float v[3]{rel.m[3],rel.m[7],rel.m[11]};
        for(unsigned i=0;i<3;++i){p.lo[i]=std::min(p.lo[i],v[i]);p.hi[i]=std::max(p.hi[i],v[i]);}
        if(front&&stock){
            Matrix fr,st;
            if(weaponSocketFrame(field<Matrix>(front,0x7c),fr)&&weaponSocketFrame(field<Matrix>(stock,0x7c),st)){
                Vec3 axis=subtract(heldPosition(fr),heldPosition(st));
                if(unit(axis)){const float along=dot(subtract(heldPosition(s),heldPosition(st)),axis);
                    p.alongLo=std::min(p.alongLo,along);p.alongHi=std::max(p.alongHi,along);}
            }
        }
        ++p.renders;
        // R36: the DRAWN gun-frame bone in the frame of where this render's held correction puts the
        // frame body (on the controller): a gun drawn with the hand keeps this constant.
        {Matrix corrNow=identity(),fbNow;
         for(unsigned side=0;side<2;++side)if(heldRenderApplied[side].frame==heldRenderFrame&&heldRenderApplied[side].epoch==epoch&&
             gameplayHolds[side].semantic.entityID==a.identity)corrNow=heldRenderApplied[side].correction;
         if(carrierPartPose(a,a.frame,fbNow)){const Matrix r=multiply(inverseRigid(multiply(corrNow,fbNow)),f);
             const float fv[3]{r.m[3],r.m[7],r.m[11]};
             for(unsigned i=0;i<3;++i){p.flo[i]=std::min(p.flo[i],fv[i]);p.fhi[i]=std::max(p.fhi[i],fv[i]);}}}
        // R36 DIAGNOSTIC (shotgunloose on 1405/1406: drawn spread 79.9 mm): every 20 armed renders,
        // the drawn bone relation next to the Newton body relation (fore-end part 3 in the frame
        // body) and whether a held render shift moved this gun in this render. Bounded.
        if(p.armed&&p.renders%20==1&&p.reports<24&&log){
            ++p.reports;Matrix fb,pb;Vec3 body{};
            if(carrierPartPose(a,a.frame,fb)&&carrierPartPose(a,3,pb)){const Matrix r=multiply(inverseRigid(fb),pb);body={r.m[3],r.m[7],r.m[11]};}
            bool shifted=false;Matrix corr=identity();
            for(unsigned side=0;side<2;++side)if(heldRenderApplied[side].frame==heldRenderFrame&&heldRenderApplied[side].epoch==epoch&&
                gameplayHolds[side].semantic.entityID==a.identity){shifted=true;corr=heldRenderApplied[side].correction;}
            // R36 DIAGNOSTIC (1409: drawn slide 20-130 mm off the drawn frame bone): each drawn bone
            // against where this render's correction puts its body: frameErr = drawn frame bone in the
            // shifted frame body's frame; pumpErr = drawn j_pump against the shifted slide display pose.
            Vec3 frameErr{},pumpErr{};Matrix pd;
            if(carrierPartPose(a,a.frame,fb)){const Matrix r=multiply(inverseRigid(multiply(corr,fb)),f);frameErr={r.m[3],r.m[7],r.m[11]};}
            if(shotgunPumpDisplayBody(a,pd)){const Matrix e=multiply(multiply(corr,pd),shotgunPumpRest);pumpErr=subtract(heldPosition(s),heldPosition(e));}
            log("Shotgun drawn probe: render=%u boneRelMm=(%.1f,%.1f,%.1f) bodyRelMm=(%.1f,%.1f,%.1f) shifted=%d frameBoneInBodyMm=(%.1f,%.1f,%.1f) pumpErrMm=(%.1f,%.1f,%.1f) sliding=%d rigid=%d",
                p.renders,v[0]*1000.f,v[1]*1000.f,v[2]*1000.f,body.x*1000.f,body.y*1000.f,body.z*1000.f,int(shifted),
                frameErr.x*1000.f,frameErr.y*1000.f,frameErr.z*1000.f,pumpErr.x*1000.f,pumpErr.y*1000.f,pumpErr.z*1000.f,
                int(a.links[3].slidingMode()),int(a.links[3].rigidMode()));
        }
        break;   // one shotgun per map
    }
}
namespace {
struct RevolverSprintProbe {
    uint64_t epoch=0,step=0;
    int32_t update=-1;
    bool running=false;
} revolverSprintProbe;

bool privateRevolverPartsRequested(){
    static const bool requested=[] {
        wchar_t flag[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'&&
               GetEnvironmentVariableW(L"BUNKER_VR_REVOLVER_PART_VIEW_PROBE",flag,4)==1&&flag[0]==L'1';
    }();
    return requested;
}
}

bool markPrivateRevolverSprint(uint64_t epoch,int32_t update,bool running){
    const auto* state=scriptLifecycle();
    if(!privateRevolverPartsRequested()||!state||state->epoch!=epoch||!bvr_world_ready(state)||update<0)return false;
    revolverSprintProbe={epoch,state->step,update,running};
    return true;
}

void samplePrivateRevolverDrawnParts(uint64_t epoch,bool fullProximity,const Matrix (&controllers)[2]){
    if(!privateRevolverPartsRequested()||physicsDepth||destructionDepth)return;
    static unsigned generalRemaining=1200,approachRemaining=1400,sprintRemaining=1400;
    static uint64_t lastHand=0,lastEpoch=0,lastFrame=0;
    static EntityIdentity lastOwner{};
    static Matrix previous[5]{},previousNewton[5]{};
    static Vec3 previousRoot{};
    static bool hadNewton=false;
    const auto* state=scriptLifecycle();
    const auto& mark=revolverSprintProbe;
    // A long setup can exhaust the general trace before the measured movement.
    const int32_t update=state&&mark.epoch==epoch&&state->step==mark.step+1?mark.update:-1;
    if(update<0 && state && mark.epoch==epoch && mark.update>=0 && state->step>=mark.step && state->step-mark.step<=4){
        static unsigned gaps=0;
        if(gaps++<96)log("Private render marker gap: frame=%llu sample=%d stamp=%llu current=%llu generalLeft=%u",
            static_cast<unsigned long long>(heldRenderFrame),mark.update,static_cast<unsigned long long>(mark.step),
            static_cast<unsigned long long>(state->step),generalRemaining);
    }
    unsigned& remaining=update>=200?approachRemaining:update>=0?sprintRemaining:generalRemaining;
    if(!remaining||lastFrame==heldRenderFrame)return;
    const auto missing=[&](const char* reason){
        static unsigned reports=0;
        if(update>=0&&reports<96){++reports;log("Private drawn sample missing: frame=%llu update=%d reason=%s",
            static_cast<unsigned long long>(heldRenderFrame),update,reason);}
    };
    unsigned ownerSide=2;
    for(unsigned side=0;side<2;++side){
        const auto& held=gameplayHolds[side];
        if(held.body&&held.epoch==epoch&&!held.releasePending&&!held.weaponSupport&&
           nativeOwnedWeaponFrameKind(epoch,side,held.hand)==0&&liveGameplayOwner(held)){ownerSide=side;break;}
    }
    if(ownerSide>=2){missing("owner");return;}
    const auto& hold=gameplayHolds[ownerSide];
    const auto& peer=gameplayHolds[1-ownerSide];
    const bool support=peer.body&&peer.weaponSupport&&!peer.releasePending&&peer.semantic.entityID==hold.semantic.entityID;
    void* mesh=reinterpret_cast<void* (*)(void*)>(imageBase+bvr::retail::entity_mesh_accessor_thunk)(reinterpret_cast<void*>(hold.semantic.owner));
    if(!mesh){missing("mesh");return;}
    constexpr const char* names[]{"j_revolver","j_cylinder","j_trigger","j_hammer","j_release","j_ring"};
    Matrix drawn[6],frames[6];
    for(unsigned i=0;i<6;++i){
        ProbeName key;std::strcpy(key.text,names[i]);key.length=std::strlen(names[i]);
        const auto node=reinterpret_cast<void* (*)(void*,const ProbeName*)>(imageBase+bvr::retail::mesh_bone_by_name)(mesh,&key);
        if(!node){missing(names[i]);return;}
        drawn[i]=field<Matrix>(node,0x7c);
        if(update>=0){
            const auto& m=drawn[i].m;
            log("Private drawn bone: frame=%llu update=%d bone=%u basis=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g",
                static_cast<unsigned long long>(heldRenderFrame),update,i,m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[8],m[9],m[10],m[11],m[12],m[13],m[14],m[15]);
        }
        if(weaponSocketFrame(drawn[i],frames[i]))continue;
        // A measurement must also see frames refused by the gameplay socket
        // validator. The independent check uses all sixteen raw elements and
        // stock skinned vertices; this orientation is only for angular travel.
        frames[i]=drawn[i];
        for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)frames[i].m[row*4+col]*=100.f;
        if(!rigidifyNearRigid(frames[i])){missing(names[i]);return;}
    }
    const Matrix& root=frames[0];const Matrix* parts=frames+1;
    if(update>=0&&rigidMatrix(controllers[ownerSide])){
        const auto& source=controllers[ownerSide];
        log("Private rendered grip travel: frame=%llu update=%d x=%.6f y=%.6f z=%.6f cx=%.6f cy=%.6f cz=%.6f",
            static_cast<unsigned long long>(heldRenderFrame),int(update),root.m[3],root.m[7],root.m[11],
            source.m[3],source.m[7],source.m[11]);
    }
    const bool consecutive=epoch==lastEpoch&&hold.hand==lastHand&&lastOwner==hold.semantic.entityID&&lastFrame+1==heldRenderFrame;
    const Matrix rootInverse=inverseRigid(root);
    const float frameMm=consecutive?1000.f*heldLength(subtract(heldPosition(root),previousRoot)):0.f;
    float stepMm[5]{},stepDeg[5]{},newtonMm[5]{},boneOffsetMm[5]{};
    Matrix newton[5];
    bool physicsSample=false;
    if(update>=0)for(const auto& a:weaponAssemblies){
        if(a.kind!=0||a.identity!=hold.semantic.entityID||reinterpret_cast<uintptr_t>(a.world)!=hold.world||
           !weaponAssemblyLive(a))continue;
        Matrix frame;
        if(!carrierPartPose(a,a.frame,frame))break;
        physicsSample=true;
        constexpr unsigned indices[]{5,4,0,1,3};
        for(unsigned i=0;i<std::size(indices);++i){
            const unsigned part=indices[i];
            Matrix body,bind;
            if(!carrierPartPose(a,part,body)||
               !weaponSocketFrame(multiply(carrierFrames::parent[part],carrierFrames::restLocal[part]),bind)){
                physicsSample=false;break;
            }
            newton[i]=multiply(multiply(inverseRigid(frame),body),bind);
        }
        break;
    }
    for(unsigned part=0;part<5;++part){
        const Matrix local=multiply(rootInverse,parts[part]);
        if(consecutive){
            const Vec3 d=subtract(heldPosition(local),heldPosition(previous[part]));
            const Vec3 angle=handRotationError(previous[part],local);
            stepMm[part]=1000.f*std::sqrt(dot(d,d));stepDeg[part]=57.29578f*std::sqrt(dot(angle,angle));
        }
        if(physicsSample){
            boneOffsetMm[part]=1000.f*heldLength(subtract(heldPosition(local),heldPosition(newton[part])));
            if(consecutive&&hadNewton)
                newtonMm[part]=1000.f*heldLength(subtract(heldPosition(newton[part]),heldPosition(previousNewton[part])));
            previousNewton[part]=newton[part];
        }
        previous[part]=local;
    }
    previousRoot=heldPosition(root);hadNewton=physicsSample;
    if(update>=246 && update<=401){
        // Preserve actual drawn bone offsets for the independent peak-to-peak check.
        log("Private part positions: frame=%llu cylinder=%.7f,%.7f,%.7f hammer=%.7f,%.7f,%.7f trigger=%.7f,%.7f,%.7f release=%.7f,%.7f,%.7f ring=%.7f,%.7f,%.7f",
            static_cast<unsigned long long>(heldRenderFrame),
            previous[0].m[3],previous[0].m[7],previous[0].m[11],
            previous[2].m[3],previous[2].m[7],previous[2].m[11],
            previous[1].m[3],previous[1].m[7],previous[1].m[11],
            previous[3].m[3],previous[3].m[7],previous[3].m[11],
            previous[4].m[3],previous[4].m[7],previous[4].m[11]);
    }
    lastEpoch=epoch;lastHand=hold.hand;lastOwner=hold.semantic.entityID;lastFrame=heldRenderFrame;--remaining;
    log("Private revolver parts: frame=%llu support=%d continuous=%d cylinderMm=%.4f triggerMm=%.4f hammerMm=%.4f cylinderDeg=%.4f triggerDeg=%.4f hammerDeg=%.4f",
        static_cast<unsigned long long>(heldRenderFrame),int(support),int(consecutive),stepMm[0],stepMm[1],stepMm[2],stepDeg[0],stepDeg[1],stepDeg[2]);
    if(update>=0)log("Private revolver parts sprint: frame=%llu update=%d sprint=%d proximity=%d support=%d continuous=%d frameMm=%.4f cylinderMm=%.4f triggerMm=%.4f hammerMm=%.4f cylinderDeg=%.4f triggerDeg=%.4f hammerDeg=%.4f newton=%d newtonCylinderMm=%.4f newtonTriggerMm=%.4f newtonHammerMm=%.4f offsetCylinderMm=%.4f offsetTriggerMm=%.4f offsetHammerMm=%.4f releaseMm=%.4f releaseDeg=%.4f ringMm=%.4f ringDeg=%.4f newtonReleaseMm=%.4f newtonRingMm=%.4f offsetReleaseMm=%.4f offsetRingMm=%.4f",
        static_cast<unsigned long long>(heldRenderFrame),int(update),int(mark.running),int(fullProximity),int(support),
        int(consecutive),frameMm,stepMm[0],stepMm[1],stepMm[2],stepDeg[0],stepDeg[1],stepDeg[2],int(physicsSample),
        newtonMm[0],newtonMm[1],newtonMm[2],boneOffsetMm[0],boneOffsetMm[1],boneOffsetMm[2],
        stepMm[3],stepDeg[3],stepMm[4],stepDeg[4],newtonMm[3],newtonMm[4],boneOffsetMm[3],boneOffsetMm[4]);
}
bool readNativeShotgunDrawnProbe(uint64_t epoch,bool reset,unsigned* renders,float* spreadMm,float* alongMm,float* frameMm){
    auto& p=shotgunDrawnProbe;
    if(renders)*renders=0;if(spreadMm)*spreadMm=0;if(alongMm)*alongMm=0;if(frameMm)*frameMm=0;
    if(frameMm&&p.renders){float s=0;for(unsigned i=0;i<3;++i)s=std::max(s,p.fhi[i]-p.flo[i]);*frameMm=s*1000.f;}
    if(p.epoch!=epoch){resetShotgunDrawnProbe(epoch);return reset;}
    if(renders)*renders=p.renders;
    if(p.renders){
        float spread=0;for(unsigned i=0;i<3;++i)spread=std::max(spread,p.hi[i]-p.lo[i]);
        if(spreadMm)*spreadMm=spread*1000.f;
        if(alongMm)*alongMm=p.alongHi>=p.alongLo?(p.alongHi-p.alongLo)*1000.f:0.f;
    }
    if(reset){const unsigned reports=p.reports;resetShotgunDrawnProbe(epoch);p.armed=true;p.reports=reports;}
    return true;
}
