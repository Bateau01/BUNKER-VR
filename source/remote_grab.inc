// R14: SOMA VR 1.1.1 remote grab (S26HD/HG, accessibility_hd.inc) for
// Bunker. Opt-in (mode 0 = off). Values and pure rules: remote_grab.h.
// - Query (script thread, outside NewtonUpdate): Newton AABB scan around the
//   aim ray, cone shortlist of <= 8 dynamic bodies (<= 25 kg), then for each
//   a ray from the aim origin toward the body: the first hit must be that
//   prop (same owner), and its hit point passes the narrow visibility cone.
//   SOMA uses an exact point-to-body query; Newton's closest point supports
//   only convex pairs, so the surface point along that ray is used instead.
//   The connected set must be same-owner, dynamic and unanchored (held graph).
// - Pull (after the outer physics update): velocity-only servo of the whole
//   connected set toward the hand, ended by grip release, 3 s, obstruction,
//   body/owner change, hand ownership, map change. While it runs, the
//   initiating press keeps a bounded closing window, so the ordinary
//   contact dispatch can take the item when it touches the palm.
unsigned remoteGrabModeValue=0;
RemotePull remotePulls[2];
struct RemoteCandidates {uint64_t epoch=0;void* wrapper[RemoteGrabShortlist::capacity]{};Vec3 point[RemoteGrabShortlist::capacity]{};unsigned count=0;void* directStatic=nullptr;};
RemoteCandidates remoteCandidates[2];
struct RemoteSelf {uintptr_t world=0,wrapper=0;} remoteSelf;
void setRemoteGrabMode(unsigned mode) {
    if(mode>5)return;
    remoteGrabModeValue=mode;
    if(!RemoteGrabRange::enabled(mode)){
        remoteSelf={};
        for(unsigned side=0;side<2;++side){
            if(remotePulls[side].active())gripEdges[side].cancelClosing();
            remotePulls[side].clear();remoteCandidates[side]={};
        }
    }
}
unsigned remoteGrabMode(){return remoteGrabModeValue;}
// 0 = free; otherwise the first failing condition (bounded diagnostics).
static unsigned remoteHandBusy(uint64_t epoch,unsigned side,const HandBodyLease*& lease) {
    lease=side<2?bodyLeases.find(bodyLeases.at(side)):nullptr;
    const auto* state=scriptLifecycle();
    if(side>1||!lease||lease->epoch!=epoch)return 1;
    if(!lease->warmed)return 2;
    if(!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state))return 3;
    if(!nativeHandWorldReady(epoch,reinterpret_cast<void*>(lease->world)))return 4;
    if(!handRequests[side].tracked||handRequests[side].retainedSafe)return 5;
    if(handModes[side]!=HandServoMode::Free)return 6;
    if(gameplayHolds[side].body||heldGrips.at(side))return 7;
    if(grabIntent.busy())return 8;
    if(nativePhysicalMechanismBusy139(epoch,side))return 9;
    return 0;
}
static bool remoteHandFree(uint64_t epoch,unsigned side,const HandBodyLease*& lease){return remoteHandBusy(epoch,side,lease)==0;}
static bool remoteHelperBody(const void* wrapper) {
    if(!wrapper)return false;
    for(unsigned side=0;side<2;++side){
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(lease&&reinterpret_cast<const void*>(lease->body)==wrapper)return true;
    }
    // 1156a: rays start at the hand, inside the player's own character
    // capsule. playerBodies are the visual body prop's bodies; the capsule
    // itself (ownerless, +0x221 character) is the published remoteSelf
    // (R15, 1173 remote: every blocked ray hit it). Identity comparison only.
    return handleProxyBody(wrapper)||playerBodies.contains(reinterpret_cast<uintptr_t>(wrapper))||
        (remoteSelf.wrapper&&reinterpret_cast<uintptr_t>(wrapper)==remoteSelf.wrapper);
}
// Script thread, outside NewtonUpdate, every remote tick while enabled. The
// stored address is only an identity: validated through the world body list
// here, cleared on world retirement and republished each update.
bool setRemoteGrabSelf(uint64_t epoch,void* body) {
    remoteSelf={};
    const auto* state=scriptLifecycle();
    if(!body||physicsDepth||destructionDepth||!state||state->epoch!=epoch)return false;
    void* world=field<void*>(body,0x128);
    if(!world||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||!field<uint8_t>(body,0x221))return false;
    remoteSelf={reinterpret_cast<uintptr_t>(world),reinterpret_cast<uintptr_t>(body)};
    return true;
}
struct RemoteRayHit {const void* raw=nullptr;float t=1.f;};
static RemoteRayHit remoteRay(void* world,Vec3 a,Vec3 b) {
    using Filter=float (*)(const void*,const float*,int,void*,float);
    using Prefilter=unsigned (*)(const void*,const void*,void*);
    using Ray=void (*)(const void*,const float*,const float*,Filter,void*,Prefilter);
    static const auto ray=procedure<Ray>(GetModuleHandleW(L"Newton.dll"),"NewtonWorldRayCast");
    RemoteRayHit hit;if(!ray||!bodyData||!collisionTrigger)return hit;
    const auto pre=+[](const void* body,const void* shape,void*)->unsigned {
        if(!shape||collisionTrigger(shape))return 0;
        void* wrapper=bodyData(body);
        if(remoteHelperBody(wrapper))return 0;
        // SOMA S26HD pre-filter: non-colliding helper volumes do not block
        // sight. 1158a: a zero-mass, owned body that never collides with the
        // player enclosed the hand (t=0). Map geometry, props and doors
        // collide with the player and still block.
        static const auto mass=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
        if(mass&&wrapper&&field<const void*>(wrapper,0x2b8)==body&&!field<uint8_t>(wrapper,0x222)){
            float m=-1,x=0,y=0,z=0;mass(body,&m,&x,&y,&z);
            if(m==0.f)return 0;
        }
        return 1u;
    };
    const auto filter=+[](const void* body,const float*,int,void* context,float t)->float {
        auto& h=*static_cast<RemoteRayHit*>(context);
        if(std::isfinite(t)&&t>=0&&t<h.t){h.t=t;h.raw=body;}
        return h.t;
    };
    const float start[4]{a.x,a.y,a.z,0},end[4]{b.x,b.y,b.z,0};
    ray(field<void*>(world,0x240),start,end,filter,&hit,pre);
    return hit;
}
// The live wrapper, its raw body and owner entity; never dereferences an
// address that is not a current member of this world's body list.
static bool remoteLiveBody(void* world,void* wrapper,const void*& raw,void*& owner) {
    raw=nullptr;owner=nullptr;
    if(!wrapper||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(wrapper))||field<void*>(wrapper,0x128)!=world)return false;
    raw=field<const void*>(wrapper,0x2b8);owner=field<void*>(wrapper,0x290);
    return raw&&owner&&bodyData&&bodyData(raw)==wrapper;
}
static bool remoteFreeAssembly(void* world,void* wrapper,void* owner,HeldGraph& graph) {
    return captureNativeHeldGraph(world,wrapper,owner,graph)&&graph.count>0&&graph.count<=32&&
        graph.staticAnchors==0&&graph.mass>.001f&&graph.mass<=25.f;
}
static Vec3 remoteBodyCentre(const void* raw) {
    float m[16]{};getBodyMatrix(raw,m);return {m[12],m[13],m[14]};
}
unsigned queryRemoteGrabCandidates(uint64_t epoch,unsigned side,Vec3 origin,Vec3 dir,void* keep) {
    if(side>1)return 0;
    auto& out=remoteCandidates[side];out={};
    const HandBodyLease* lease=nullptr;
    static unsigned rejectReports=0;
    auto reject=[&](const char* why)->unsigned{
        if(rejectReports<24){++rejectReports;log("Remote query rejected: side=%u reason=%s",side,why);}
        return 0;
    };
    if(physicsDepth||destructionDepth)return 0;
    if(!RemoteGrabRange::enabled(remoteGrabModeValue))return 0;
    if(const unsigned busy=remoteHandBusy(epoch,side,lease)){
        static const char* const why[]={"","no lease","warming","state","world","untracked","servo mode","holding","grab intent","mechanism"};
        return reject(why[busy<10?busy:0]);
    }
    if(remotePulls[side].active())return reject("pull active");
    if(!scanBodies||!getBodyMatrix||!bodyData||!finite(origin)||!finite(dir))return reject("api or ray");
    const float length=std::sqrt(dot(dir,dir));if(!(length>.5f))return 0;
    dir={dir.x/length,dir.y/length,dir.z/length};
    void* world=reinterpret_cast<void*>(lease->world);
    static const auto getMass=procedure<void (*)(const void*,float*,float*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetMassMatrix");
    if(!getMass)return 0;
    const float range=RemoteGrabRange::metres(remoteGrabModeValue);
    const Vec3 end{origin.x+dir.x*range,origin.y+dir.y*range,origin.z+dir.z*range};
    struct Scan {RemoteGrabShortlist list;void (*mass)(const void*,float*,float*,float*,float*)=nullptr;} scan;
    scan.list.reset(origin,dir,range);scan.mass=getMass;
    const float pad=.20f+.35f*range;
    const float lo[4]{std::min(origin.x,end.x)-pad,std::min(origin.y,end.y)-pad,std::min(origin.z,end.z)-pad,0};
    const float hi[4]{std::max(origin.x,end.x)+pad,std::max(origin.y,end.y)+pad,std::max(origin.z,end.z)+pad,0};
    scanBodies(field<void*>(world,0x240),lo,hi,+[](const void* raw,void* context){
        auto& s=*static_cast<Scan*>(context);
        if(remoteHelperBody(bodyData(raw)))return;
        float m=0,x=0,y=0,z=0;s.mass(raw,&m,&x,&y,&z);if(!(m>.001f))return;
        float pose[16]{};getBodyMatrix(raw,pose);
        s.list.offer(raw,{pose[12],pose[13],pose[14]},m);
    },&scan);
    // SOMA: the exact aim gets its own chance among dense clutter.
    const auto direct=remoteRay(world,origin,end);
    struct Scored {void* wrapper;Vec3 point;float score;};Scored scored[RemoteGrabShortlist::capacity+1];unsigned n=0;
    unsigned stats[3]{}; // live, free assembly, line of sight
    for(unsigned i=0;i<=scan.list.count;++i){
        const void* raw=i==scan.list.count?direct.raw:scan.list.body[i];
        if(!raw)continue;
        bool duplicate=false;for(unsigned k=0;k<n;++k)if(field<const void*>(scored[k].wrapper,0x2b8)==raw)duplicate=true;
        if(duplicate)continue;
        void* wrapper=bodyData(raw);const void* liveRaw=nullptr;void* owner=nullptr;
        if(!remoteLiveBody(world,wrapper,liveRaw,owner)||liveRaw!=raw)continue;
        ++stats[0];
        if(i==scan.list.count){
            float mass=0,x=0,y=0,z=0;getMass(raw,&mass,&x,&y,&z);
            if(mass==0.f){
                // Only the first physical hit, at the visible surface. The script
                // must confirm a permitted ordinary readable before detachment.
                const Vec3 point{origin.x+dir.x*range*direct.t,origin.y+dir.y*range*direct.t,origin.z+dir.z*range*direct.t};
                float score=0;
                if(RemoteGrabShortlist::visible(origin,dir,range,point,.30f,score)){
                    out.directStatic=wrapper;scored[n++]={wrapper,point,score};
                }
                continue;
            }
        }
        HeldGraph graph;if(!remoteFreeAssembly(world,wrapper,owner,graph))continue;
        ++stats[1];
        const Vec3 centre=remoteBodyCentre(raw);
        // Toward the body centre and slightly past it: the first hit is the
        // visible surface; another owner in between occludes it.
        const Vec3 to{centre.x-origin.x,centre.y-origin.y,centre.z-origin.z};
        const Vec3 beyond{origin.x+to.x*1.25f,origin.y+to.y*1.25f,origin.z+to.z*1.25f};
        const auto hit=remoteRay(world,origin,beyond);
        if(!hit.raw)continue;
        void* hitWrapper=bodyData(hit.raw);const void* hitRaw=nullptr;void* hitOwner=nullptr;
        if(!remoteLiveBody(world,hitWrapper,hitRaw,hitOwner)||hitOwner!=owner){
            static unsigned blockReports=0;
            if(blockReports<16){++blockReports;
                float hm=-1,hx=0,hy=0,hz=0;getMass(hit.raw,&hm,&hx,&hy,&hz);
                const bool liveHit=hitWrapper&&worldContains(world,0x20,reinterpret_cast<uintptr_t>(hitWrapper));
                static const auto aabb=procedure<void (*)(const void*,float*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetAABB");
                float bl[4]{},bh[4]{};if(aabb)aabb(hit.raw,bl,bh);
                log("Remote sight blocker AABB: (%.2f,%.2f,%.2f)-(%.2f,%.2f,%.2f)",bl[0],bl[1],bl[2],bh[0],bh[1],bh[2]);
                log("Remote sight blocked: side=%u t=%.3f hitMass=%.3f liveHit=%d hitOwner=%p owner=%p character=%d collideChar=%d centre=(%.2f,%.2f,%.2f) origin=(%.2f,%.2f,%.2f)",
                    side,hit.t,hm,liveHit,hitOwner,owner,liveHit?field<uint8_t>(hitWrapper,0x221):-1,liveHit?field<uint8_t>(hitWrapper,0x222):-1,
                    centre.x,centre.y,centre.z,origin.x,origin.y,origin.z);}
            continue;
        }
        ++stats[2];
        const Vec3 point{origin.x+(beyond.x-origin.x)*hit.t,origin.y+(beyond.y-origin.y)*hit.t,origin.z+(beyond.z-origin.z)*hit.t};
        float score=0;
        if(!RemoteGrabShortlist::visible(origin,dir,range,point,wrapper==keep?.40f:.30f,score)){
            static unsigned coneReports=0;
            if(coneReports<16){++coneReports;
                const Vec3 v{point.x-origin.x,point.y-origin.y,point.z-origin.z};
                const float dist=std::sqrt(dot(v,v)),along=dot(v,dir);
                log("Remote cone rejected: dist=%.3f along=%.3f side=%.3f range=%.2f origin=(%.2f,%.2f,%.2f) dir=(%.2f,%.2f,%.2f) point=(%.2f,%.2f,%.2f)",
                    dist,along,std::sqrt(std::max(0.f,dist*dist-along*along)),range,origin.x,origin.y,origin.z,dir.x,dir.y,dir.z,point.x,point.y,point.z);}
            continue;
        }
        if(wrapper==keep)score-=.008f;
        if(n<RemoteGrabShortlist::capacity+1)scored[n++]={wrapper,point,score};
    }
    static unsigned queryReports=0;
    if(queryReports<32&&n==0){++queryReports;log("Remote query: side=%u shortlisted=%u direct=%d live=%u graph=%u visible=%u accepted=%u",
        side,scan.list.count,direct.raw!=nullptr,stats[0],stats[1],stats[2],n);}
    for(unsigned i=1;i<n;++i)for(unsigned j=i;j>0&&scored[j].score<scored[j-1].score;--j)std::swap(scored[j],scored[j-1]);
    out.epoch=epoch;
    for(unsigned i=0;i<n&&out.count<RemoteGrabShortlist::capacity;++i){out.wrapper[out.count]=scored[i].wrapper;out.point[out.count]=scored[i].point;++out.count;}
    return out.count;
}
void* readRemoteGrabCandidate(uint64_t epoch,unsigned side,unsigned index,Vec3& point) {
    point={};if(side>1||index>=remoteCandidates[side].count||remoteCandidates[side].epoch!=epoch||physicsDepth||destructionDepth)return nullptr;
    const HandBodyLease* lease=nullptr;if(!remoteHandFree(epoch,side,lease))return nullptr;
    void* wrapper=remoteCandidates[side].wrapper[index];const void* raw=nullptr;void* owner=nullptr;
    if(!remoteLiveBody(reinterpret_cast<void*>(lease->world),wrapper,raw,owner))return nullptr;
    point=remoteCandidates[side].point[index];return wrapper;
}
bool beginRemotePull(uint64_t epoch,unsigned side,void* wrapper,bool readable) {
    if(side>1||physicsDepth||destructionDepth||!RemoteGrabRange::enabled(remoteGrabModeValue))return false;
    const HandBodyLease* lease=nullptr;
    if(!remoteHandFree(epoch,side,lease)||remotePulls[side].active())return false;
    void* world=reinterpret_cast<void*>(lease->world);
    const void* raw=nullptr;void* owner=nullptr;HeldGraph graph;
    if(!remoteLiveBody(world,wrapper,raw,owner))return false;
    if(readable){
        if(remoteCandidates[side].epoch!=epoch||remoteCandidates[side].directStatic!=wrapper)return false;
    }else if(!remoteFreeAssembly(world,wrapper,owner,graph))return false;
    // Both hands never pull the same owner (SOMA).
    if(remotePulls[1-side].active()&&remotePulls[1-side].owner==reinterpret_cast<uintptr_t>(owner))return false;
    // The pull belongs to this hand's current uninterrupted, unconsumed press.
    const auto now=GetTickCount64();const auto edge=gripEdges[side].observe();
    if(edge.body!=lease->id||!edge.pressed||edge.press<=0||edge.consumed||now<edge.sampleTime||now-edge.sampleTime>100)return false;
    if(!gripEdges[side].extendClosing(lease->id,now,now+1000))return false;
    auto& pull=remotePulls[side];pull.clear();
    pull.body=raw;pull.wrapper=wrapper;pull.owner=reinterpret_cast<uintptr_t>(owner);pull.ticket=lease->id;pull.epoch=epoch;pull.press=edge.press;
    static const auto freeze=procedure<void (*)(const void*,int)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodySetFreezeState");
    if(freeze)freeze(raw,0); // wake once; automatic sleep is never disabled
    static unsigned reports=0;
    if(reports<32){++reports;log("Remote pull begin: side=%u mode=%u mass=%.3f bodies=%u",side,remoteGrabModeValue,graph.mass,graph.count);}
    return true;
}
void* remotePullWrapper(uint64_t epoch,unsigned side) {
    if(side>1||!remotePulls[side].active()||remotePulls[side].epoch!=epoch||physicsDepth||destructionDepth)return nullptr;
    const auto* lease=bodyLeases.find(remotePulls[side].ticket);if(!lease)return nullptr;
    void* wrapper=remotePulls[side].wrapper;const void* raw=nullptr;void* owner=nullptr;
    // The stored raw pointer is only an identity: validate through the list.
    if(!wrapper)return nullptr;
    const auto world=reinterpret_cast<void*>(lease->world);
    if(!remoteLiveBody(world,wrapper,raw,owner)||
       raw!=remotePulls[side].body||reinterpret_cast<uintptr_t>(owner)!=remotePulls[side].owner)return nullptr;
    return wrapper;
}
bool remoteCatchActive(unsigned side,uint64_t ticket) {
    return side<2&&remotePulls[side].active()&&(remotePulls[side].ticket==ticket||remotePulls[side].waitingTicket==ticket);
}
static void endRemotePull(unsigned side,const char* reason,float gap) {
    static unsigned reports=0;
    if(reports<48){++reports;log("Remote pull end: side=%u reason=%s age=%.3f gap=%.3f",side,reason,remotePulls[side].age,gap);}
    if(std::strcmp(reason,"caught")!=0)gripEdges[side].cancelClosing();
    remotePulls[side].clear();
}
void stepRemotePulls(void* world,float delta) {
    static const auto getVelocity=procedure<void (*)(const void*,float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetVelocity");
    static const auto setVelocity=procedure<void (*)(const void*,const float*)>(GetModuleHandleW(L"Newton.dll"),"NewtonBodySetVelocity");
    for(unsigned side=0;side<2;++side){
        auto& pull=remotePulls[side];if(!pull.active())continue;
        const auto* lease=bodyLeases.find(pull.ticket);
        // 1160a: closing the grip rebuilds the hand body under a new lease;
        // the grip edge carries the same press across it (resumeClosing), and
        // so does the pull. Any other replacement ends it.
        if(!lease){
            const auto current=bodyLeases.at(side);const auto* next=bodyLeases.find(current);
            const auto carried=gripEdges[side].observe();
            uint64_t adoptedEpoch=0;int64_t adoptedPress=0;
            if(next&&next->epoch==pull.epoch&&carried.body==current&&carried.pressed&&carried.press==pull.press){pull.ticket=current;lease=next;}
            // 1163a: the closed-fist replacement does not carry the press (its
            // edge restarts unpressed, then sees the held grip without an
            // edge). Within this hand's active pull only, the new body adopts
            // that same uninterrupted press (R13 adoptContinuingPress, as the
            // flare handoff); a released grip can never be adopted.
            else if(next&&next->epoch==pull.epoch&&next->warmed&&
                    gripEdges[side].adoptContinuingPress(current,GetTickCount64(),adoptedEpoch,adoptedPress)){
                pull.ticket=current;pull.press=adoptedPress;lease=next;
                gripEdges[side].extendClosing(current,GetTickCount64(),GetTickCount64()+1000);
                static unsigned adoptReports=0;
                if(adoptReports<8){++adoptReports;log("Remote pull adopted continuing press: side=%u hand=%llu press=%lld",side,(unsigned long long)current,(long long)adoptedPress);}
            }
            else if((!next||next->epoch==pull.epoch)&&pull.age<1.f){
                // The replacement is still warming: its edge receives the
                // carried press only once warm. Keep the pull (bounded).
                pull.waitingTicket=current;
                if(!pull.advance(delta)){endRemotePull(side,"timeout or step",-1);}
                continue;
            }
            else{
                static unsigned retireReports=0;
                if(retireReports<8){++retireReports;log("Remote pull hand change: side=%u old=%llu current=%llu next=%d warmed=%d carriedBody=%llu pressed=%d press=%lld want=%lld",
                    side,(unsigned long long)pull.ticket,(unsigned long long)current,next!=nullptr,next?next->warmed:0,(unsigned long long)carried.body,carried.pressed,(long long)carried.press,(long long)pull.press);}
                endRemotePull(side,"hand retired",-1);continue;
            }
        }
        if(lease->world!=reinterpret_cast<uintptr_t>(world))continue;
        const auto* state=scriptLifecycle();
        if(!state||state->epoch!=pull.epoch||lease->epoch!=pull.epoch||!RemoteGrabRange::enabled(remoteGrabModeValue)||
           !bvr_world_interaction_enabled(state)){endRemotePull(side,"state",-1);continue;}
        // Ownership arrived through the ordinary grab: the catch.
        if(gameplayHolds[side].body||heldGrips.at(side)){endRemotePull(side,"caught",0);continue;}
        const auto edge=gripEdges[side].observe();const auto now=GetTickCount64();
        if(edge.body!=pull.ticket||!edge.pressed||edge.press!=pull.press){endRemotePull(side,"grip released",-1);continue;}
        if(edge.consumed){endRemotePull(side,"press consumed",-1);continue;}
        if(!pull.advance(delta)){endRemotePull(side,"timeout or step",-1);continue;}
        void* wrapper=pull.wrapper;const void* raw=nullptr;void* owner=nullptr;HeldGraph graph;
        if(!wrapper||!remoteLiveBody(world,wrapper,raw,owner)||raw!=pull.body||reinterpret_cast<uintptr_t>(owner)!=pull.owner){endRemotePull(side,"body lifetime",-1);continue;}
        if(!remoteFreeAssembly(world,wrapper,owner,graph)){endRemotePull(side,"assembly changed",-1);continue;}
        HandBodyState hand;if(!handJoints[side].snapshot(hand)||!rigidMatrix(hand.pose)){endRemotePull(side,"hand pose",-1);continue;}
        const Vec3 palm{hand.pose.m[3],hand.pose.m[7],hand.pose.m[11]};
        const Vec3 centre=remoteBodyCentre(raw);
        const Vec3 to{centre.x-palm.x,centre.y-palm.y,centre.z-palm.z};
        const Vec3 beyond{palm.x+to.x*1.25f,palm.y+to.y*1.25f,palm.z+to.z*1.25f};
        const auto hit=remoteRay(world,palm,beyond);
        void* hitOwner=nullptr;const void* hitRaw=nullptr;
        if(!hit.raw||!remoteLiveBody(world,bodyData(hit.raw),hitRaw,hitOwner)||hitOwner!=owner){endRemotePull(side,"obstructed",-1);continue;}
        const Vec3 surface{palm.x+(beyond.x-palm.x)*hit.t,palm.y+(beyond.y-palm.y)*hit.t,palm.z+(beyond.z-palm.z)*hit.t};
        const Vec3 gapVector{surface.x-palm.x,surface.y-palm.y,surface.z-palm.z};
        const float gap=std::sqrt(dot(gapVector,gapVector));
        // The press stays dispatchable for contact only while the pull runs.
        gripEdges[side].extendClosing(pull.ticket,now,now+1000);
        if(!getVelocity||!setVelocity)continue;
        float v[4]{};getVelocity(raw,v);
        const Vec3 next=remotePullVelocity({v[0],v[1],v[2]},palm,surface,delta);
        const Vec3 change{next.x-v[0],next.y-v[1],next.z-v[2]};
        for(unsigned k=0;k<graph.count;++k){
            void* member=reinterpret_cast<void*>(graph.dynamic[k]);
            const void* memberRaw=field<const void*>(member,0x2b8);if(!memberRaw)continue;
            float mv[4]{};getVelocity(memberRaw,mv);
            const float nv[4]{mv[0]+change.x,mv[1]+change.y,mv[2]+change.z,0};
            setVelocity(memberRaw,nv);
        }
        static unsigned reports=0;
        if(reports<24&&pull.age<.02f){++reports;log("Remote pull step: side=%u gap=%.3f speed=%.3f",side,gap,std::sqrt(dot(next,next)));}
    }
}
void retireRemoteGrabWorld(void* world) {
    if(remoteSelf.world==reinterpret_cast<uintptr_t>(world))remoteSelf={};
    for(unsigned side=0;side<2;++side){
        const auto* lease=bodyLeases.find(remotePulls[side].ticket);
        if(!lease||lease->world==reinterpret_cast<uintptr_t>(world))remotePulls[side].clear();
        remoteCandidates[side]={};
    }
}
