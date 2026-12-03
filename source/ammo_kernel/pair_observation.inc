// SPDX-License-Identifier: GPL-3.0-or-later
// Explicit private capture only. No engine pointers survive as references.
namespace pairObservation {
using Row=bvr::ammo::kernel::PairObservation;
struct Slot {Row value{};std::atomic<uint64_t> ready{0};std::atomic<bool> writing{false};};
Slot rows[256]{};
std::atomic<bool> active{false};
std::atomic<uint64_t> used{0};
std::atomic<uint64_t> dropped{0};
bvr::ammo::WorldKey key{};
using Shape=void* (*)(const void*);
using Motion=void (*)(const void*,float*);
Shape shape=nullptr;Motion velocity=nullptr,omega=nullptr;

void collect(void* collector,void* proxy,float duration,unsigned originalCount)
{
    if(!active.load(std::memory_order_acquire)||!collector||!proxy)return;
    const auto token=ownedRegistry::token.load(std::memory_order_acquire);
    ownedRegistry::Registry::Read leases(ownedRegistry::registry,token);
    if(!leases)return;
    void* bodies[2]{};std::memcpy(bodies,collector,sizeof(bodies));
    if(!bodies[0]||!bodies[1])return;
    const bvr::ammo::Lease* source=nullptr;unsigned side=0;
    for(unsigned i=0;i<2;++i){
        const auto* candidate=leases.body(reinterpret_cast<uintptr_t>(bodies[i]),reinterpret_cast<uintptr_t>(shape(bodies[i])));
        if(candidate&&candidate->eligible()&&candidate->world==key){source=candidate;side=i;break;}
    }
    if(!source)return;
    Row row{};row.sequence=used.fetch_add(1,std::memory_order_relaxed);row.update=token;
    row.profile=source->profile;row.ownedSide=side;row.originalCount=originalCount;row.duration=duration;
    row.bodies[0]=reinterpret_cast<uintptr_t>(bodies[0]);row.bodies[1]=reinterpret_cast<uintptr_t>(bodies[1]);
    row.continuous=ownedPairPermission::frame.continuous;row.trigger=ownedPairPermission::frame.trigger;
    uint16_t count=0;std::memcpy(&count,static_cast<char*>(collector)+0x28,2);row.finalCount=count;
    for(unsigned i=0;i<2;++i){
        // Native current-call bodies; matrix layout and inverse mass are
        // independently verified for c214. These are not HPL wrapper reads.
        std::memcpy(row.position[i],static_cast<char*>(bodies[i])+0x30,12);
        std::memcpy(&row.inverseMass[i],static_cast<char*>(bodies[i])+0x16c,4);
        float v[4]{},w[4]{};velocity(bodies[i],v);omega(bodies[i],w);
        std::memcpy(row.velocity[i],v,12);std::memcpy(row.omega[i],w,12);
    }
    const unsigned char* points=nullptr;std::memcpy(&points,static_cast<char*>(collector)+0x20,8);
    row.copied=points?std::min<unsigned>(count,16):0;
    for(unsigned i=0;i<row.copied;++i){const auto* point=points+i*80;
        std::memcpy(row.points[i].position,point,12);std::memcpy(row.points[i].normal,point+0x10,12);
        std::memcpy(&row.points[i].depth,point+0x48,4);std::memcpy(row.points[i].children,point+0x30,16);
    }
    auto& slot=rows[row.sequence%256];
    if(slot.writing.exchange(true,std::memory_order_acquire)){++dropped;return;}
    if(slot.ready.load(std::memory_order_relaxed)>row.sequence+1){++dropped;slot.writing.store(false,std::memory_order_release);return;}
    slot.ready.store(0,std::memory_order_relaxed);
    slot.value=row;slot.ready.store(row.sequence+1,std::memory_order_release);
    slot.writing.store(false,std::memory_order_release);
}
}
