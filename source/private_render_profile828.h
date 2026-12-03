// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bunker_native_addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <atomic>
#include <cstdint>
#include <cstring>
namespace bvr::render828 {
// Private observation only. All original calls/queue ownership are preserved.
using Compile=void(*)(void*,uint32_t,uint8_t,void*);
using Wait=void(*)(void*);
using Job=void(*)(void*,int);
inline Compile originalCompile=nullptr;
inline Wait originalWait=nullptr;
inline Job originalJob=nullptr;
inline uint64_t frequency=0;
inline std::atomic<DWORD> firstCompileThread{0};
inline thread_local unsigned compileDepth=0;
inline std::atomic<uint64_t> callerAllowed{0},callerDisallowed{0},shadowCompiles{0},nestedCompiles{0};
struct Totals {
    std::atomic<uint64_t> count{0},ticks{0},peak{0};
    void add(uint64_t value) {
        count.fetch_add(1,std::memory_order_relaxed);ticks.fetch_add(value,std::memory_order_relaxed);
        auto old=peak.load(std::memory_order_relaxed);
        while(old<value&&!peak.compare_exchange_weak(old,value,std::memory_order_relaxed)){}
    }
    template<class Log> void report(Log log,const char* label) {
        log("Native render profile828: stage=%s calls=%llu totalMs=%.6f peakMs=%.6f originalCallsPreserved=1",
            label,(unsigned long long)count.load(),1000.0*ticks.load()/frequency,1000.0*peak.load()/frequency);
    }
};
inline Totals compiles,waitInside,waitOutside,jobCaller,jobOther;
inline void compile(void* list,uint32_t mask,uint8_t shadows,void* pool) {
    DWORD empty=0;firstCompileThread.compare_exchange_strong(empty,GetCurrentThreadId());
    if(compileDepth)nestedCompiles.fetch_add(1,std::memory_order_relaxed);
    if(shadows)shadowCompiles.fetch_add(1,std::memory_order_relaxed);
    // Verified native live argument; no pointer is retained after this call.
    (pool&&*(static_cast<const unsigned char*>(pool)+0x39)?callerAllowed:callerDisallowed).fetch_add(1,std::memory_order_relaxed);
    LARGE_INTEGER a{},b{};QueryPerformanceCounter(&a);++compileDepth;
    originalCompile(list,mask,shadows,pool);
    --compileDepth;QueryPerformanceCounter(&b);compiles.add(b.QuadPart-a.QuadPart);
}
inline void wait(void* pool) {
    const bool inside=compileDepth!=0;
    LARGE_INTEGER a{},b{};QueryPerformanceCounter(&a);originalWait(pool);QueryPerformanceCounter(&b);
    (inside?waitInside:waitOutside).add(b.QuadPart-a.QuadPart);
}
inline void job(void* object,int worker) {
    const bool caller=GetCurrentThreadId()==firstCompileThread.load(std::memory_order_relaxed);
    LARGE_INTEGER a{},b{};QueryPerformanceCounter(&a);originalJob(object,worker);QueryPerformanceCounter(&b);
    (caller?jobCaller:jobOther).add(b.QuadPart-a.QuadPart);
}
inline bool prepare(uintptr_t base) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_RENDER_JOB_PROFILE",option,4)!=1||option[0]!=L'1')return true;
    const unsigned char compileBytes[]{0x44,0x88,0x44,0x24,0x18,0x53,0x55,0x56,0x41,0x56,0x48,0x83,0xec,0x28,0x41,0x0f,0xb6,0xf0,0x4c,0x89,0x6c,0x24,0x68,0x44,0x8b,0xea,0x48,0x8b,0xd9,0x48,0x8d,0x15};
    const unsigned char waitBytes[]{0x48,0x89,0x5c,0x24,0x18,0x56,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x89,0x6c,0x24,0x30,0x48,0x83,0xc1,0x30,0xe8,0x05,0x54,0xee,0xff,0x48,0x89,0x7c,0x24,0x38};
    const unsigned char jobBytes[]{0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x8b,0x49,0x08,0x48,0x85,0xc9,0x74,0x05,0xe8,0x49,0xc7,0xff,0xff,0x48,0x8b,0x4b,0x10,0x48,0x85,0xc9,0x74,0x05};
    if(std::memcmp((void*)(base+bvr::retail::render_compile),compileBytes,32)||std::memcmp((void*)(base+bvr::retail::render_job_wait),waitBytes,32)||
       std::memcmp((void*)(base+bvr::retail::render_job),jobBytes,32))return false;
    LARGE_INTEGER f{};if(!QueryPerformanceFrequency(&f)||f.QuadPart<=0)return false;frequency=f.QuadPart;
    return MH_CreateHook((void*)(base+bvr::retail::render_compile),(void*)compile,(void**)&originalCompile)==MH_OK&&
        MH_QueueEnableHook((void*)(base+bvr::retail::render_compile))==MH_OK&&
        MH_CreateHook((void*)(base+bvr::retail::render_job_wait),(void*)wait,(void**)&originalWait)==MH_OK&&
        MH_QueueEnableHook((void*)(base+bvr::retail::render_job_wait))==MH_OK&&
        MH_CreateHook((void*)(base+bvr::retail::render_job),(void*)job,(void**)&originalJob)==MH_OK&&
        MH_QueueEnableHook((void*)(base+bvr::retail::render_job))==MH_OK;
}
template<class Log> void report(Log log) {
    if(!frequency||!originalCompile||!originalWait||!originalJob)return;
    compiles.report(log,"compile-inclusive");waitInside.report(log,"wait-inside-compile");
    waitOutside.report(log,"wait-outside-compile");jobCaller.report(log,"job-on-first-compile-thread");jobOther.report(log,"job-other-thread");
    log("Native render scope828: callerAllowed=%llu callerDisallowed=%llu shadows=%llu nested=%llu thread=%lu qpc=%llu",
        (unsigned long long)callerAllowed.load(),(unsigned long long)callerDisallowed.load(),
        (unsigned long long)shadowCompiles.load(),(unsigned long long)nestedCompiles.load(),
        firstCompileThread.load(),(unsigned long long)frequency);
}
}
