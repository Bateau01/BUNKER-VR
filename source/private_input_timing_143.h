// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <windows.h>
#include <cstdint>
#include "perf_profile.h"
namespace bvr {
inline bool privateInputTiming143(){
    static const bool enabled=[](){wchar_t flag[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_PHYSICAL_ROUND_SOURCE_PROBE",flag,4)==1&&flag[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_INPUT_TIMING143",flag,4)==1&&flag[0]==L'1';}();return enabled;
}
enum class InputInterval143:unsigned {Publication=1,Sampling=2,PhysicsWorld=3,NativePhysics=4,DesktopSwap=5,RenderViewport=6,PrePhysicsSampling=7,HandTargetSampling=8,CylinderTravel187=9,PalmMorph187=10,FingerContacts318=11,FreeHandRebuild318=12,ClearHandCreation318=13,HandDrive318=14};
struct InputEvent143 {uint64_t start=0,end=0,detail=0;unsigned stage=0;};
// Owner-thread diagnostic values only. No pointer is ever dereferenced here;
// opaque world/pass numbers only correlate intervals in the same epoch.
class InputTiming143 {
    InputEvent143 events_[96]{};uint64_t epoch_=0;unsigned next_=0,count_=0,dumps_=0;
public:
    void record(uint64_t epoch,unsigned stage,uint64_t start,uint64_t end,uint64_t detail){
        if(!epoch||end<start)return;
        if(epoch_!=epoch){epoch_=epoch;next_=count_=dumps_=0;}
        events_[next_]={start,end,detail,stage};next_=(next_+1)%96;if(count_<96)++count_;
    }
    template<class Emit>void visitGap(uint64_t epoch,Emit emit){
        if(epoch_!=epoch||dumps_>=4)return;const unsigned group=++dumps_;
        for(unsigned i=0;i<count_;++i)emit(group,i,events_[(next_+96-count_+i)%96]);
    }
};
inline InputTiming143& inputTiming143(){static thread_local InputTiming143 trace;return trace;}
inline void recordInput143(uint64_t epoch,InputInterval143 stage,uint64_t stamp,uint64_t detail=0){
    if(privateInputTiming143())inputTiming143().record(epoch,static_cast<unsigned>(stage),stamp,stamp,detail);
}
// The 2026-11-10 frame-cost profile (perf_profile.h) reuses these scopes.
inline int perfCategory143(InputInterval143 stage){
    switch(stage){
    case InputInterval143::Publication:return int(Perf::Publication);
    case InputInterval143::NativePhysics:return int(Perf::Newton);
    case InputInterval143::PrePhysicsSampling:return int(Perf::PrePhysics);
    case InputInterval143::HandTargetSampling:return int(Perf::HandTarget);
    case InputInterval143::FingerContacts318:return int(Perf::FingerContacts);
    case InputInterval143::FreeHandRebuild318:return int(Perf::FreeHandRebuild);
    case InputInterval143::ClearHandCreation318:return int(Perf::ClearHand);
    case InputInterval143::HandDrive318:return int(Perf::HandDrive);
    case InputInterval143::RenderViewport:return int(Perf::EyeRender);
    default:return -1;
    }
}
class InputIntervalScope143 {
    uint64_t epoch_=0,start_=0,detail_=0,perfStart_=0;unsigned stage_=0;int perf_=-1;
public:
    InputIntervalScope143(uint64_t epoch,InputInterval143 stage,uint64_t detail=0):
        epoch_(privateInputTiming143()?epoch:0),detail_(detail),stage_(static_cast<unsigned>(stage)){
        if(epoch_){start_=GetTickCount64();inputTiming143().record(epoch_,stage_|128u,start_,start_,detail_);}
        if(perfEnabled()){perf_=perfCategory143(stage);if(perf_>=0)perfStart_=perfNow();}
    }
    ~InputIntervalScope143(){
        if(epoch_)inputTiming143().record(epoch_,stage_,start_,GetTickCount64(),detail_);
        if(perfStart_){auto& s=perfState();s.frame[perf_]+=perfNow()-perfStart_;++s.calls[perf_];}
    }
    InputIntervalScope143(const InputIntervalScope143&)=delete;
    InputIntervalScope143&operator=(const InputIntervalScope143&)=delete;
};
}
