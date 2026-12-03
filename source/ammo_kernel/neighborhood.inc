// SPDX-License-Identifier: GPL-3.0-or-later
// PRIVATE c214 experiment: ephemeral native zero-row contact graph edges.
// No invented manifold, velocity, impulse, mass, shape, or update-rate changes.
namespace ownedNeighborhood {
using namespace bvr::convex;
std::atomic<unsigned> mode{0};std::atomic<uint64_t> counts[24]{};
constexpr double band=.0078125;
template<class T>T read(const void* p,unsigned at){T v{};std::memcpy(&v,static_cast<const char*>(p)+at,sizeof(v));return v;}
template<class T>void write(void* p,unsigned at,T v){std::memcpy(static_cast<char*>(p)+at,&v,sizeof(v));}
struct Pair {uintptr_t a{},b{},material{};uint64_t token{};bool nearby{},positive{};};
struct Lease {uintptr_t joint{};uint64_t token{};};
Pair pairs[128]{};Lease leases[128]{};SRWLOCK lock=SRWLOCK_INIT;
thread_local void* rootPair=nullptr;
using Dynamics=void (*)(void*,void*,int,float);Dynamics originalDynamics=nullptr;
using Process=void (*)(void*,void*,float,int);Process originalProcess=nullptr;
using Delete=void* (*)(void*,unsigned);Delete originalDelete=nullptr;
struct RootScope {void* previous;explicit RootScope(void* p):previous(rootPair){rootPair=p;}~RootScope(){rootPair=previous;}};
Pair* entry(uintptr_t a,uintptr_t b,uint64_t token){
    if(a>b)std::swap(a,b);Pair* vacant=nullptr;
    for(auto& p:pairs){if(p.token==token&&p.a==a&&p.b==b)return &p;if(p.token!=token&&!vacant)vacant=&p;}
    if(!vacant){++counts[10];return nullptr;}*vacant={a,b,0,token,false,false};return vacant;
}
void result(void* pair,int value){
    if(!mode.load()||!pair)return;const auto token=ownedRegistry::token.load();if(!token)return;
    AcquireSRWLockExclusive(&lock);
    if(auto* p=entry(read<uintptr_t>(pair,0),read<uintptr_t>(pair,8),token)){
        p->positive|=value>0;p->material=read<uintptr_t>(pair,0x18);
    }
    ReleaseSRWLockExclusive(&lock);
}
bool owners(const CcdInput& input,bool =true){
    if(!input.valid||!observedPairAdmitted||!rootPair)return false;
    ownedRegistry::Registry::Read leases(ownedRegistry::registry,ownedRegistry::token.load());if(!leases)return false;
    // Published before Newton hooks are enabled. Both exports are immutable for
    // the lifetime of this verified module, including on collision workers.
    const auto shape=ownedRegistry::bindings319.shape;
    const auto ccd=ownedRegistry::bindings319.ccd;
    void* bodies[]{read<void*>(input.scratch.context,0x2888),read<void*>(input.scratch.context,0x2880)};
    void* children[]{read<void*>(input.scratch.context,0x2898),read<void*>(input.scratch.context,0x2890)};
    if(!bodies[0]||!bodies[1]||bodies[0]==bodies[1])return false;
    const auto a=read<void*>(rootPair,0),b=read<void*>(rootPair,8);
    if(!((a==bodies[0]&&b==bodies[1])||(a==bodies[1]&&b==bodies[0])))return false;
    for(unsigned side=0;side<2;++side){
        const auto* lease=leases.child(reinterpret_cast<uintptr_t>(bodies[side]),reinterpret_cast<uintptr_t>(shape(bodies[side])),reinterpret_cast<uintptr_t>(children[side]));
        if(!lease||lease->world.native!=reinterpret_cast<uintptr_t>(scopeWorld)||ccd(bodies[side])!=1)return false;
    }
    return ownedPairPermission::permitted(bodies[0],bodies[1]);
}
unsigned proximity(CcdInput& input,unsigned original,unsigned,unsigned capacity){
    if(!mode.load()||original||!capacity||capacity>128)return 0;++counts[0];if(!owners(input))return 0;++counts[1];ownedQueryObserver::FP fp;
    const auto sa=[&](Vec n){return input.reference.support(n);};const auto sb=[&](Vec n){return input.floating.support(n);};
    const auto d=movingDistance(input.a,sa,input.b,sb,0,{1e-7,1e-10,64});
    if(d.state!=DistanceState::Separated||d.upper>=band||d.lower<0)return 0;++counts[2];
    AcquireSRWLockExclusive(&lock);
    if(auto* p=entry(read<uintptr_t>(rootPair,0),read<uintptr_t>(rootPair,8),ownedRegistry::token.load()))p->nearby=true;
    ReleaseSRWLockExclusive(&lock);return 0;
}
void relinquish(uintptr_t joint,unsigned counter){
    if(!mode.load()||!joint)return;
    AcquireSRWLockExclusive(&lock);for(auto& l:leases)if(l.joint==joint){l={};++counts[counter];break;}ReleaseSRWLockExclusive(&lock);
}
void process(void* world,void* pair,float dt,int thread){
    if(pair&&read<int16_t>(pair,0x28)>0)relinquish(read<uintptr_t>(pair,0x10),8);
    originalProcess(world,pair,dt,thread);
}
void* destroy(void* joint,unsigned flags){relinquish(reinterpret_cast<uintptr_t>(joint),12);return originalDelete(joint,flags);}
void coordinate(void* world){
    const auto selected=mode.load();const auto token=ownedRegistry::token.load();if(!selected||!token||!ownedRegistry::world(world))return;
    // Keep only relevant fresh bodies. The private harness's 256-body world
    // cap is not a game-world limit. Native count bounds enumeration, while
    // this fixed array is bounded by the 128 current candidate pairs.
    uintptr_t wanted[256]{};unsigned wantedCount=0;
    for(const auto& p:pairs)if(p.token==token&&p.nearby&&!p.positive&&p.material){
        for(auto key:{p.a,p.b}){
            bool exists=false;for(unsigned i=0;i<wantedCount;++i)exists|=wanted[i]==key;
            if(!exists){if(wantedCount==256){++counts[10];return;}wanted[wantedCount++]=key;}
        }
    }
    if(!wantedCount)return;
    ownedQueryObserver::FP fp;const auto module=GetModuleHandleW(L"Newton.dll");const auto base=reinterpret_cast<uintptr_t>(module);
    using Get=void* (*)(const void*);using Next=void* (*)(const void*,const void*);using Int=int (*)(const void*);
    const auto first=symbol<Get>(module,"NewtonWorldGetFirstBody"),shape=symbol<Get>(module,"NewtonBodyGetCollision");const auto next=symbol<Next>(module,"NewtonWorldGetNextBody");
    const auto firstJoint=symbol<Get>(module,"NewtonBodyGetFirstContactJoint");const auto nextJoint=symbol<Next>(module,"NewtonBodyGetNextContactJoint");
    const auto sleep=symbol<Int>(module,"NewtonBodyGetSleepState"),ccd=symbol<Int>(module,"NewtonBodyGetContinuousCollisionMode");
    const auto worldLock=symbol<void (*)(const void*)>(module,"NewtonWorldCriticalSectionLock"),worldUnlock=symbol<void (*)(const void*)>(module,"NewtonWorldCriticalSectionUnlock");
    if(!first||!next||!shape||!firstJoint||!nextJoint||!sleep||!ccd||!worldLock||!worldUnlock){++counts[11];return;}
    const auto bodyCount=symbol<Int>(module,"NewtonWorldGetBodyCount");
    const int nativeCount=bodyCount?bodyCount(world):-1;
    if(nativeCount<0||nativeCount>1000000){++counts[11];return;}
    void* live[256]{};unsigned n=0,examined=0;
    for(auto* b=first(world);b;b=next(world,b)){
        if(++examined>unsigned(nativeCount)+1){++counts[10];return;}
        bool relevant=false;for(unsigned i=0;i<wantedCount;++i)relevant|=reinterpret_cast<uintptr_t>(b)==wanted[i];
        if(relevant)live[n++]=b;
    }
    ownedRegistry::Registry::Read ownership(ownedRegistry::registry,token);if(!ownership)return;
    for(auto& p:pairs){
        if(p.token!=token||!p.nearby||p.positive||!p.material)continue;
        void* a=nullptr;void* b=nullptr;for(unsigned i=0;i<n;++i){if(reinterpret_cast<uintptr_t>(live[i])==p.a)a=live[i];if(reinterpret_cast<uintptr_t>(live[i])==p.b)b=live[i];}
        if(!a||!b||sleep(a)||sleep(b)||ccd(a)!=1||ccd(b)!=1||!ownedPairPermission::permitted(a,b))continue;
        const auto* la=ownership.body(p.a,reinterpret_cast<uintptr_t>(shape(a)));const auto* lb=ownership.body(p.b,reinterpret_cast<uintptr_t>(shape(b)));
        if(!la||!lb||la->world.native!=reinterpret_cast<uintptr_t>(world)||lb->world.native!=reinterpret_cast<uintptr_t>(world))continue;
        bool existing=false;unsigned j=0;for(auto* c=firstJoint(a);c;c=nextJoint(a,c)){
            if(++j>256){++counts[10];existing=true;break;}
            if((read<void*>(c,0x10)==a&&read<void*>(c,0x18)==b)||(read<void*>(c,0x10)==b&&read<void*>(c,0x18)==a)){existing=true;break;}
        }
        if(existing)continue;++counts[3];if(selected!=2||independentCcdMode!=2){++counts[6];continue;}
        Lease* slot=nullptr;for(auto& l:leases)if(!l.joint){slot=&l;break;}if(!slot){++counts[10];continue;}
        // All broadphase workers have joined. Follow 3b850/1dc70's exact factory
        // and world user-lock contract. Native constructor registers world list.
        worldLock(world);auto* memory=reinterpret_cast<void* (*)(void*,int)>(base+0x96f0)(read<void*>(world,0x2130),0xd0);
        if(!memory){worldUnlock(world);++counts[11];continue;}
        auto* joint=reinterpret_cast<void* (*)(void*,void*)>(base+0x6d980)(memory,world);
        reinterpret_cast<void (*)(void*,void*,void*,void*)>(base+0x6d3f0)(world,joint,a,b);
        write(joint,0xc0,p.material);write(joint,0xc8,read<uint32_t>(world,0x1a84));write(joint,0x3c,read<uint32_t>(joint,0x3c)&0xffc0ffffu);
        std::memcpy(static_cast<char*>(joint)+0x70,static_cast<char*>(a)+0x30,16);std::memcpy(static_cast<char*>(joint)+0x80,static_cast<char*>(b)+0x30,16);
        std::memcpy(static_cast<char*>(joint)+0x90,static_cast<char*>(a)+0xc0,16);std::memcpy(static_cast<char*>(joint)+0xa0,static_cast<char*>(b)+0xc0,16);
        *slot={reinterpret_cast<uintptr_t>(joint),token};worldUnlock(world);++counts[7];
    }
}
void cleanup(void* world){
    if(mode.load()!=2)return;
    bool pending=false;for(const auto& l:leases)pending|=l.joint!=0;if(!pending)return;
    // Only fresh current joint enumerators establish validity. Positive native
    // 3b850 processing already transferred ownership before callbacks execute.
    const auto module=GetModuleHandleW(L"Newton.dll");using Get=void* (*)(const void*);using Next=void* (*)(const void*,const void*);
    const auto first=symbol<Get>(module,"NewtonWorldGetFirstBody");const auto next=symbol<Next>(module,"NewtonWorldGetNextBody");
    const auto fj=symbol<Get>(module,"NewtonBodyGetFirstContactJoint");const auto nj=symbol<Next>(module,"NewtonBodyGetNextContactJoint");const auto del=symbol<void (*)(const void*,const void*)>(module,"NewtonDestroyJoint");
    const auto count=symbol<int (*)(const void*)>(module,"NewtonWorldGetBodyCount");
    const int nativeCount=count?count(world):-1;
    if(!first||!next||!fj||!nj||!del||nativeCount<0||nativeCount>1000000){++counts[11];return;}
    unsigned bodies=0;for(auto* body=first(world);body;body=next(world,body)){
        if(++bodies>unsigned(nativeCount)+1){++counts[10];return;}unsigned joints=0;
        for(auto* joint=fj(body);joint;joint=nj(body,joint)){
            if(++joints>256){++counts[10];return;}
            bool retire=false;AcquireSRWLockExclusive(&lock);
            for(auto& l:leases)if(l.token==ownedRegistry::token.load()&&l.joint==reinterpret_cast<uintptr_t>(joint)){
                if(read<int>(joint,0x48)==0&&(read<uint32_t>(joint,0x3c)&0x3f0000)==0)retire=true;
                else ++counts[9];l={};break;
            }
            ReleaseSRWLockExclusive(&lock);
            // b074 is true: public API queues one deletion. 18f30 has no contact
            // purge after dynamics; 9170 drains joint deletions before bodies.
            if(retire){del(world,joint);++counts[4];}
        }
    }
}
void dynamics(void* context,void* world,int architecture,float dt){coordinate(world);originalDynamics(context,world,architecture,dt);cleanup(world);}
bool install(unsigned char* base){
    const unsigned char dyn[]{0x48,0x89,0x5c,0x24,0x10,0x44,0x89,0x44,0x24,0x18,0x55};
    if(std::memcmp(base+0x22ac0,dyn,sizeof(dyn)))return false;
    return MH_CreateHook(base+0x22ac0,reinterpret_cast<void*>(dynamics),reinterpret_cast<void**>(&originalDynamics))==MH_OK&&
        MH_CreateHook(base+0x3b850,reinterpret_cast<void*>(process),reinterpret_cast<void**>(&originalProcess))==MH_OK&&
        MH_CreateHook(base+0x6daf0,reinterpret_cast<void*>(destroy),reinterpret_cast<void**>(&originalDelete))==MH_OK&&
        MH_EnableHook(base+0x22ac0)==MH_OK&&MH_EnableHook(base+0x3b850)==MH_OK&&MH_EnableHook(base+0x6daf0)==MH_OK;
}
}


