// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Bounded CPU frame-cost profile (2026-11-10 performance batch). Off unless
// BUNKER_VR_PERF_PROFILE=1. Each category accumulates QueryPerformanceCounter
// time for the current presented frame; perfFrame() closes the frame, keeps
// per-category totals/peaks, logs a summary every 600 frames and the category
// breakdown of up to 32 frames slower than 20 ms. No engine object is touched.
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
namespace bvr {
enum class Perf:unsigned {Newton,PrePhysics,HandTarget,HandDrive,FingerContacts,FreeHandRebuild,ClearHand,
    ShapeQuery,HeldFingers,MechFingers,RenderHands,EyeRender,Publication,ShapeBuild,BodyCreate,BodyRelease,BodyDestroy,TextureStream,MeshStream,
    // R21 renderHands breakdown (nested inside RenderHands).
    RenderPresentation,RenderGunDisplay,RenderHeldRoot,RenderHeldFingers,RenderMesh,
    WorldContains,
    // R22: held-item exact-seat sweep (world queries of the held body/assembly).
    SeatQuery,RecoveredShellSeat,RecoveredShellDrive,
    // R22: main-thread pacing waits (desktop swap, OpenXR frame wait). CPU
    // busy time per frame = presented interval minus this category.
    Wait,FingerPose,PeerHandPresentation,RunnerWait,Count};
inline const char* perfName(unsigned i){
    static const char* names[]{"newton","prePhysics","handTarget","handDrive","fingerContacts","freeHandRebuild",
        "clearHand","shapeQuery","heldFingers","mechFingers","renderHands","eyeRender","publication","shapeBuild","bodyCreate","bodyRelease","bodyDestroy","textureStream","meshStream",
        "rhPresentation","rhGunDisplay","rhHeldRoot","rhHeldFingers","rhMesh","worldContains","seatQuery","recoveredShellSeat","recoveredShellDrive","wait","fingerPose","peerHandPresentation","runnerWait"};
    return i<static_cast<unsigned>(Perf::Count)?names[i]:"?";
}
// "1": scope profile; "2": scope profile plus the main-thread CPU sampler (cpu_sampler.h).
inline wchar_t perfMode(){
    static const wchar_t mode=[](){wchar_t v[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_PERF_PROFILE",v,4)==1&&(v[0]==L'1'||v[0]==L'2')?v[0]:L'0';}();
    return mode;
}
inline bool perfEnabled(){return perfMode()!=L'0';}
inline bool perfSamplerEnabled(){return perfMode()==L'2';}
struct PerfState {
    static constexpr unsigned N=static_cast<unsigned>(Perf::Count);
    std::atomic<uint64_t> frame[N]{};std::atomic<uint64_t> calls[N]{};
    uint64_t total[N]{},peak[N]{},callTotal[N]{};uint64_t frames=0,lastSwap=0,frameTotal=0,framePeak=0,slow=0,slowReports=0;
    uint64_t busyTotal=0,busyPeak=0,busyOver8=0,busyOver11=0,busyOver20=0;
    uint64_t windowPeak=0,windowTick=0,windowFrame=0,windowCosts[N]{};
    std::atomic<uint64_t> shellCaptureUntil{0};
    char shellSamples[640]{};
    unsigned shellSampleCount=0,shellBytes=0;
    int64_t hz=0;
};
struct PerfFrameResult {bool closed=false;uint64_t frame=0;double busyUs=0;};
inline PerfState& perfState(){static PerfState s;return s;}
inline void profileShellEntry(unsigned durationMs=6000){
    if(perfEnabled())perfState().shellCaptureUntil.store(GetTickCount64()+durationMs,std::memory_order_relaxed);
}
inline uint64_t perfNow(){LARGE_INTEGER t{};QueryPerformanceCounter(&t);return static_cast<uint64_t>(t.QuadPart);}
inline uint64_t perfThreadCycles() {
    ULONG64 cycles=0;
    QueryThreadCycleTime(GetCurrentThread(),&cycles);
    return cycles;
}
inline thread_local uint64_t perfWaitCycles=0;
class PerfScope {
    unsigned category_;uint64_t start_=0,waitCycles_=0;
public:
    explicit PerfScope(Perf category,bool include=true):category_(static_cast<unsigned>(category)){if(include&&perfEnabled()){
        start_=perfNow();
        if(category==Perf::Wait || category==Perf::RunnerWait)waitCycles_=perfThreadCycles();
    }}
    ~PerfScope(){if(start_){
        if(waitCycles_)perfWaitCycles+=perfThreadCycles()-waitCycles_;
        auto& s=perfState();s.frame[category_]+=perfNow()-start_;++s.calls[category_];}}
    PerfScope(const PerfScope&)=delete;PerfScope& operator=(const PerfScope&)=delete;
};
// Called once per presented frame, before the desktop swap.
template<class Log>inline PerfFrameResult perfFrame(Log log){
    if(!perfEnabled())return {};
    auto& s=perfState();
    if(!s.hz){LARGE_INTEGER f{};QueryPerformanceFrequency(&f);s.hz=f.QuadPart>0?f.QuadPart:1;}
    const uint64_t now=perfNow();
    const uint64_t interval=s.lastSwap?now-s.lastSwap:0;s.lastSwap=now;
    uint64_t current[PerfState::N]{},count[PerfState::N]{};
    for(unsigned i=0;i<PerfState::N;++i){current[i]=s.frame[i].exchange(0);count[i]=s.calls[i].exchange(0);
        s.total[i]+=current[i];s.callTotal[i]+=count[i];if(current[i]>s.peak[i])s.peak[i]=current[i];}
    static thread_local uint64_t previousCycles=0;
    const uint64_t cycles=perfThreadCycles();
    const uint64_t threadCycles=previousCycles?cycles-previousCycles:0;
    const uint64_t waitCycles=perfWaitCycles;
    previousCycles=cycles;perfWaitCycles=0;
    if(!interval)return {};
    ++s.frames;s.frameTotal+=interval;if(interval>s.framePeak)s.framePeak=interval;
    const auto us=[&](uint64_t ticks){return double(ticks)*1e6/double(s.hz);};
    const unsigned waitIndex=static_cast<unsigned>(Perf::Wait);
    const uint64_t runner=current[static_cast<unsigned>(Perf::RunnerWait)];
    const uint64_t waits=runner+current[waitIndex];
    const uint64_t busy=interval>waits?interval-waits:0;
    // Write one compact block per 16 samples. Offline analysis slices the
    // timestamps at the actual commitment, including short insertions that
    // contain no 120-frame window winner.
    auto until=s.shellCaptureUntil.load(std::memory_order_relaxed);
    if(until){
        const auto tick=GetTickCount64();
        if(tick<=until){
            log("Shell frame clocks: frame=%llu tick=%llu wallMs=%.4f runnerMs=%.4f swapXrMs=%.4f workMs=%.4f workMcycles=%.5f handsMs=%.4f newtonMs=%.4f newtonSteps=%llu eyeMs=%.4f rebuildMs=%.4f membershipMs=%.4f",
                (unsigned long long)s.frames,(unsigned long long)tick,us(interval)/1000.,us(runner)/1000.,
                us(current[waitIndex])/1000.,us(busy)/1000.,double(threadCycles>waitCycles?threadCycles-waitCycles:0)/1e6,
                us(current[static_cast<unsigned>(Perf::RenderHands)])/1000.,us(current[static_cast<unsigned>(Perf::Newton)])/1000.,
                static_cast<unsigned long long>(count[static_cast<unsigned>(Perf::Newton)]),
                us(current[static_cast<unsigned>(Perf::EyeRender)])/1000.,us(current[static_cast<unsigned>(Perf::FreeHandRebuild)])/1000.,
                us(current[static_cast<unsigned>(Perf::WorldContains)])/1000.);
            int n=std::snprintf(s.shellSamples+s.shellBytes,sizeof(s.shellSamples)-s.shellBytes,
                " %llu:%.2f",static_cast<unsigned long long>(tick),us(busy)/1000.);
            if(n>0&&static_cast<unsigned>(n)<sizeof(s.shellSamples)-s.shellBytes){s.shellBytes+=n;++s.shellSampleCount;}
        }else s.shellCaptureUntil.compare_exchange_strong(until,0,std::memory_order_relaxed);
        if(s.shellSampleCount==16||(tick>until&&s.shellSampleCount)){
            log("Perf shell frames:%s",s.shellSamples);
            s.shellSampleCount=s.shellBytes=0;s.shellSamples[0]=0;
        }
    }
    // Startup can exhaust the detailed slow-frame quota before interaction.
    // Retain one representative frame per window for optional profiling.
    if(busy>s.windowPeak){
        s.windowPeak=busy;s.windowFrame=s.frames;s.windowTick=GetTickCount64();
        for(unsigned i=0;i<PerfState::N;++i)s.windowCosts[i]=current[i];
    }
    if(s.frames%120==0){
        if(us(s.windowPeak)>12000.){
            char line[1100];
            int n=std::snprintf(line,sizeof(line),"Perf window peak: frame=%llu tick=%llu busyMs=%.2f",
                (unsigned long long)s.windowFrame,(unsigned long long)s.windowTick,us(s.windowPeak)/1000.);
            for(unsigned i=0;i<PerfState::N&&n>0&&n<int(sizeof(line))-48;++i)
                if(us(s.windowCosts[i])>=100.)n+=std::snprintf(line+n,sizeof(line)-n," %s=%.2f",perfName(i),us(s.windowCosts[i])/1000.);
            log("%s",line);
        }
        s.windowPeak=0;
    }
    s.busyTotal+=busy;if(busy>s.busyPeak)s.busyPeak=busy;
    if(us(busy)>8333.)++s.busyOver8;if(us(busy)>11111.)++s.busyOver11;if(us(busy)>20000.)++s.busyOver20;
    // A frame is reported when its CPU busy time exceeds 12 ms after warm-up
    // (900 frames; loading dominates before), or when any mod category alone
    // exceeds 3 ms. The presented interval alone includes pacing waits.
    bool heavy=false;
    for(unsigned i=0;i<PerfState::N;++i)if(i!=static_cast<unsigned>(Perf::EyeRender)&&i!=waitIndex&&i!=static_cast<unsigned>(Perf::RunnerWait)&&us(current[i])>3000.)heavy=true;
    if(us(interval)>20000.)++s.slow;
    if((us(busy)>12000.&&s.frames>900)||heavy){
        if(s.slowReports<64){++s.slowReports;
            char line[1024];int n=std::snprintf(line,sizeof(line),"Perf slow frame: frame=%llu ms=%.2f busy=%.2f",
                static_cast<unsigned long long>(s.frames),us(interval)/1000.,us(busy)/1000.);
            for(unsigned i=0;i<PerfState::N&&n>0&&n<int(sizeof(line))-48;++i)if(current[i])
                n+=std::snprintf(line+n,sizeof(line)-n," %s=%.2f/%llu",perfName(i),us(current[i])/1000.,static_cast<unsigned long long>(count[i]));
            log("%s",line);
        }
    }
    if(s.frames%600==0){
        char line[1400];int n=std::snprintf(line,sizeof(line),"Perf summary: frames=%llu avgFrameMs=%.2f peakFrameMs=%.2f slow20=%llu "
            "busyAvgMs=%.2f busyPeakMs=%.2f busyOver8=%llu busyOver11=%llu busyOver20=%llu",
            static_cast<unsigned long long>(s.frames),us(s.frameTotal)/1000./double(s.frames),us(s.framePeak)/1000.,
            static_cast<unsigned long long>(s.slow),us(s.busyTotal)/1000./double(s.frames),us(s.busyPeak)/1000.,
            static_cast<unsigned long long>(s.busyOver8),static_cast<unsigned long long>(s.busyOver11),static_cast<unsigned long long>(s.busyOver20));
        for(unsigned i=0;i<PerfState::N&&n>0&&n<int(sizeof(line))-64;++i)if(s.callTotal[i])
            n+=std::snprintf(line+n,sizeof(line)-n," %s=avg%.3f/peak%.2f/calls%.1f",perfName(i),
                us(s.total[i])/1000./double(s.frames),us(s.peak[i])/1000.,double(s.callTotal[i])/double(s.frames));
        log("%s",line);
    }
    return {true,s.frames,us(busy)};
}
}
