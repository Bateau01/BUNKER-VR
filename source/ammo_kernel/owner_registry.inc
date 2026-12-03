// SPDX-License-Identifier: GPL-3.0-or-later
// Exact-c214 immutable current-update scopes. Publication is owner-adapter only.
// No synthetic identities, source construction or resource permission are minted here.
namespace ownedRegistry {
using Registry=bvr::ammo::Leases<128>;
Registry registry;
std::atomic<uint64_t> token{0},counts[16]{};
std::atomic<uint64_t> sourceScopes[128][4]{};
struct World {void* raw{};bvr::ammo::WorldKey key{};unsigned active{};};
// Only registerWorld grows this table, on its owner thread with no update,
// island/integration work or collision query active. Worker views stay fixed.
std::vector<World> worlds;
DWORD ownerThread=0;
struct Metadata {bvr::ammo::Handle handle{};bvr::ammo::Lease proof{};double bounds[2][3]{};int platform=-1;} metadata[128];
using Get=void* (*)(const void*);using Step=void (*)(void*,float);
// Immutable exported bindings for the hash-verified Newton module. Configure
// before any hook is enabled; update token publication makes them visible to
// workers. No engine object or query result is cached here.
struct Bindings319 {uintptr_t base=0;Get shape=nullptr,first=nullptr,second=nullptr;
    int (*ccd)(const void*)=nullptr;} bindings319;
bool configureBindings319(HMODULE module){
    Bindings319 next{reinterpret_cast<uintptr_t>(module),
        symbol<Get>(module,"NewtonBodyGetCollision"),symbol<Get>(module,"NewtonJointGetBody0"),
        symbol<Get>(module,"NewtonJointGetBody1"),symbol<int (*)(const void*)>(module,"NewtonBodyGetContinuousCollisionMode")};
    if(!next.base||!next.shape||!next.first||!next.second||!next.ccd)return false;
    bindings319=next;return true;
}
Step originalStep=nullptr;
thread_local unsigned depth=0;
struct Values {
    void* body=precisionBody;void* world=scopeWorld;void* leaves[16]{};
    unsigned count=scopeLeafCount;double bounds[2][3]{};
    bool valid=ownedBoundsValid,admitted=observedPairAdmitted;int platform=scopePlatform;
    Values(){std::memcpy(leaves,scopeLeaves,sizeof(leaves));std::memcpy(bounds,ownedBounds,sizeof(bounds));}
    void restore()const{
        precisionBody=body;scopeWorld=world;scopeLeafCount=count;ownedBoundsValid=valid;
        observedPairAdmitted=admitted;scopePlatform=platform;
        std::memcpy(scopeLeaves,leaves,sizeof(leaves));std::memcpy(ownedBounds,bounds,sizeof(bounds));
    }
};
void clear(){precisionBody=scopeWorld=nullptr;scopeLeafCount=0;ownedBoundsValid=false;
    observedPairAdmitted=false;scopePlatform=-1;std::memset(scopeLeaves,0,sizeof(scopeLeaves));}
World* world(void* raw){for(auto& w:worlds)if(w.raw==raw)return &w;return nullptr;}
Metadata* meta(const bvr::ammo::Lease& x){
    for(auto& m:metadata){const auto& h=m.handle;
        if(h&&h.world==x.world&&h.owner==x.owner&&h.body==x.body&&h.rawBody==x.rawBody&&h.root==x.root)return &m;
    }return nullptr;
}
}
namespace ownedRegistry {

}
namespace ownedPairPermission {
bool eligiblePair(void* a,void* b){
    ownedRegistry::Registry::Read read(ownedRegistry::registry,ownedRegistry::token.load(std::memory_order_acquire));
    if(!read)return false;
    for(const auto& m:ownedRegistry::metadata){
        const auto& h=m.handle;
        if(h&&(h.rawBody==reinterpret_cast<uintptr_t>(a)||h.rawBody==reinterpret_cast<uintptr_t>(b))&&read.body(h.rawBody,h.root))return true;
    }
    return false;
}
}
namespace ownedRegistry {

enum class Kind {Pair,Joint,Body,Parent};

// A compound traversal cannot change the immutable registry update view.
// Prove absence once for its exact two bodies, retaining a reader until the
// traversal returns. This is a negative proof only: registered pairs keep all
// original per-leaf admission checks. Never reuse it in another root/update.
class NegativeCompound320;
thread_local NegativeCompound320* negativeCompound320=nullptr;
class NegativeCompound320 {
    NegativeCompound320* previous=negativeCompound320;
    std::optional<Registry::Read> view;
    const void* bodies[2]{};
    uint64_t serial=0,calls=0;
    bool negative=false;
public:
    explicit NegativeCompound320(const void* pair){
        negativeCompound320=nullptr;
        if(previous||!gunLeaf309::current||!pair||!bindings319.shape)return;
        serial=token.load(std::memory_order_acquire);
        if(serial){
            view.emplace(registry,serial);
            if(!*view)return;
        }
        bodies[0]=ownedQueryObserver::read<const void*>(pair,0);
        bodies[1]=ownedQueryObserver::read<const void*>(pair,8);
        if(!bodies[0]||!bodies[1]||bodies[0]==bodies[1])return;
        if(serial)for(const auto* body:bodies)
            if(view->body(reinterpret_cast<uintptr_t>(body),reinterpret_cast<uintptr_t>(bindings319.shape(body))))return;
        negative=true;negativeCompound320=this;++activePairQueries;
    }
    bool matches(const void* proxy)const{
        if(!negative||!proxy||observedPairDepth||token.load(std::memory_order_acquire)!=serial)return false;
        const auto* a=ownedQueryObserver::read<const void*>(proxy,0);
        const auto* b=ownedQueryObserver::read<const void*>(proxy,8);
        return (a==bodies[0]&&b==bodies[1])||(a==bodies[1]&&b==bodies[0]);
    }
    bool admit(const void* proxy){
        // Outside a published ammunition update, observePairQuery already
        // delegates directly. Only reuse the geometric bounds in that case.
        if(!serial||!matches(proxy))return false;
        ++calls;return true;
    }
    ~NegativeCompound320(){
        if(negative){
            // Preserve the old unsupported-pair diagnostic totals without
            // contending on shared counters at every native child pair.
            if(calls){scopeCounters[1]+=calls;scopeCounters[14]+=calls;counts[4]+=calls;bvr::reportGunNegative320(calls);}
            --activePairQueries;
        }
        negativeCompound320=previous;
    }
};

struct NegativeLeaf320 {
    Values previous;
    NegativeLeaf320(){clear();++depth;observedPairDepth=1;}
    ~NegativeLeaf320(){observedPairDepth=0;--depth;previous.restore();}
};

bool fallbackPermission(Kind kind,void* input,void* body){
    const auto ccd=bindings319.ccd;
    if(!body||!ccd||ccd(body)!=1){++ownedPairPermission::counts[2];return false;}
    if(kind==Kind::Pair){
        int continuous=0;uint32_t flags=1;std::memcpy(&continuous,static_cast<char*>(input)+0xa8,4);std::memcpy(&flags,static_cast<char*>(input)+0xd0,4);
        if(continuous==1&&!(flags&1))return true;
        ++ownedPairPermission::counts[3];return false;
    }
    const auto& f=ownedPairPermission::frame;
    if(kind==Kind::Parent){
        if(f.active&&f.continuous&&!f.trigger&&(body==f.bodies[0]||body==f.bodies[1]))return true;
        ++ownedPairPermission::counts[4];return false;
    }
    if(kind==Kind::Joint){
        if(f.active&&f.joint==input){if(f.continuous&&!f.trigger)return true;++ownedPairPermission::counts[5];return false;}
        const auto first=bindings319.first,second=bindings319.second;
        return first&&second&&ownedPairPermission::permitted(first(input),second(input));
    }
    return false;
}

class Scope {
    Values previous;
    Registry::Read read;
public:
    Scope(Kind kind,void* input,unsigned count=0,uintptr_t caller=0):read(registry,token.load(std::memory_order_acquire)){
        ++depth;
        // Parent aggregation inside an already admitted query retains that
        // query identity; early packed body tags are explicitly NOT examined.
        if(kind==Kind::Parent&&observedPairAdmitted)return;
        clear();if(!read)return;
        const auto shape=bindings319.shape;
        if(!input||!shape)return;
        void* body=nullptr;void* child=nullptr;
        if(kind==Kind::Pair){
            std::memcpy(&body,static_cast<char*>(input)+8,8);
            std::memcpy(&child,static_cast<char*>(input)+0x18,8);
        }else if(kind==Kind::Joint){
            const auto first=bindings319.first;if(first)body=first(input);
        }else if(kind==Kind::Body)body=input;
        else{
            // Verified parent3ce1c is AFTER native body/child assignment. Other
            // callers keep the original path without inspecting packed tags.
            if(caller!=bindings319.base+0x3ce1c||!count||count>128)return;
            std::memcpy(&body,static_cast<char*>(input)+32,8);
            std::memcpy(&child,static_cast<char*>(input)+48,8);
        }
        if(ownedRoleMode.load()==2&&kind!=Kind::Body){
            void* alternate=nullptr;void* alternateChild=nullptr;
            if(kind==Kind::Pair){std::memcpy(&alternate,input,8);std::memcpy(&alternateChild,static_cast<char*>(input)+0x10,8);}
            else if(kind==Kind::Joint){const auto second=bindings319.second;if(second)alternate=second(input);}
            else if(kind==Kind::Parent){std::memcpy(&alternate,static_cast<char*>(input)+40,8);std::memcpy(&alternateChild,static_cast<char*>(input)+56,8);}
            const auto* primary=body?read.body(reinterpret_cast<uintptr_t>(body),reinterpret_cast<uintptr_t>(shape(body))):nullptr;
            if((!primary||(child&&!primary->hasChild(reinterpret_cast<uintptr_t>(child))))&&alternate){
                const auto* other=read.body(reinterpret_cast<uintptr_t>(alternate),reinterpret_cast<uintptr_t>(shape(alternate)));
                if(other&&(!alternateChild||other->hasChild(reinterpret_cast<uintptr_t>(alternateChild)))&&fallbackPermission(kind,input,alternate)){body=alternate;child=alternateChild;}
            }
        }
        if(!body)return;
        const auto* lease=read.body(reinterpret_cast<uintptr_t>(body),reinterpret_cast<uintptr_t>(shape(body)));
        if(!lease||(child&&!lease->hasChild(reinterpret_cast<uintptr_t>(child)))){++counts[4];return;}
        if(kind==Kind::Parent)for(unsigned i=0;i<count;++i){
            void* owner=nullptr;void* leaf=nullptr;
            std::memcpy(&owner,static_cast<char*>(input)+i*80+32,8);
            std::memcpy(&leaf,static_cast<char*>(input)+i*80+48,8);
            if(ownedRoleMode.load()==2&&owner!=body){
                std::memcpy(&owner,static_cast<char*>(input)+i*80+40,8);
                std::memcpy(&leaf,static_cast<char*>(input)+i*80+56,8);
            }
            if(owner!=body||!lease->hasChild(reinterpret_cast<uintptr_t>(leaf))){++counts[4];return;}
        }
        const auto* m=meta(*lease);if(!m||m->platform!=1){++counts[5];return;}
        precisionBody=body;scopeWorld=reinterpret_cast<void*>(lease->world.native);
        scopeLeafCount=lease->childCount;scopePlatform=m->platform;ownedBoundsValid=true;
        for(unsigned i=0;i<scopeLeafCount;++i)scopeLeaves[i]=reinterpret_cast<void*>(lease->children[i]);
        std::memcpy(ownedBounds,m->bounds,sizeof(ownedBounds));++counts[6+unsigned(kind)];
        ++sourceScopes[unsigned(m-metadata)][unsigned(kind)];
    }
    ~Scope(){previous.restore();--depth;}
};
void step(void* raw,float dt){
    ++counts[0];const auto fp=_mm_getcsr();auto* w=world(raw);
    if(!w||!w->active||ownerThread!=GetCurrentThreadId()||token.load(std::memory_order_acquire)){++counts[1];originalStep(raw,dt);return;}
    const auto serial=registry.beginUpdate(w->key,dt);
    if(!serial){++counts[1];_mm_setcsr(fp);originalStep(raw,dt);return;}
    if(nativeConstraints&&!constraints.beginUpdate())++counts[2];
    token.store(serial,std::memory_order_release);_mm_setcsr(fp);originalStep(raw,dt);
    const auto after=_mm_getcsr();token.store(0,std::memory_order_release);
    if(!registry.endUpdate(serial))++counts[3];_mm_setcsr(after);
}
bool install(unsigned char* base){
    const unsigned char bytes[]{0xf3,0x0f,0x11,0x4c,0x24,0x10,0x55,0x56,0x57};
    return !std::memcmp(base+0x18f30,bytes,sizeof(bytes))&&
        MH_CreateHook(base+0x18f30,reinterpret_cast<void*>(step),reinterpret_cast<void**>(&originalStep))==MH_OK&&
        MH_EnableHook(base+0x18f30)==MH_OK;
}
}





