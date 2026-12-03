// The physics owner measures only pairs already penetrating when the pump grip
// ends. Solver workers read a frozen list for the duration of one Newton step.
namespace {
struct SlideLeafPair {
    unsigned part=0,handLeaf=0,gunLeaf=0;
    const void* handShape=nullptr;
    const void* gunShape=nullptr;
    const void* gunBody=nullptr;
};
struct SlideWithdrawal {
    unsigned side=2;
    uint64_t epoch=0,hand=0,revision=0,started=0;
    uintptr_t world=0;
    EntityIdentity gun{};
    const void* handBody=nullptr;
    std::vector<SlideLeafPair> overlaps;
    // Original finger primitives still intersecting the wooden fore-end as a
    // whole. Its convex decomposition boundaries are not new visible surfaces.
    std::vector<unsigned> woodFingers;
    uint64_t poseStep=0;
    unsigned nextFinger=0;
    float thumbEscapeAngle=0;
} slideWithdrawal;
SlideLeafPair slideAllowed[256];
std::atomic<unsigned> slidePublished{0};
const void* slideAllowedBodies[9]{};
unsigned slideAllowedBodyCount=0;
std::atomic<unsigned> slideSuppressed{0};

bool slideLeaves(void* shape,void* world,std::vector<const void*>& leaves,unsigned depth=0,const void* instance=nullptr){
    if(!shape||depth>3||field<void*>(shape,0x68)!=world)return false;
    const int type=field<int>(shape,0x1c);
    const auto* raw=instance?instance:field<void*>(shape,0x118);
    if(!raw)return false;
    if(type>=1&&type<=5){
        if(leaves.size()>=4096)return false;
        leaves.push_back(raw);return true;
    }
    if(type!=7)return false;
    const auto begin=field<uintptr_t>(shape,0x128),end=field<uintptr_t>(shape,0x130);
    if(!begin||end<=begin||(end-begin)%sizeof(void*)||(end-begin)/sizeof(void*)>4096)return false;
    static const auto info=procedure<void (*)(const void*,void*)>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionGetInfo");
    if(!info)return false;
    alignas(16) unsigned char metadata[512]{};info(raw,metadata);
    auto** children=field<void**>(metadata,88);
    const auto count=(end-begin)/sizeof(void*);
    if(field<int>(metadata,64)!=5||field<int>(metadata,80)!=static_cast<int>(count)||!children)return false;
    for(size_t i=0;i<count;++i)
        if(!children[i]||!slideLeaves(reinterpret_cast<void**>(begin)[i],world,leaves,depth+1,children[i]))return false;
    return true;
}
struct SlideContact { Vec3 point{},normal{}; bool touched=false; };
float slideDepth(void* world,const void* hand,const float* wrist,const void* metal,const float* gun,SlideContact* hit=nullptr){
    using Collide=int (*)(const void*,int,const void*,const float*,const void*,const float*,float*,float*,float*,int);
    static const auto collide=procedure<Collide>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionCollide");
    if(!collide)return -1.f;
    float points[96]{},normals[96]{},depths[32]{};
    const int n=collide(field<void*>(world,0x240),32,hand,wrist,metal,gun,points,normals,depths,0);
    if(n<0||n>=32)return -1.f;
    float maximum=0;
    if(hit&&n>0)*hit={{points[0],points[1],points[2]},{normals[0],normals[1],normals[2]},true};
    for(int i=0;i<n;++i){
        if(!std::isfinite(depths[i]))return -1.f;
        if(depths[i]>maximum){
            maximum=depths[i];
            if(hit)*hit={{points[3*i],points[3*i+1],points[3*i+2]},
                         {normals[3*i],normals[3*i+1],normals[3*i+2]},true};
        }
    }
    return maximum;
}
const WeaponAssembly* slideGun(void* world,const EntityIdentity& owner){
    for(const auto& gun:weaponAssemblies)
        if(gun.kind==1&&gun.world==world&&gun.identity==owner&&weaponAssemblyLive(gun))return &gun;
    return nullptr;
}
}

