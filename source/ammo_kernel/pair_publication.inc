// SPDX-License-Identifier: GPL-3.0-or-later
// PRIVATE c214 pair permissions are observed at their real native producer.
// No contact-point flag is assumed to retain the default material CCD bit.
namespace ownedRegistry {extern std::atomic<uint64_t> token;}
namespace ownedPairPermission {
using PublicationObserver=void (*)(void*,void*,float,unsigned);
std::atomic<PublicationObserver> publicationObserver{nullptr};
struct Frame {void* bodies[2]{};void* joint=nullptr;bool active=false,continuous=false,trigger=false;};
thread_local Frame frame;
using Dispatch=void (*)(void*,void*,void*);Dispatch original=nullptr;void (*publicationComplete)(void*,void*,float)=nullptr;
std::atomic<uint64_t> counts[16]{};
constexpr unsigned capacity=512;
struct Pair {uintptr_t a=0,b=0;bool continuous=false,trigger=false;};
Pair pairs[capacity];unsigned used=0;uint64_t generation=0;SRWLOCK lock=SRWLOCK_INIT;
// Defined after the registry. This only filters value-key publication; actual
// source/body/root/child validation remains in every physics adapter scope.
bool eligiblePair(void*,void*);
void remember(const Frame& f){
    const auto token=ownedRegistry::token.load(std::memory_order_acquire);
    if(!token||!f.active||!f.bodies[0]||!f.bodies[1]||!eligiblePair(f.bodies[0],f.bodies[1]))return;
    const auto a=std::min(reinterpret_cast<uintptr_t>(f.bodies[0]),reinterpret_cast<uintptr_t>(f.bodies[1]));
    const auto b=std::max(reinterpret_cast<uintptr_t>(f.bodies[0]),reinterpret_cast<uintptr_t>(f.bodies[1]));
    AcquireSRWLockExclusive(&lock);
    if(generation!=token){used=0;generation=token;}
    unsigned i=0;while(i<used&&(pairs[i].a!=a||pairs[i].b!=b))++i;
    if(i<capacity){pairs[i]={a,b,f.continuous,f.trigger};if(i==used)++used;++counts[8];}
    else ++counts[9];
    ReleaseSRWLockExclusive(&lock);
}
bool permitted(void* body0,void* body1){
    const auto token=ownedRegistry::token.load(std::memory_order_acquire);
    if(!token||!body0||!body1)return false;
    const auto a=std::min(reinterpret_cast<uintptr_t>(body0),reinterpret_cast<uintptr_t>(body1));
    const auto b=std::max(reinterpret_cast<uintptr_t>(body0),reinterpret_cast<uintptr_t>(body1));
    bool found=false,result=false;AcquireSRWLockShared(&lock);
    if(generation==token)for(unsigned i=0;i<used;++i)if(pairs[i].a==a&&pairs[i].b==b){found=true;result=pairs[i].continuous&&!pairs[i].trigger;break;}
    ReleaseSRWLockShared(&lock);
    ++counts[found?10:11];return found&&result;
}
void dispatch(void* first,void* collector,void* proxy){
    const auto previous=frame;frame={};
    if(collector&&proxy){
        std::memcpy(frame.bodies,collector,16);std::memcpy(&frame.joint,static_cast<char*>(collector)+16,8);
        int ccd=0;uint32_t flags=0;std::memcpy(&ccd,static_cast<char*>(proxy)+0xa8,4);std::memcpy(&flags,static_cast<char*>(proxy)+0xd0,4);
        frame.active=true;frame.continuous=ccd==1;frame.trigger=(flags&1)!=0;++counts[0];if(frame.continuous)++counts[1];
        remember(frame);
    }
    float duration=0;if(proxy)std::memcpy(&duration,static_cast<char*>(proxy)+0xa0,4);
    original(first,collector,proxy);
    uint16_t originalCount=0;if(collector)std::memcpy(&originalCount,static_cast<char*>(collector)+0x28,2);
    if(publicationComplete)publicationComplete(collector,proxy,duration);
    if(auto observer=publicationObserver.load(std::memory_order_acquire))observer(collector,proxy,duration,originalCount);
    frame=previous;
}
bool install(unsigned char* base){
    const unsigned char bytes[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10};
    return !std::memcmp(base+0x3cd90,bytes,sizeof(bytes))&&
        MH_CreateHook(base+0x3cd90,reinterpret_cast<void*>(dispatch),reinterpret_cast<void**>(&original))==MH_OK&&MH_EnableHook(base+0x3cd90)==MH_OK;
}
}

