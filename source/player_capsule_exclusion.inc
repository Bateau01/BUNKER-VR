// R87 player-capsule exclusion (player_capsule_exclusion.h). Included into
// native_physics.cpp before handOverlap, in its namespace.
//
// Native facts (Steam 0x140xxxxxx / Epic 0x140yyyyyy, both decompiled):
// - World shape query 140384e90 / 14037de90 (identical 32-byte prologue).
//   With its 8th argument (character query) set it skips every body whose
//   CollideCharacter byte +0x222 is 0, accumulates the push-out per axis and
//   calls callback vtable slot 1 (body, collide data) per hit body.
// - The character's own queries pass its body +0x788 as the skipped body and
//   1 as the character argument: CheckCharacterFits 1403eabe0 / 1403e34c0 and
//   the movement sweep 1403ead90, called from 140745590 / 140745eb0 (which add
//   the push-out to the capsule position +0x68) inside 140746cb0 (Update).
// - SetCollideCharacter 14069a860 / 140690860 is "mov [rcx+0x222],dl" then a
//   virtual at +0x1f0 that is a bare RET in both editions (14004cc70 /
//   14004ca80): the byte is the whole state.
// - Newton pair filter 140745220 / 14073afa0 (hooked as handOverlap) rejects a
//   character (+0x221) against a body whose +0x222 is 0.
// Policy (user decision 2026-11-26 "Handled items only"): in the PLAYER
// character's own queries only (skip body == the player's +0x788, any thread:
// they run on HPL job threads), excluded bodies are dropped from the per-body
// callback and the push-out is recomputed without them (CapsuleQueryFilter).
// NPC character queries, Newton pairs with NPC bodies and every other caller
// are untouched. The Newton pair player-capsule/excluded body is rejected in
// handOverlap. No native collision state is written.
// Doors (user decision 2026-11-26, Alyx): operated swing/slide-door leaves are
// never excluded; their Newton pair with the player's body is kept so they stop
// at Henri, and only their shallow (<= 2 cm) contact is left out of his push-out.
// playerCapsule, playerCapsuleBody and playerCapsuleWorld are defined beside
// playerBodies (the destroy hooks precede this file).
std::atomic<unsigned long> playerCapsuleThread{0};
NativeWorldCollision originalWorldCollision=nullptr;
bool worldContains(void* world,size_t listOffset,uintptr_t identity);
// r87b diagnostic counters (read and reset once per second by the tick).
std::atomic<unsigned> capsulePairRejects{0},capsulePlayerQueries{0},capsuleToggled{0},capsuleExcludedHits{0},capsuleCharacterQueries{0},capsuleSoftLeafContacts{0};
bool playerCapsuleExcludedPair(const void* a,const void* b){
    const auto body=playerCapsuleBody.load(std::memory_order_acquire);
    if(!body||!playerCapsule.active())return false;
    const auto x=reinterpret_cast<uintptr_t>(a),y=reinterpret_cast<uintptr_t>(b);
    const bool rejected=(x==body&&playerCapsule.contains(y))||(y==body&&playerCapsule.contains(x));
    if(rejected)capsulePairRejects.fetch_add(1,std::memory_order_relaxed);
    return rejected;
}
// r87c (capsuledrawer/tr-capsuleprop: "exclusion bypassed" on 12 different HPL job threads, skip ==
// the player's body, never the world-update thread): the player's character update runs on worker
// threads, so the filter must not change shared state (the former +0x222 toggle was guarded to the
// world-update thread and therefore never applied to the push-out). Excluded bodies are now dropped
// in the per-body callback and the push-out is recomputed from the remaining bodies exactly as
// 140384e90 / 14037de90 accumulates it: per contact normal*depth (collide data +0x18 points, +0x30
// count; point normal +0x24, depth +0x30), per-axis value of largest magnitude. No native flag,
// body or shape is written; NPC queries never enter this path.
struct CapsuleQueryFilter {
    using Callback=void (*)(CapsuleQueryFilter*,void*,const NativeCollisionData*);
    struct Table {void* destructor=nullptr;Callback contact=nullptr;};
    Table* table=nullptr;void* inner=nullptr;Vec3 push{};bool hit=false;unsigned excluded=0,softened=0;
    void* bodies[4]{};unsigned count=0;uint64_t now=0;
    static void contact(CapsuleQueryFilter* self,void* body,const NativeCollisionData* data){
        if(!self)return;
        if(playerCapsule.contains(reinterpret_cast<uintptr_t>(body))){++self->excluded;return;}
        // 2026-11-26 (Alyx doors): an operated door leaf stays solid; only its
        // shallow contact is left out of the push-out, so it stops at Henri
        // instead of creeping him (SoftDoorLeaves). Deeper overlap: native.
        if(body&&data&&data->begin&&data->count>0&&data->count<=4096&&softDoorLeaves.contains(reinterpret_cast<uintptr_t>(body),self->now)){
            float deepest=0;
            for(int i=0;i<data->count;++i){const float d=data->begin[i].depth;if(std::isfinite(d)&&d>deepest)deepest=d;}
            if(softDoorLeaves.shallowContact(reinterpret_cast<uintptr_t>(body),deepest,self->now)){++self->softened;return;}
        }
        self->hit=true;
        if(body&&self->count<4){
            bool known=false;for(unsigned i=0;i<self->count;++i)known|=self->bodies[i]==body;
            if(!known)self->bodies[self->count++]=body;
        }
        if(data&&data->begin&&data->count>0&&data->count<=4096)
            for(int i=0;i<data->count;++i){
                const auto& p=data->begin[i];
                const Vec3 v{p.normal.x*p.depth,p.normal.y*p.depth,p.normal.z*p.depth};
                if(!finite(v))continue;
                if(std::fabs(v.x)>std::fabs(self->push.x))self->push.x=v.x;
                if(std::fabs(v.y)>std::fabs(self->push.y))self->push.y=v.y;
                if(std::fabs(v.z)>std::fabs(self->push.z))self->push.z=v.z;
            }
        // Forward the kept body to the native collector exactly as the query would have.
        if(self->inner){
            void** table=*reinterpret_cast<void***>(self->inner);
            reinterpret_cast<void (*)(void*,void*,const void*)>(table[1])(self->inner,body,data);
        }
    }
};
static_assert(offsetof(CapsuleQueryFilter,table)==0);
static_assert(offsetof(CapsuleQueryFilter::Table,contact)==sizeof(void*));
// Bounded telemetry: capsule push-outs by dynamic bodies that are not excluded (any thread).
void reportCapsulePush(const Vec3& push,const CapsuleQueryFilter& seen,bool applied){
    const float horizontal=std::hypot(push.x,push.z);
    if(!(horizontal>.002f)||!log||!newtonMass248)return;
    void* dynamic=nullptr;float mass=0;
    for(unsigned i=0;i<seen.count&&!dynamic;++i){
        void* raw=field<void*>(seen.bodies[i],0x2b8);float m=0,ix=0,iy=0,iz=0;
        if(raw){newtonMass248(raw,&m,&ix,&iy,&iz);if(std::isfinite(m)&&m>0){dynamic=seen.bodies[i];mass=m;}}
    }
    if(!dynamic)return;
    static std::atomic<uint64_t> last{0};static std::atomic<unsigned> lines{0};
    const auto now=GetTickCount64();uint64_t previous=last.load(std::memory_order_relaxed);
    if(lines.load(std::memory_order_relaxed)>=200||(previous&&now-previous<250)||
       !last.compare_exchange_strong(previous,now))return;
    lines.fetch_add(1,std::memory_order_relaxed);
    log("Player capsule pushed by a dynamic body: pushMm=(%.1f,%.1f,%.1f) horizontalMm=%.1f applied=%d bodies=%u first=%p mass=%g excludedSkipped=%u",
        push.x*1000,push.y*1000,push.z*1000,horizontal*1000,int(applied),seen.count,dynamic,mass,seen.excluded);
}
uint64_t playerCapsuleWorldCollision(void* world,Vec3* push,void* shape,const Matrix* pose,void* skip,
    uint8_t a6,uint8_t a7,uint8_t character,void* callback,uint8_t a10,int a11,int a12,uint32_t a13,int a14,uint8_t a15){
    const auto body=playerCapsuleBody.load(std::memory_order_acquire);
    if(character&&playerCapsule.active())capsuleCharacterQueries.fetch_add(1,std::memory_order_relaxed);
    if(!character||!skip||!body||reinterpret_cast<uintptr_t>(skip)!=body)
        return originalWorldCollision(world,push,shape,pose,skip,a6,a7,character,callback,a10,a11,a12,a13,a14,a15);
    CapsuleQueryFilter::Table table{nullptr,CapsuleQueryFilter::contact};
    // Native forwards bodies to the caller's collector only when a push output
    // was requested; keep that (a null-push query gets no callbacks).
    CapsuleQueryFilter filter;filter.table=&table;filter.inner=push?callback:nullptr;filter.now=GetTickCount64();
    // A push output is required for the native per-body callback; keep the caller's own.
    Vec3 scratch{};Vec3* out=push?push:&scratch;
    const auto native=originalWorldCollision(world,out,shape,pose,skip,a6,a7,character,&filter,a10,a11,a12,a13,a14,a15);
    if(!filter.excluded&&!filter.softened){
        if(push&&native)reportCapsulePush(*push,filter,callback!=nullptr);
        return native;     // nothing excluded was touched: the native result as is
    }
    if(filter.softened)capsuleSoftLeafContacts.fetch_add(filter.softened,std::memory_order_relaxed);
    capsulePlayerQueries.fetch_add(1,std::memory_order_relaxed);
    capsuleExcludedHits.fetch_add(filter.excluded,std::memory_order_relaxed);
    if(push)*push=filter.push;
    if(push&&filter.hit)reportCapsulePush(*push,filter,callback!=nullptr);
    return filter.hit?1:0;
}// R87e (S2): the quarantine overlap test. A body counts as overlapping the
// capsule only with a contact deeper than 1 mm (native collide data: points at
// +0x18, count +0x30, point depth +0x30); a zero/near-zero resting touch is clear,
// so a released body lying against the capsule is not excluded forever.
struct CapsuleOverlapCollector {
    using Callback=void (*)(CapsuleOverlapCollector*,void*,const NativeCollisionData*);
    struct Table {void* destructor=nullptr;Callback contact=nullptr;};
    Table* table=nullptr;void* bodies[32]{};unsigned count=0;bool invalid=false;
    static constexpr float minimumDepth=.001f;
    static void collect(CapsuleOverlapCollector* self,void* body,const NativeCollisionData* data){
        if(!self)return;
        if(!body){self->invalid=true;return;}
        float deepest=0;
        if(data&&data->begin&&data->count>0&&data->count<=4096)
            for(int i=0;i<data->count;++i){const float d=data->begin[i].depth;if(std::isfinite(d)&&d>deepest)deepest=d;}
        if(!(deepest>minimumDepth))return;
        for(unsigned i=0;i<self->count;++i)if(self->bodies[i]==body)return;
        if(self->count==32){self->invalid=true;return;}
        self->bodies[self->count++]=body;
    }
    bool penetrates(uintptr_t id)const{
        for(unsigned i=0;i<count;++i)if(reinterpret_cast<uintptr_t>(bodies[i])==id)return true;
        return false;
    }
};
static_assert(offsetof(CapsuleOverlapCollector,table)==0);
// R87d: a pickup/thrown entity body just spawned at a releasing hand (scripts:
// readied, carried, health material and mask drops, grenade/flare drops, bottle
// throws). Player-only quarantine; native collision with everything else, the
// throw velocity, noise and flags are untouched. Owner (script) thread.
// R87e: a quarantined body clearly away from the capsule centre (Newton pose):
// more than 1.2 m horizontally or 1.6 m vertically. Used when the overlap query
// is unknown and to choose evictions; never dereferences a retired body.
void* playerCapsuleCharacter(void* world);
bool capsuleBodyFar(uintptr_t id,const Vec3& capsule){
    if(!id||!getBodyMatrix||!finite(capsule))return false;
    void* raw=field<void*>(reinterpret_cast<void*>(id),0x2b8);
    if(!raw)return false;
    float pose[16]{};getBodyMatrix(raw,pose);
    const float dx=pose[12]-capsule.x,dy=pose[13]-capsule.y,dz=pose[14]-capsule.z;
    if(!std::isfinite(dx)||!std::isfinite(dy)||!std::isfinite(dz))return false;
    return std::hypot(dx,dz)>1.2f||std::fabs(dy)>1.6f;
}
bool registerSpawnedForPlayerCapsule(uint64_t epoch,void* body){    const auto* state=scriptLifecycle();
    if(!body||destructionDepth||!state||state->epoch!=epoch||!bvr_world_ready(state)||!playerCapsuleWorld)return false;
    void* world=field<void*>(body,0x128);
    if(reinterpret_cast<uintptr_t>(world)!=playerCapsuleWorld||field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable||
       !worldContains(world,0x20,reinterpret_cast<uintptr_t>(body)))return false;
    if(playerCapsule.full()){
        void* character=playerCapsuleCharacter(world);
        const Vec3 at=character?field<Vec3>(character,0x68):Vec3{};
        playerCapsule.makeRoom([&](uintptr_t id){return character&&capsuleBodyFar(id,at);});
    }
    const bool accepted=playerCapsule.releaseSpawned(playerCapsuleWorld,reinterpret_cast<uintptr_t>(body),GetTickCount64());
    static unsigned reports=0;
    if(log&&reports<96){++reports;log("Player capsule exclusion: body=%p event=spawned accepted=%d active=%u",body,int(accepted),playerCapsule.count());}
    return accepted;
}
// The player's character body (+0x788) for this world, or null.
void* playerCapsuleCharacter(void* world){
    if(!imageBase||!world)return nullptr;
    void* global=field<void*>(reinterpret_cast<void*>(imageBase+bvr::retail::game_root),0);
    void* player=global?field<void*>(global,0x170):nullptr;
    void* character=player?field<void*>(player,0x138):nullptr;
    if(!character||field<uintptr_t>(character,0)!=imageBase+bvr::retail::character_body_vtable||
       field<void*>(character,0x750)!=world)return nullptr;
    return character;
}
void clearPlayerCapsuleExclusion(){
    playerCapsule.clear();softDoorLeaves.clear();playerCapsuleBody.store(0,std::memory_order_release);playerCapsuleWorld=0;
}
void tickPlayerCapsuleExclusion(void* world){
    if(!originalWorldCollision||!world)return;
    const auto* state=scriptLifecycle();
    void* character=state&&bvr_world_ready(state)?playerCapsuleCharacter(world):nullptr;
    void* body=character?field<void*>(character,0x788):nullptr;
    if(body&&(field<uintptr_t>(body,0)!=imageBase+bvr::retail::physics_body_vtable||field<void*>(body,0x128)!=world)){
        static bool reported=false;
        if(!reported&&log){reported=true;log("Player capsule exclusion inactive: character body layout not recognized");}
        body=nullptr;
    }
    if(!body){
        if(playerCapsuleWorld==reinterpret_cast<uintptr_t>(world))clearPlayerCapsuleExclusion();
        return;
    }
    if(playerCapsuleWorld&&playerCapsuleWorld!=reinterpret_cast<uintptr_t>(world))playerCapsule.retireWorld(playerCapsuleWorld);
    playerCapsuleWorld=reinterpret_cast<uintptr_t>(world);
    playerCapsuleThread.store(GetCurrentThreadId(),std::memory_order_relaxed);
    playerCapsuleBody.store(reinterpret_cast<uintptr_t>(body),std::memory_order_release);
    const auto w=reinterpret_cast<uintptr_t>(world);const auto now=GetTickCount64();
    static unsigned reports=0;
    const auto report=[&](uintptr_t id,CapsuleExclusionEvent event){
        if(!log||reports>=96)return;++reports;
        static const char* names[]{"none","added","quarantined","cleared","cap-released","resting","regripped","solid"};
        log("Player capsule exclusion: body=%p event=%s active=%u",reinterpret_cast<void*>(id),names[unsigned(event)],playerCapsule.count());
    };
    bool added=false;
    playerCapsule.begin();
    const Vec3 capsuleAt=field<Vec3>(character,0x68);
    const auto farFromCapsule=[&](uintptr_t id){return capsuleBodyFar(id,capsuleAt);};
    const auto holdBody=[&](uintptr_t id,CapsuleExclusionKind kind,unsigned side){
        // A hold is never refused for stale quarantined drops (R87e).
        if(playerCapsule.full()&&!playerCapsule.contains(id))playerCapsule.makeRoom(farFromCapsule);
        if(!id||id==reinterpret_cast<uintptr_t>(body)||!worldContains(world,0x20,id)||
           field<void*>(reinterpret_cast<void*>(id),0x128)!=world)return;
        const auto event=playerCapsule.hold(w,id,kind,side);
        if(event==CapsuleExclusionEvent::Added)added=true;
        if(event!=CapsuleExclusionEvent::None)report(id,event);
    };
    for(unsigned side=0;side<2;++side){
        // R87e (C1): the anchored mechanism body only by the script's verdict this
        // update: an open, unlocked, unblocked door/slide-door leaf (Leaf) or a
        // drawer/lever/wheel (Mechanism). A closed, locked or blocked leaf, or no
        // fresh verdict, is solid for the player at once (native push-out resolves
        // any overlap: the player never ends beyond a closed door).
        // S4: a latch tab's frame (doorHandFrame1050) is the locker shell; it stays
        // solid for the capsule and is excluded for that hand only.
        const uintptr_t mechanism=scriptDoorHandWrapper(side);
        if(!mechanism)continue;
        // User decision 2026-11-26 (Alyx): door and slide-door leaves are never
        // excluded. Verdict 2 (operable open leaf) stays solid and only its
        // shallow contact is left out of Henri's push-out (SoftDoorLeaves), so a
        // hand-driven leaf stops at him; any other verdict is fully native.
        const unsigned verdict=scriptDoorHandCapsule(side);
        if(verdict==3){holdBody(mechanism,CapsuleExclusionKind::Mechanism,side);continue;}
        if(playerCapsule.makeSolid(mechanism))report(mechanism,CapsuleExclusionEvent::Solid);
        if(verdict==2&&worldContains(world,0x20,mechanism)&&field<void*>(reinterpret_cast<void*>(mechanism),0x128)==world){
            const bool fresh=!softDoorLeaves.contains(mechanism,now);
            softDoorLeaves.set(mechanism,now);
            static unsigned leafReports=0;
            if(fresh&&log&&leafReports<64){++leafReports;log("Player capsule door leaf: body=%p event=solid-leaf side=%u",reinterpret_cast<void*>(mechanism),side);}
        } else if(softDoorLeaves.drop(mechanism)&&log){
            static unsigned dropReports=0;
            if(dropReports<64){++dropReports;log("Player capsule door leaf: body=%p event=native verdict=%u",reinterpret_cast<void*>(mechanism),verdict);}
        }
    }
    // Every connected body of a held graph (a hand's gravity/character claim).
    heldBodies.each([&](const HeldBodyIdentity& id){
        if(id.world!=w)return;
        const auto users=heldFlags.users(id.ticket,HeldCharacterCollision);
        for(unsigned side=0;side<2;++side)if(users&(1u<<side))holdBody(id.wrapper,CapsuleExclusionKind::Prop,side);
    });
    playerCapsule.end(now);
    // r87a60 diagnostic (capsuledrawer 214 mm, tr-capsuleprop 542 mm of feet travel with no push-out
    // logged): per-update capsule motion while anything is excluded, with the character's own and
    // external velocities (0x140745590 adds (+0x124 + +0x6a4)*dt), bounded.
    {
        static Vec3 last{};static uintptr_t lastWorld=0;static unsigned lines=0;static uint64_t lastLine=0;
        const Vec3 at=field<Vec3>(character,0x68);
        if(lastWorld==w&&playerCapsule.count()&&finite(at)&&finite(last)){
            const float moved=std::hypot(at.x-last.x,at.z-last.z);
            if(moved>.003f&&log&&(lines<120||(lines<400&&now-lastLine>=1000))){
                ++lines;lastLine=now;
                const Vec3 v=field<Vec3>(character,0x124),e=field<Vec3>(character,0x6a4);
                log("Player capsule moved while excluding: horizontalMm=%.1f d=(%.4f,%.4f,%.4f) velocity=(%.3f,%.3f,%.3f) external=(%.3f,%.3f,%.3f) members=%u quarantining=%d",
                    moved*1000,at.x-last.x,at.y-last.y,at.z-last.z,v.x,v.y,v.z,e.x,e.y,e.z,playerCapsule.count(),int(playerCapsule.quarantining()));
            }
        }
        last=at;lastWorld=w;
        // r87b: once per second while excluding, which channel is active. The character's own body
        // (+0x788) in Newton: its mass and how far its Newton pose is from the capsule centre.
        static uint64_t summaryAt=0;static unsigned summaries=0;
        if(playerCapsule.count()&&log&&summaries<120&&now-summaryAt>=1000){
            summaryAt=now;++summaries;
            float mass=-1,ix=0,iy=0,iz=0,pose[16]{};void* raw=field<void*>(body,0x2b8);
            if(raw&&newtonMass248)newtonMass248(raw,&mass,&ix,&iy,&iz);
            if(raw&&getBodyMatrix)getBodyMatrix(raw,pose);
            log("Player capsule channels: filteredQueries=%u characterQueries=%u unused=%u excludedHits=%u pairRejects=%u bodyMass=%g bodyToCapsuleMm=(%.1f,%.1f,%.1f) members=%u",
                capsulePlayerQueries.exchange(0),capsuleCharacterQueries.exchange(0),capsuleToggled.exchange(0),capsuleExcludedHits.exchange(0),
                capsulePairRejects.exchange(0),mass,(pose[12]-at.x)*1000,(pose[13]-at.y)*1000,(pose[14]-at.z)*1000,playerCapsule.count());
        }
        // 2026-11-26: once per second while an operated door leaf touches Henri shallowly.
        static uint64_t leafAt=0;static unsigned leafLines=0;
        if(log&&leafLines<120&&now-leafAt>=1000&&capsuleSoftLeafContacts.load(std::memory_order_relaxed)){
            leafAt=now;++leafLines;
            log("Player capsule door leaf contact: shallowContactsIgnored=%u maxDepthMm=%.0f",
                capsuleSoftLeafContacts.exchange(0),double(SoftDoorLeaves::maxDepth*1000));
        }
    }
    if(playerCapsule.quarantining()){
        void* shapes=field<void*>(character,0x790);
        const int index=field<int>(character,0x778);
        void* shape=shapes&&index>=0&&index<8?field<void*>(shapes,size_t(index)*8):nullptr;
        Matrix pose=identity();const Vec3 at=field<Vec3>(character,0x68);
        pose.m[3]=at.x;pose.m[7]=at.y;pose.m[11]=at.z;
        CapsuleOverlapCollector::Table table{nullptr,CapsuleOverlapCollector::collect};
        CapsuleOverlapCollector collector;collector.table=&table;
        bool known=false;
        if(shape&&finite(at)){
            Vec3 push{};
            originalWorldCollision(world,&push,shape,&pose,body,0,uint8_t(field<uint8_t>(character,0x42)==0),1,&collector,
                field<uint8_t>(character,0x41),field<int>(character,0x108),field<int>(character,0x44),
                field<uint32_t>(character,0x4c),field<int>(character,0x730),0);
            known=!collector.invalid;
        }
        if(!known){   // bounded: unknown overlap results fall back to the distance test
            static unsigned unknowns=0;
            if(log&&unknowns<40){++unknowns;log("Player capsule exclusion: overlap query unknown (shape=%d invalid=%d) entries=%u; distance test used",shape!=nullptr,int(collector.invalid),playerCapsule.count());}
        }
        static const auto getVelocity=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetVelocity");
        playerCapsule.evaluate(now,[&](uintptr_t id){
            // Unknown query (no shape, or >32 touching bodies): only a body still near
            // the capsule counts as overlapping, so an entry never sticks forever.
            if(!known)return !farFromCapsule(id);
            return collector.penetrates(id);
        },report,[&](uintptr_t id){
            // R88: a released mechanism still sliding/swinging (> 2 cm/s) stays excluded; one far from
            // the capsule never matters (it is cleared rather than held forever).
            if(!getVelocity||farFromCapsule(id))return false;
            void* raw=field<void*>(reinterpret_cast<void*>(id),0x2b8);
            if(!raw)return false;
            float v[3]{};getVelocity(raw,v);
            return std::isfinite(v[0])&&std::isfinite(v[1])&&std::isfinite(v[2])&&v[0]*v[0]+v[1]*v[1]+v[2]*v[2]>.02f*.02f;
        });
    }
    // Newton 2.36 may keep a manifold after the pair filter starts rejecting
    // it (see endNativePlayerBodies). Flush only for a newly excluded body
    // actually in contact with the player's capsule, outside the HPL update.
    if(added&&invalidateContacts&&bodyData){
        static const auto module=GetModuleHandleW(L"Newton.dll");
        static const auto firstContact=procedure<void* (*)(const void*)>(module,"NewtonBodyGetFirstContactJoint");
        static const auto nextContact=procedure<void* (*)(const void*,const void*)>(module,"NewtonBodyGetNextContactJoint");
        static const auto body0=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody0");
        static const auto body1=procedure<void* (*)(const void*)>(module,"NewtonJointGetBody1");
        void* raw=field<void*>(body,0x2b8);bool conflict=false;unsigned guard=0;
        if(raw&&firstContact&&nextContact&&body0&&body1)
            for(void* joint=firstContact(raw);joint&&guard<64&&!conflict;joint=nextContact(raw,joint),++guard){
                void* other=body0(joint)==raw?body1(joint):body0(joint);
                if(other&&playerCapsule.contains(reinterpret_cast<uintptr_t>(bodyData(other))))conflict=true;
            }
        if(conflict){
            invalidateContacts(field<void*>(world,0x240));
            if(log&&reports<96){++reports;log("Player capsule exclusion: contact cache refreshed for a newly held body");}
        }
    }
}
bool preparePlayerCapsuleHook(){
    // Identical in Steam 140384e90 and Epic 14037de90 (bunker_ghidra).
    static const unsigned char prologue[]{0x48,0x8b,0xc4,0x4c,0x89,0x48,0x20,0x4c,0x89,0x40,0x18,0x48,0x89,0x48,0x08,0x55,
        0x41,0x54,0x41,0x55,0x48,0x8d,0xa8,0x08,0xff,0xff,0xff,0x48,0x81,0xec,0xe0,0x01};
    void* target=reinterpret_cast<void*>(imageBase+bvr::retail::world_collision);
    void* overlap=reinterpret_cast<void*>(imageBase+bvr::retail::physics_set_character_collision);
    static const unsigned char setter[]{0x48,0x8b,0x01,0x88,0x91,0x22,0x02,0x00,0x00,0x48,0xff,0xa0,0xf0,0x01,0x00,0x00};
    if(std::memcmp(target,prologue,sizeof(prologue))||std::memcmp(overlap,setter,sizeof(setter))){
        if(log)log("Player capsule exclusion unavailable: world query or CollideCharacter setter layout differs");
        return true; // optional feature: native behaviour stays
    }
    if(MH_CreateHook(target,reinterpret_cast<void*>(playerCapsuleWorldCollision),reinterpret_cast<void**>(&originalWorldCollision))!=MH_OK||
       MH_QueueEnableHook(target)!=MH_OK){originalWorldCollision=nullptr;return false;}
    return true;
}