void beginSlideWithdrawal(unsigned side){
    slideWithdrawal={};
    const bool trace=weaponContactTrace246();
    if(trace)log("Pump withdrawal capture: side=%u depth=%u/%u bounds=%d",side,
        unsigned(physicsDepth),unsigned(destructionDepth),bounds!=nullptr);
    if(side>=2||physicsDepth||destructionDepth||!bounds)return;
    const auto& hold=gameplayHolds[side];
    void* world=reinterpret_cast<void*>(hold.world);
    const auto* lease=bodyLeases.find(hold.hand);
    if(!lease||lease->epoch!=hold.epoch||lease->world!=hold.world||!lease->warmed||
       !nativeHandWorldReady(hold.epoch,world)){
        if(trace)log("Pump withdrawal: lease rejected present=%d warm=%d",lease!=nullptr,lease&&lease->warmed);return;
    }
    const auto* gun=slideGun(world,hold.semantic.entityID);
    if(!gun){if(trace)log("Pump withdrawal: registered gun unavailable");return;}
    auto* wrapper=reinterpret_cast<void*>(lease->body);
    void* raw=field<void*>(wrapper,0x2b8);
    std::vector<const void*> fingers;
    if(!slideLeaves(field<void*>(wrapper,0x130),world,fingers)){
        if(privatePhysicalRoundSourceFrame())log("Pump withdrawal: hand shape enumeration rejected");return;
    }
    float wrist[16];getBodyMatrix(raw,wrist);
    SlideWithdrawal next;next.side=side;next.epoch=hold.epoch;next.world=hold.world;
    next.hand=lease->id;next.revision=lease->revision;next.handBody=raw;
    next.gun=gun->identity;next.started=GetTickCount64();
    const auto nativePose=[](const float* values){
        Matrix result;
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)result.m[r*4+c]=values[c*4+r];
        return result;
    };
    std::vector<SolidBounds> fingerBoxes;unsigned queries=0;
    for(const auto* shape:fingers)fingerBoxes.push_back(convexQueryBounds(support,shape,nativePose(wrist)));
    for(unsigned part=0;part<gun->count;++part){
        const auto& body=gun->bodies[part];
        std::vector<const void*> metal;
        if(!slideLeaves(body.shape,world,metal)){
            if(privatePhysicalRoundSourceFrame())log("Pump withdrawal: gun shape enumeration rejected part=%u",part);return;
        }
        float pose[16];getBodyMatrix(body.raw,pose);
        for(unsigned j=0;j<metal.size();++j){
            const auto wood=convexQueryBounds(support,metal[j],nativePose(pose));
            for(unsigned i=0;i<fingers.size();++i){
                const float gap=solidBoundsGap(fingerBoxes[i],wood);
                if(!std::isfinite(gap)||gap>.0001f)continue;
                ++queries;
                const float depth=slideDepth(world,fingers[i],wrist,metal[j],pose);
                if(depth<=0)continue;
                if(next.overlaps.size()>=256){if(trace)log("Pump withdrawal: initial leaf limit");return;}
                next.overlaps.push_back({part,i,j,fingers[i],metal[j],body.raw});
                if(part==3&&i>=5&&std::find(next.woodFingers.begin(),next.woodFingers.end(),i)==next.woodFingers.end())
                    next.woodFingers.push_back(i);
            }
        }
    }
    if(trace)log("Pump withdrawal initial overlap: side=%u leaves=%u queries=%u elapsedMs=%llu",side,
        unsigned(next.overlaps.size()),queries,(unsigned long long)(GetTickCount64()-next.started));
    if(!next.overlaps.empty()){
        auto& caught=gameplayHolds[1-side];
        if(caught.caughtShotgunHandle&&caught.epoch==hold.epoch&&caught.world==hold.world&&
           caught.semantic.entityID==hold.semantic.entityID&&!caught.releasePending){
            caught.withdrawnPumpHand=lease->id;caught.withdrawnPumpSince=GetTickCount64();
        }
        slideWithdrawal=std::move(next);
    }
}

