// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bunker_native_addresses.h"
#include <windows.h>
#include <MinHook.h>
#include <atomic>
#include <cstdint>
#include <cstring>
namespace bvr {
namespace atlas797 {
using Blit=void (*)(void*,void*,const int*,const int*,const int*,uint64_t,uint64_t,int,int,void*);
inline Blit original=nullptr;
inline uintptr_t base=0;
inline std::atomic<uint64_t> calls{0},ticks{0},peak{0},pixels{0};
inline constexpr uintptr_t returns[]{bvr::retail::atlas_copy_return_1,bvr::retail::atlas_copy_return_2,bvr::retail::atlas_copy_return_3,bvr::retail::atlas_copy_return_4,bvr::retail::atlas_copy_return_5,
    bvr::retail::atlas_copy_return_6,bvr::retail::atlas_copy_return_7,bvr::retail::atlas_copy_return_8,bvr::retail::atlas_copy_return_9,bvr::retail::atlas_copy_return_10};
inline bool caller(uintptr_t address){for(auto value:returns)if(address==value)return true;return false;}
__declspec(noinline) inline void copy(void* d,void* s,const int* to,const int* size,const int* from,
                                     uint64_t a,uint64_t b,int mip,int image,void* conversion){
    const bool measure=caller(reinterpret_cast<uintptr_t>(__builtin_return_address(0))-base);
    LARGE_INTEGER before{},after{};if(measure)QueryPerformanceCounter(&before);
    original(d,s,to,size,from,a,b,mip,image,conversion);
    if(measure){
        QueryPerformanceCounter(&after);const uint64_t elapsed=after.QuadPart-before.QuadPart;
        ++calls;ticks.fetch_add(elapsed);
        auto old=peak.load();while(old<elapsed&&!peak.compare_exchange_weak(old,elapsed)){}
        if(size&&size[0]>0&&size[1]>0&&size[0]<=16384&&size[1]<=16384)
            pixels.fetch_add(uint64_t(size[0])*size[1]);
    }
}
inline bool prepare(uintptr_t imageBase){
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_ATLAS_PROFILE",option,4)!=1||option[0]!=L'1')return true;
    base=imageBase;
    const unsigned char signature[]{0x48,0x89,0x4c,0x24,0x08,0x53,0x48,0x83,0xec,0x70,0x80,0x79,0x18,0x00};
    if(std::memcmp(reinterpret_cast<void*>(base+bvr::retail::atlas_copy),signature,sizeof(signature)))return false;
    for(auto end:returns){
        const auto* instruction=reinterpret_cast<const unsigned char*>(base+end-5);
        int32_t displacement=0;std::memcpy(&displacement,instruction+1,4);
        if(instruction[0]!=0xe8||uintptr_t(int64_t(end)+displacement)!=bvr::retail::atlas_copy)return false;
    }
    auto target=reinterpret_cast<void*>(base+bvr::retail::atlas_copy);
    return MH_CreateHook(target,reinterpret_cast<void*>(copy),reinterpret_cast<void**>(&original))==MH_OK&&
        MH_QueueEnableHook(target)==MH_OK;
}
template<class Log> void report(Log log){
    if(!original)return;
    LARGE_INTEGER frequency{};QueryPerformanceFrequency(&frequency);
    log("Native atlas profile797: calls=%llu pixels=%llu totalMs=%.6f peakMs=%.6f unchangedNativeCopies=1",
        static_cast<unsigned long long>(calls.load()),static_cast<unsigned long long>(pixels.load()),
        1000.0*ticks.load()/frequency.QuadPart,1000.0*peak.load()/frequency.QuadPart);
}
}
}
