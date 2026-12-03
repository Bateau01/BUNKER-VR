// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Main-thread CPU sampling profiler (R22 performance audit, 2026-11-12).
// Diagnostics only: off unless BUNKER_VR_PERF_PROFILE=2. A worker thread
// wakes about every millisecond, suspends the game's main thread, copies its
// CONTEXT and the live part of its stack, and resumes it. Nothing else runs
// while the thread is suspended (no heap, no loader or function-table locks);
// the copy is unwound afterwards with the images' .pdata, so a lock held by
// the suspended thread can never block the sampler. The main thread marks its
// pacing waits (desktop swap, OpenXR frame wait), which are counted, not
// unwound. Samples are tagged with the frame they fell in; once the frame
// closes, its CPU busy time (interval minus pacing waits, perf_profile.h)
// decides whether the sample also counts toward the spike tables.
// Report: logs\bunker-vr-<pid>-cpu.txt, rewritten every 20 s and at cleanup:
// self and inclusive function counts (function = .pdata primary entry) for
// all busy samples and for spike frames, plus the commonest spike stacks.
// The main thread pays one suspend/context/resume per sample (tens of us).
#include "crash_trace.h"
#include "perf_profile.h"
#include <algorithm>
#include <vector>
namespace bvr::sampler {
constexpr unsigned kDepth=24,kRing=1u<<15,kFrames=1u<<13,kChain=6;
constexpr double kSpikeUs=12000.,kOverUs=8333.;
struct Sample {uint64_t frame=0,shellTick=0;uint32_t depth=0;uint32_t wait=0;uintptr_t pc[kDepth]{};};
inline Sample* ring=nullptr;
inline std::atomic<uint64_t> written{0};
inline std::atomic<uint64_t> frameNo{0};
inline std::atomic<uint32_t> waiting{0};
inline std::atomic<uint32_t> busyUs[kFrames]{};
inline std::atomic<uint64_t> busyFrame[kFrames]{};
inline std::atomic<bool> started{false};
inline uintptr_t stackHigh=0;
inline std::wstring reportPath;

struct Table {
    static constexpr unsigned N=1u<<15;
    uintptr_t key[N]{};uint32_t count[N]{};
    void add(uintptr_t k){
        if(!k)return;unsigned h=unsigned((uint64_t(k)*0x9E3779B97F4A7C15ull)>>49)&(N-1);
        for(unsigned i=0;i<N;++i){const unsigned j=(h+i)&(N-1);
            if(key[j]==k){++count[j];return;}
            if(!key[j]){key[j]=k;count[j]=1;return;}}
    }
};
struct Chains {
    static constexpr unsigned N=1u<<13;
    uint64_t key[N]{};uint32_t count[N]{};uintptr_t pc[N][kChain]{};
    void add(const Sample& s){
        if(!s.depth)return;uint64_t k=1469598103934665603ull;const unsigned d=s.depth<kChain?s.depth:kChain;
        for(unsigned i=0;i<d;++i){k^=s.pc[i];k*=1099511628211ull;}if(!k)k=1;
        unsigned h=unsigned(k>>51)&(N-1);
        for(unsigned i=0;i<N;++i){const unsigned j=(h+i)&(N-1);
            if(key[j]==k){++count[j];return;}
            if(!key[j]){key[j]=k;count[j]=1;for(unsigned q=0;q<d;++q)pc[j][q]=s.pc[q];return;}}
    }
};
struct Totals {uint64_t busy=0,wait=0,unknown=0,spike=0,over=0,modIncl=0,newtonIncl=0,spikeModIncl=0;};
inline Table* selfAll=nullptr;inline Table* inclAll=nullptr;inline Table* selfSpike=nullptr;inline Table* inclSpike=nullptr;
inline Chains* spikeChains=nullptr;inline Totals totals;
inline uint64_t processed=0,framesSeen=0,spikeFrames=0,overFrames=0;
// Optional profiler output, owned solely by the sampling thread. Include
// the returning free hand so a post-commit stall is distinguishable.
inline std::string shellStacks;

// Main thread, once per closed frame (perfFrame order): frame index and CPU busy time.
inline void endFrame(uint64_t frame,double us){
    busyUs[frame%kFrames].store(us>4e9?0xffffffffu:uint32_t(us),std::memory_order_relaxed);
    busyFrame[frame%kFrames].store(frame,std::memory_order_release);
    frameNo.store(frame+1,std::memory_order_release);
}
struct Wait {
    Wait(){waiting.fetch_add(1,std::memory_order_acq_rel);}
    ~Wait(){waiting.fetch_sub(1,std::memory_order_acq_rel);}
    Wait(const Wait&)=delete;Wait& operator=(const Wait&)=delete;
};
inline uintptr_t primaryBegin(PRUNTIME_FUNCTION fn,DWORD64 image){
    for(unsigned k=0;k<8&&fn;++k){
        if(fn->UnwindData&1)break; // indirect entry: keep this one
        const auto* info=reinterpret_cast<const uint8_t*>(image+fn->UnwindData);
        if(!((info[0]>>3)&UNW_FLAG_CHAININFO))break;
        const unsigned codes=(info[2]+1u)&~1u;
        fn=reinterpret_cast<PRUNTIME_FUNCTION>(const_cast<uint8_t*>(info+4+codes*2));
    }
    return static_cast<uintptr_t>(image+fn->BeginAddress);
}
inline bool isModule(uintptr_t pc,const wchar_t* name){
    const crash::Module* m=crash::find(pc);return m&&!_wcsicmp(m->name,name);
}
inline void name(char* out,size_t size,uintptr_t pc){
    if(const crash::Module* m=crash::find(pc)){
        char module[64]{};for(unsigned i=0;i<63&&m->name[i];++i)module[i]=m->name[i]<128?char(m->name[i]):'?';
        std::snprintf(out,size,"%s+0x%llx",module,static_cast<unsigned long long>(pc-m->base));
    } else std::snprintf(out,size,"0x%llx",static_cast<unsigned long long>(pc));
}
inline void consume(){
    const uint64_t end=written.load(std::memory_order_acquire),closed=frameNo.load(std::memory_order_acquire);
    if(end>processed+kRing)processed=end-kRing; // overrun: drop the oldest
    while(processed<end){
        const Sample& s=ring[processed%kRing];
        if(s.frame>=closed)break; // its frame is still open
        ++processed;
        if(s.wait){++totals.wait;continue;}
        if(!s.depth)continue;
        ++totals.busy;
        const bool known=s.frame&&busyFrame[s.frame%kFrames].load(std::memory_order_acquire)==s.frame;
        const double us=known?double(busyUs[s.frame%kFrames].load(std::memory_order_relaxed)):0.;
        const bool spike=known&&us>kSpikeUs;
        if(!known)++totals.unknown;if(spike)++totals.spike;if(known&&us>kOverUs)++totals.over;
        selfAll->add(s.pc[0]);if(spike)selfSpike->add(s.pc[0]);
        bool mod=false,newton=false;
        for(unsigned i=0;i<s.depth;++i){
            bool seen=false;for(unsigned j=0;j<i;++j)if(s.pc[j]==s.pc[i]){seen=true;break;}
            if(seen)continue;
            inclAll->add(s.pc[i]);if(spike)inclSpike->add(s.pc[i]);
            mod=mod||isModule(s.pc[i],L"bunker_vr.dll");newton=newton||isModule(s.pc[i],L"newton.dll");
        }
        if(mod){++totals.modIncl;if(spike)++totals.spikeModIncl;}
        if(newton)++totals.newtonIncl;
        if(spike)spikeChains->add(s);
#ifdef BUNKER_VR_PRIVATE_RENDER_PROFILE
        const bool traceWindow=s.shellTick&&known&&us>11111.&&shellStacks.size()<4*1024*1024;
#else
        const bool traceWindow=s.shellTick&&known&&us>20000.&&shellStacks.size()<256*1024;
#endif
        if(traceWindow){
            char line[104];std::snprintf(line,sizeof(line),"tick=%llu frame=%llu ms=%.2f",
                static_cast<unsigned long long>(s.shellTick),static_cast<unsigned long long>(s.frame),us/1000.);
            shellStacks+=line;
            for(unsigned d=0;d<s.depth;++d){char where[128];name(where,sizeof(where),s.pc[d]);shellStacks+=" ";shellStacks+=where;}
            shellStacks+="\r\n";
        }
    }
}
inline void top(std::string& out,const Table& t,uint64_t total,unsigned limit,const char* title){
    std::vector<std::pair<uint32_t,uintptr_t>> v;
    for(unsigned i=0;i<Table::N;++i)if(t.key[i])v.push_back({t.count[i],t.key[i]});
    std::sort(v.begin(),v.end(),[](auto& a,auto& b){return a.first>b.first;});
    char line[256];std::snprintf(line,sizeof(line),"== %s (of %llu samples)\r\n",title,static_cast<unsigned long long>(total));out+=line;
    for(unsigned i=0;i<v.size()&&i<limit;++i){
        char where[128];name(where,sizeof(where),v[i].second);
        std::snprintf(line,sizeof(line),"%6u %5.1f%% %s\r\n",v[i].first,total?100.*v[i].first/double(total):0.,where);out+=line;
    }
}
inline void report(const char* why){
    if(reportPath.empty()||!selfAll)return;
    consume();
    std::string out;char line[512];
    std::snprintf(line,sizeof(line),"Bunker VR main-thread CPU samples (%s): busy=%llu wait=%llu unknownFrame=%llu over8.3ms=%llu spike>12ms=%llu "
        "inclusive bunker_vr.dll=%llu newton.dll=%llu spikeInclusiveMod=%llu\r\n",why,
        static_cast<unsigned long long>(totals.busy),static_cast<unsigned long long>(totals.wait),static_cast<unsigned long long>(totals.unknown),
        static_cast<unsigned long long>(totals.over),static_cast<unsigned long long>(totals.spike),static_cast<unsigned long long>(totals.modIncl),
        static_cast<unsigned long long>(totals.newtonIncl),static_cast<unsigned long long>(totals.spikeModIncl));
    out+=line;
    top(out,*selfAll,totals.busy,60,"self, all busy samples");
    top(out,*inclAll,totals.busy,90,"inclusive, all busy samples");
    top(out,*selfSpike,totals.spike,40,"self, spike frames");
    top(out,*inclSpike,totals.spike,70,"inclusive, spike frames");
    std::vector<std::pair<uint32_t,unsigned>> chains;
    for(unsigned i=0;i<Chains::N;++i)if(spikeChains->key[i])chains.push_back({spikeChains->count[i],i});
    std::sort(chains.begin(),chains.end(),[](auto& a,auto& b){return a.first>b.first;});
    out+="== commonest spike stacks (leaf first)\r\n";
    for(unsigned i=0;i<chains.size()&&i<30;++i){
        std::snprintf(line,sizeof(line),"%6u",chains[i].first);out+=line;
        for(unsigned q=0;q<kChain&&spikeChains->pc[chains[i].second][q];++q){char where[128];name(where,sizeof(where),spikeChains->pc[chains[i].second][q]);out+=" <- ";out+=where;}
        out+="\r\n";
    }
    if(!shellStacks.empty()){out+="== shell approach and return, frames over 20 ms\r\n";out+=shellStacks;}
    HANDLE file=CreateFileW(reportPath.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return;
    DWORD wrote=0;WriteFile(file,out.data(),DWORD(out.size()),&wrote,nullptr);CloseHandle(file);
}
inline uint8_t* copy=nullptr;inline SIZE_T copyLimit=0;
constexpr SIZE_T kTail=64*1024;
inline DWORD WINAPI run(void*){
    HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,0x00000002/*CREATE_WAITABLE_TIMER_HIGH_RESOLUTION*/,TIMER_ALL_ACCESS);
    uint64_t lastReport=GetTickCount64();
    for(;;){
        if(timer){LARGE_INTEGER due{};due.QuadPart=-10000;SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE);WaitForSingleObject(timer,INFINITE);}
        else Sleep(1);
        if(crash::stopped.load(std::memory_order_acquire)){report("cleanup");return 0;}
        if(GetTickCount64()-lastReport>20000){report("periodic");lastReport=GetTickCount64();}
        HANDLE thread=crash::mainThread;if(!thread)continue;
        const uint64_t frame=frameNo.load(std::memory_order_acquire);
        Sample& s=ring[written.load(std::memory_order_relaxed)%kRing];
        s.frame=frame;s.depth=0;s.wait=0;
        const auto sampleTick=GetTickCount64();
        s.shellTick=sampleTick<=perfState().shellCaptureUntil.load(std::memory_order_relaxed)?sampleTick:0;
        if(waiting.load(std::memory_order_acquire)){s.wait=1;written.fetch_add(1,std::memory_order_release);consume();continue;}
        CONTEXT c{};c.ContextFlags=CONTEXT_FULL;SIZE_T copied=0;
        if(SuspendThread(thread)==DWORD(-1))continue;
        const bool got=GetThreadContext(thread,&c)!=0;
        // The WHOLE live stack (RSP to the stack base): RtlVirtualUnwind reads
        // saved registers and return addresses at frame-size offsets (Newton
        // has very large frames), so a partial copy could be read past its
        // end (1247 uncapped runs). The buffer spans the entire reservation.
        if(got&&c.Rsp<stackHigh&&stackHigh-c.Rsp<=copyLimit){
            if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(c.Rsp),copy,stackHigh-c.Rsp,&copied))copied=0;
        }
        const bool waited=waiting.load(std::memory_order_acquire)!=0;
        ResumeThread(thread);
        if(!got)continue;
        if(waited){s.wait=1;written.fetch_add(1,std::memory_order_release);consume();continue;}
        if(!copied){s.pc[s.depth++]=static_cast<uintptr_t>(c.Rip);written.fetch_add(1,std::memory_order_release);continue;}
        std::memset(copy+copied,0,kTail); // above the stack base: zero, ends the walk
        // Unwind the copy: stack-range register values are mapped into it.
        const uintptr_t real0=c.Rsp,real1=c.Rsp+copied,base=reinterpret_cast<uintptr_t>(copy);
        auto map=[&](DWORD64& r){if(r>=real0&&r<real1)r=r-real0+base;};
        CONTEXT u=c;map(u.Rsp);
        for(unsigned d=0;d<kDepth;++d){
            const DWORD64 pc=u.Rip;if(!pc)break;
            map(u.Rbp);map(u.Rbx);map(u.Rsi);map(u.Rdi);map(u.R12);map(u.R13);map(u.R14);map(u.R15);
            DWORD64 image=0;PRUNTIME_FUNCTION fn=RtlLookupFunctionEntry(pc,&image,nullptr);
            s.pc[s.depth++]=fn?primaryBegin(fn,image):static_cast<uintptr_t>(pc);
            if(u.Rsp<base||u.Rsp+16>base+copied)break;
            // A function with a frame register is unwound from that register:
            // it must point into the copied stack, or the step could read
            // outside the buffer. (CONTEXT Rax..R15 follow x64 register order.)
            if(fn&&!(fn->UnwindData&1)){
                const unsigned frameRegister=reinterpret_cast<const uint8_t*>(image+fn->UnwindData)[3]&0x0f;
                if(frameRegister){const DWORD64 value=(&u.Rax)[frameRegister];if(value<base||value>=base+copied)break;}
            }
            if(!fn){if(d)break;u.Rip=*reinterpret_cast<DWORD64*>(u.Rsp);u.Rsp+=8;continue;}
            void* handlerData=nullptr;DWORD64 establisher=0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,pc,fn,&u,&handlerData,&establisher,nullptr);
        }
        written.fetch_add(1,std::memory_order_release);
        if((written.load(std::memory_order_relaxed)&255)==0)consume();
    }
}
// Main thread (first profiled frame). The crash trace owns the main-thread
// handle and the module table; without it nothing starts.
template<class Log>inline void start(Log log){
    if(started.exchange(true))return;
    if(!crash::mainThread||crash::dumpPath.size()<5){log("CPU sampler unavailable: crash trace not installed");return;}
    stackHigh=reinterpret_cast<uintptr_t>(reinterpret_cast<NT_TIB*>(NtCurrentTeb())->StackBase);
    MEMORY_BASIC_INFORMATION reserve{};
    if(!VirtualQuery(reinterpret_cast<void*>(stackHigh-1),&reserve,sizeof(reserve))||!reserve.AllocationBase){log("CPU sampler unavailable: stack reservation unknown");return;}
    copyLimit=stackHigh-reinterpret_cast<uintptr_t>(reserve.AllocationBase);
    copy=static_cast<uint8_t*>(VirtualAlloc(nullptr,copyLimit+kTail,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!copy){log("CPU sampler unavailable: no stack copy buffer");return;}
    reportPath=crash::dumpPath.substr(0,crash::dumpPath.size()-4)+L"-cpu.txt";
    ring=new Sample[kRing];selfAll=new Table;inclAll=new Table;selfSpike=new Table;inclSpike=new Table;spikeChains=new Chains;
    if(HANDLE t=CreateThread(nullptr,256*1024,run,nullptr,0,nullptr)){SetThreadPriority(t,THREAD_PRIORITY_HIGHEST);CloseHandle(t);
        log("CPU sampler READY: 1 kHz main-thread samples, spike>%.1f ms, report every 20 s (BUNKER_VR_PERF_PROFILE=2 diagnostics)",kSpikeUs/1000.);}
}
}
