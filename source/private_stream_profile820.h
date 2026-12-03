// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bunker_native_addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <atomic>
#include <cstdint>
#include <cstring>
namespace bvr::stream820 {
using Upload=void(*)(void*,float);
using Destroy=void(*)(void*);
inline Upload originalUpload=nullptr;
inline Destroy originalDestroy=nullptr;
inline thread_local unsigned depth=0;
inline uint64_t frequency=0;
struct Totals {
    std::atomic<uint64_t> count{0},ticks{0},peak{0},buckets[32]{};
    void add(uint64_t value) {
        count.fetch_add(1,std::memory_order_relaxed);
        ticks.fetch_add(value,std::memory_order_relaxed);
        auto old=peak.load(std::memory_order_relaxed);
        while(old<value&&!peak.compare_exchange_weak(old,value,std::memory_order_relaxed)){}
        uint64_t us=value*1000000/frequency;unsigned bucket=0;
        while(us>1&&bucket<31){us>>=1;++bucket;}
        buckets[bucket].fetch_add(1,std::memory_order_relaxed);
    }
    template<class Log> void report(Log log,const char* label) {
        log("Native streaming profile820: stage=%s calls=%llu totalMs=%.6f peakMs=%.6f qpc=%llu originalCallsPreserved=1",
            label,(unsigned long long)count.load(),1000.0*ticks.load()/frequency,
            1000.0*peak.load()/frequency,(unsigned long long)frequency);
        for(unsigned i=0;i<32;++i)if(buckets[i].load())
            log("Native streaming histogram820: stage=%s bucket=%u upperUsExclusive=%llu calls=%llu",
                label,i,(unsigned long long)(uint64_t(1)<<(i+1)),(unsigned long long)buckets[i].load());
    }
};
inline Totals uploads,streamDestruction,otherDestruction;
inline void upload(void* manager,float dt) {
    LARGE_INTEGER a{},b{};QueryPerformanceCounter(&a);++depth;
    originalUpload(manager,dt);
    --depth;QueryPerformanceCounter(&b);uploads.add(b.QuadPart-a.QuadPart);
}
inline void destroy(void* bitmap) {
    // Classify before original destroys the object. Never inspect it afterward.
    const bool inUpload=depth!=0;
    LARGE_INTEGER a{},b{};QueryPerformanceCounter(&a);
    originalDestroy(bitmap);
    QueryPerformanceCounter(&b);
    (inUpload?streamDestruction:otherDestruction).add(b.QuadPart-a.QuadPart);
}
inline bool prepare(uintptr_t base) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_STREAM_PROFILE",option,4)!=1||option[0]!=L'1')return true;
#if defined(BUNKER_VR_EPIC)
    constexpr unsigned char uploadBytes[]{0x40,0x53,0x55,0x57,0x41,0x54,0x41,0x55,0x41,0x57,0x48,0x83,0xec,0x78,0x48,0x8b,0xd9,0x0f,0x29,0x74,0x24,0x60,0x48,0x8b,0x0d,0x9b,0x02,0x59,0x00,0x0f,0x57,0xf6};
#else
    const unsigned char uploadBytes[]{0x40,0x53,0x55,0x57,0x41,0x54,0x41,0x55,0x41,0x57,0x48,0x83,0xec,0x78,0x48,0x8b,0xd9,0x0f,0x29,0x74,0x24,0x60,0x48,0x8b,0x0d,0x0b,0xff,0x5b,0x00,0x0f,0x57,0xf6};
#endif
    const unsigned char destroyBytes[]{0x40,0x53,0x48,0x83,0xec,0x20,0x80,0x79,0x19,0x00,0x48,0x8b,0xd9,0x74,0x64,0x48,0x8b,0x01,0x48,0x3b,0x41,0x08,0x74,0x5b,0x48,0x8b,0x08,0x48,0x89,0x7c,0x24,0x30};
    if(std::memcmp((void*)(base+bvr::retail::texture_upload_manager),uploadBytes,sizeof(uploadBytes))||
       std::memcmp((void*)(base+bvr::retail::stream_destroy),destroyBytes,sizeof(destroyBytes)))return false;
    LARGE_INTEGER f{};if(!QueryPerformanceFrequency(&f)||f.QuadPart<=0)return false;
    frequency=f.QuadPart;
    return MH_CreateHook((void*)(base+bvr::retail::texture_upload_manager),(void*)upload,(void**)&originalUpload)==MH_OK&&
        MH_QueueEnableHook((void*)(base+bvr::retail::texture_upload_manager))==MH_OK&&
        MH_CreateHook((void*)(base+bvr::retail::stream_destroy),(void*)destroy,(void**)&originalDestroy)==MH_OK&&
        MH_QueueEnableHook((void*)(base+bvr::retail::stream_destroy))==MH_OK;
}
template<class Log> void report(Log log) {
    if(!originalUpload||!originalDestroy||!frequency)return;
    uploads.report(log,"upload-inclusive");streamDestruction.report(log,"bitmap-inside-upload");
    otherDestruction.report(log,"bitmap-outside-upload");
}
}