void prepareSlideWithdrawal(void* world){
    auto& state=slideWithdrawal;
    if(state.side>1)return;
    const auto* lease=bodyLeases.find(bodyLeases.at(state.side));
    const auto& request=handRequests[state.side];
    if(reinterpret_cast<uintptr_t>(world)!=state.world||!lease||lease->id!=state.hand||
       lease->epoch!=state.epoch||lease->revision!=state.revision||
       !request.tracked||request.retainedSafe||gameplayHolds[state.side].body){state={};return;}
    // A world obstacle can delay departure arbitrarily. Expiring the captured
    // overlap by elapsed time restores solid contact inside the native grip
    // and traps the hand. Retain only these original pairs until geometry
    // clears or the validated hand/world/ownership binding above changes.
    if(!lease->warmed)return;
    auto* wrapper=reinterpret_cast<void*>(lease->body);
    const auto* gun=slideGun(world,state.gun);
    if(!gun||field<const void*>(wrapper,0x2b8)!=state.handBody){state={};return;}
    std::vector<const void*> fingers;
    if(!slideLeaves(field<void*>(wrapper,0x130),world,fingers)){state={};return;}
    std::vector<const void*> metal[9];
    float poses[9][16]{},wrist[16],trial[16];
    getBodyMatrix(const_cast<void*>(state.handBody),wrist);
    std::memcpy(trial,wrist,sizeof(trial));
    const auto delta=subtract(heldPosition(request.target),{wrist[12],wrist[13],wrist[14]});
    const float distance=heldLength(delta);
    if(!std::isfinite(distance)){state={};return;}
    const float fraction=distance>.003f?.003f/distance:1.f;
    trial[12]+=delta.x*fraction;trial[13]+=delta.y*fraction;trial[14]+=delta.z*fraction;
    // Rebuild current wood cells for original penetrating finger primitives.
    // Once a primitive clears every cell, retire it permanently. This does not
    // enroll another finger or permit inward motion: each published cell still
    // needs decreasing penetration or the original source-surface exit witness.
    if(!state.woodFingers.empty()){
        const auto& wood=gun->bodies[3];
        if(!slideLeaves(wood.shape,world,metal[3])){state={};return;}
        getBodyMatrix(wood.raw,poses[3]);
        Matrix woodPose,handPose;
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){
            woodPose.m[4*r+c]=poses[3][4*c+r];handPose.m[4*r+c]=wrist[4*c+r];
        }
        std::vector<SolidBounds> boxes;
        for(auto* cell:metal[3])boxes.push_back(convexQueryBounds(support,cell,woodPose));
        state.overlaps.erase(std::remove_if(state.overlaps.begin(),state.overlaps.end(),
            [](const SlideLeafPair& p){return p.part==3&&p.handLeaf>=5;}),state.overlaps.end());
        unsigned alive=0;
        for(unsigned finger:state.woodFingers){
            if(finger>=fingers.size()){state={};return;}
            const auto box=convexQueryBounds(support,fingers[finger],handPose);
            if(!box.valid){state={};return;}
            bool touching=false;
            for(unsigned cell=0;cell<metal[3].size();++cell){
                const float gap=solidBoundsGap(box,boxes[cell]);
                if(!std::isfinite(gap)){state={};return;}
                if(gap>.0001f)continue;
                const float depth=slideDepth(world,fingers[finger],wrist,metal[3][cell],poses[3]);
                if(depth<0){state={};return;}
                if(depth==0)continue;
                if(state.overlaps.size()>=256){state={};return;}
                state.overlaps.push_back({3,finger,cell,fingers[finger],metal[3][cell],wood.raw});
                touching=true;
            }
            if(touching)state.woodFingers[alive++]=finger;
        }
        state.woodFingers.resize(alive);
    }
    unsigned retained=0,allowed=0;
    for(auto pair:state.overlaps){
        const auto& body=gun->bodies[pair.part];auto& leaves=metal[pair.part];
        if(body.raw!=pair.gunBody)continue;
        if(leaves.empty()){
            if(!slideLeaves(body.shape,world,leaves)){state={};return;}
            getBodyMatrix(body.raw,poses[pair.part]);
        }
        if(pair.handLeaf>=fingers.size()||pair.gunLeaf>=leaves.size()||
           fingers[pair.handLeaf]!=pair.handShape||leaves[pair.gunLeaf]!=pair.gunShape)continue;
        const auto pose=poses[pair.part];
        SlideContact actual;
        const float depth=slideDepth(world,pair.handShape,wrist,pair.gunShape,pose,&actual);
        if(depth<=0)continue;
        // During stock transfer the receiver and wood move under load. A
        // previous minimum penetration belongs to a different gun pose.
        // Judge the requested movement from the *current* live overlap.
        // A separating leaf is retired above; it can never re-enter here.
        state.overlaps[retained++]=pair;
        if(distance<.0002f)continue;
        const float ahead=slideDepth(world,pair.handShape,trial,pair.gunShape,pose);
        bool outward=ahead>=0&&ahead<depth-.00001f;
        if(!outward&&ahead>=0&&pair.part==3&&pair.handLeaf>=5){
            Matrix wood;
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)wood.m[4*r+c]=pose[4*c+r];
            if(rigidMatrix(wood)){
                const auto local=inverseRigid(wood);
                outward=pumpNearSideExit(transform(local,actual.point),rotateVector(local,delta),distance*fraction);
                if(!outward&&privatePhysicalRoundSourceFrame()){
                    static unsigned rejected=0;
                    if(rejected++<24){
                        const auto p=transform(local,actual.point),d=rotateVector(local,delta);
                        log("Pump exit ray translation: leaf=%u wood=%u point=(%.9g,%.9g,%.9g) direction=(%.9g,%.9g,%.9g) travel=%.9g before=%.9g after=%.9g",pair.handLeaf,pair.gunLeaf,p.x,p.y,p.z,d.x,d.y,d.z,distance*fraction,depth,ahead);
                    }
                }
                if(outward&&privatePhysicalRoundSourceFrame()){
                    static unsigned reports=0;
                    if(reports++<16)log("Pump source surface exit: leaf=%u wood=%u previous=%g trial=%g",pair.handLeaf,pair.gunLeaf,depth,ahead);
                }
            }
        }
        if(outward)slideAllowed[allowed++]=pair;
    }
    state.overlaps.resize(retained);
    if(privatePhysicalRoundSourceFrame()&&(allowed||!retained)){
        static unsigned reports=0;
        if(reports++<30)log("Pump withdrawal step: retained=%u separating=%u distance=%g",retained,allowed,distance);
    }
    if(!retained)state={};
    slideAllowedBodyCount=0;
    for(unsigned i=0;i<allowed;++i){
        const auto* body=slideAllowed[i].gunBody;
        if(std::find(slideAllowedBodies,slideAllowedBodies+slideAllowedBodyCount,body)==slideAllowedBodies+slideAllowedBodyCount)
            slideAllowedBodies[slideAllowedBodyCount++]=body;
    }
    // Most leaf pairs belong to other parts of the hand. Keep solver lookups
    // bounded even with dense authored finger shapes and a compound receiver.
    std::sort(slideAllowed,slideAllowed+allowed,[](const SlideLeafPair& a,const SlideLeafPair& b){
        return reinterpret_cast<uintptr_t>(a.handShape)<reinterpret_cast<uintptr_t>(b.handShape);
    });
    slidePublished.store(allowed,std::memory_order_release);
}
void endSlideWithdrawalStep(){
    const auto count=slidePublished.exchange(0,std::memory_order_acq_rel);
    if(!count||!weaponContactTrace246())return;
    const auto ignored=slideSuppressed.exchange(0);
    static unsigned reports=0;
    if(reports++<40)log("Pump withdrawal solver: permitted=%u ignored=%u",count,ignored);
}
bool slideWithdrawalRoot(const void* pair){
    if(!pair||!slidePublished.load(std::memory_order_acquire))return false;
    const void* bodies[2];std::memcpy(bodies,pair,sizeof(bodies));
    if(bodies[1]==slideWithdrawal.handBody)std::swap(bodies[0],bodies[1]);
    if(bodies[0]!=slideWithdrawal.handBody)return false;
    return std::find(slideAllowedBodies,slideAllowedBodies+slideAllowedBodyCount,bodies[1])!=slideAllowedBodies+slideAllowedBodyCount;
}
bool separatingSlideLeaf(const void* a,const void* b,const void* sa,const void* sb){
    const unsigned n=slidePublished.load(std::memory_order_acquire);
    if(!n)return false;
    if(b==slideWithdrawal.handBody){std::swap(a,b);std::swap(sa,sb);}
    if(a!=slideWithdrawal.handBody)return false;
    const auto* first=std::lower_bound(slideAllowed,slideAllowed+n,reinterpret_cast<uintptr_t>(sa),
        [](const SlideLeafPair& p,uintptr_t shape){return reinterpret_cast<uintptr_t>(p.handShape)<shape;});
    for(auto* p=first;p!=slideAllowed+n&&p->handShape==sa;++p){
        if(p->gunBody==b&&p->gunShape==sb){
            if(weaponContactTrace246())++slideSuppressed;
            return true;
        }
    }
    return false;
}
