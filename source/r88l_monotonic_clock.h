// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R88l (finding 6): GetTickCount64 advances in ~15.6 ms jumps, so a 25/50/80/100 ms window measured with it
// is anywhere from one tick short to one tick long (a 50 ms window is 46.9-62.5 ms real time, a 25 ms cache
// 15.6-31.3 ms). These helpers read QueryPerformanceCounter: monotonic, sub-microsecond, and the same
// clock for every stamp they produce. A window is valid only when BOTH of its stamps come from
// bvrMonotonicMs(); never compare one of these stamps with a GetTickCount64() value.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
namespace bvr {
inline int64_t bvrPerformanceFrequency(){
    static const int64_t frequency=[](){LARGE_INTEGER f{};return QueryPerformanceFrequency(&f)&&f.QuadPart>0?f.QuadPart:int64_t(0);}();
    return frequency;
}
// Monotonic seconds since an arbitrary origin (QPC; falls back to GetTickCount64 only if QPC is unavailable,
// which Windows XP and later never report).
inline double bvrMonotonicSeconds(){
    const int64_t frequency=bvrPerformanceFrequency();
    if(frequency<=0)return double(GetTickCount64())*.001;
    LARGE_INTEGER now{};QueryPerformanceCounter(&now);
    return double(now.QuadPart)/double(frequency);
}
// Monotonic whole milliseconds, never 0 (callers use 0 as "no stamp"). Integer arithmetic avoids the
// double rounding of a long uptime: (count / f) * 1000 + (count % f) * 1000 / f.
inline uint64_t bvrMonotonicMs(){
    const int64_t frequency=bvrPerformanceFrequency();
    if(frequency<=0){const uint64_t t=GetTickCount64();return t?t:1;}
    LARGE_INTEGER now{};QueryPerformanceCounter(&now);
    const uint64_t count=uint64_t(now.QuadPart),f=uint64_t(frequency);
    const uint64_t ms=(count/f)*1000u+(count%f)*1000u/f;
    return ms?ms:1;
}
}
