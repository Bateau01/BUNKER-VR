// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Always-on crash and hang trace (normal play), 2026-11-10.
//
// Crash: a port of SOMA VR 1.1.1 H5755AP (s26n.c 3943-4030): a read-only
// first-chance vectored exception handler that writes the exception code,
// fault address, RIP as module+RVA and the return addresses on the stack to
// its own file, then returns EXCEPTION_CONTINUE_SEARCH. Nothing is swallowed,
// repaired or retried. Same exception codes as SOMA.
// R88l: first chance writes one bounded "first-chance" line only (handled
// exceptions of drivers/overlays are not crashes); the full record and the
// minidump come from the chained unhandled-exception filter (heap corruption
// and stack buffer overrun stay full at first chance). A nested fault inside
// the trace on the writing thread is passed on (writer guard). The stall
// watchdog copies the suspended thread's stack and unwinds the copy after
// resuming it (below: "suspends it briefly, records its stack").
//
// Hang (Bunker addition; SOMA 1.1.1 has no hang trace): a watchdog thread
// watches a heartbeat set by the main thread at every SDL swap. When the main
// thread has not swapped for 10 s it suspends it briefly, records its stack
// (unwound with the image's .pdata, plus raw return-address words), resumes
// it, and repeats at 20 and 30 s; at 20 s it also writes one minidump. A stall
// that ends is recorded as resumed, so a long load is distinguishable from a
// hang. The watchdog never terminates or changes the game.
//
// Fault-time code takes no CRT, heap or loader locks: fixed buffers, own
// formatting, WriteFile, a module table cached while the game is healthy.
// The last 64 runtime log lines are copied into a lock-free ring (the async
// log may lose its final records when the process dies).
//
// Files: logs\bunker-vr-<pid>-crash.log and, at most once, logs\bunker-vr-<pid>.dmp.
#include <windows.h>
#include <psapi.h>
#include <dbghelp.h> // types only; MiniDumpWriteDump is resolved at install
#include <tlhelp32.h>
#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace bvr::crash {

struct Line {
    char b[480];unsigned n=0;
    void s(const char* t){while(t&&*t&&n+1<sizeof(b))b[n++]=*t++;}
    void w(const wchar_t* t){while(t&&*t&&n+1<sizeof(b)){wchar_t c=*t++;b[n++]=c<128?char(c):'?';}}
    void x(uint64_t v){char t[17];int k=0;do{unsigned d=unsigned(v&15);t[k++]=char(d<10?'0'+d:'a'+d-10);v>>=4;}while(v&&k<16);
        s("0x");while(k&&n+1<sizeof(b))b[n++]=t[--k];}
    void u(uint64_t v){char t[21];int k=0;do{t[k++]=char('0'+v%10);v/=10;}while(v&&k<20);while(k&&n+1<sizeof(b))b[n++]=t[--k];}
};

struct Module {uintptr_t base=0,size=0;wchar_t name[64]{};};
inline Module modules[2][192];
inline std::atomic<unsigned> moduleCount[2]{},moduleActive{0};
inline HANDLE file=INVALID_HANDLE_VALUE;
inline std::wstring dumpPath;
inline HANDLE mainThread=nullptr;
inline DWORD mainThreadId=0;
inline std::atomic<uint64_t> heartbeat{0},frames{0};
inline std::atomic<unsigned> dumps{0};
inline std::atomic<bool> ready{false};
inline SRWLOCK writeLock=SRWLOCK_INIT; // only between trace writers; never taken by the game
// R88l (audit: a fault inside the trace, e.g. a probe in stack(), re-entered vectored() on the same thread and
// self-deadlocked on the non-recursive writeLock): the thread that holds the lock. A nested exception on that
// thread is passed on at once (writing()), never traced.
inline std::atomic<DWORD> writer{0};
inline bool writing(){return writer.load(std::memory_order_acquire)==GetCurrentThreadId();}
struct Locked {
    Locked(){AcquireSRWLockExclusive(&writeLock);writer.store(GetCurrentThreadId(),std::memory_order_release);}
    ~Locked(){writer.store(0,std::memory_order_release);ReleaseSRWLockExclusive(&writeLock);}
    Locked(const Locked&)=delete;Locked& operator=(const Locked&)=delete;
};
// R88l: the main thread's stack range (first SDL swap), for the stall watchdog's stack copy.
inline uintptr_t mainStackHigh=0,mainStackLow=0;
inline std::atomic<unsigned> firstChance{0},crashes{0};
inline LPTOP_LEVEL_EXCEPTION_FILTER previousFilter=nullptr;

constexpr unsigned ringSize=64;
inline char ring[ringSize][200]{};
inline std::atomic<uint64_t> ringNext{0};

using MiniDumpWrite=BOOL(WINAPI*)(HANDLE,DWORD,HANDLE,int,void*,void*,void*);
inline MiniDumpWrite miniDumpWrite=nullptr;

inline void raw(const char* p,unsigned n){
    if(file==INVALID_HANDLE_VALUE||!p||!n)return;DWORD wrote=0;
    WriteFile(file,p,n,&wrote,nullptr);FlushFileBuffers(file);
}
inline void emit(Line& l){if(l.n+2<sizeof(l.b)){l.b[l.n++]='\r';l.b[l.n++]='\n';}raw(l.b,l.n);}

// Called from the runtime logger for every record (any thread).
inline void breadcrumb(const char* format,va_list args){
    const uint64_t slot=ringNext.fetch_add(1,std::memory_order_relaxed);
    char* out=ring[slot%ringSize];
    const int head=std::snprintf(out,24,"[%llu] ",static_cast<unsigned long long>(GetTickCount64()));
    if(head>0&&head<24)std::vsnprintf(out+head,sizeof(ring[0])-head,format,args);
}

inline const Module* find(uintptr_t address){
    const unsigned set=moduleActive.load(std::memory_order_acquire),count=moduleCount[set].load(std::memory_order_acquire);
    for(unsigned i=0;i<count;++i)
        if(address>=modules[set][i].base&&address<modules[set][i].base+modules[set][i].size)return &modules[set][i];
    return nullptr;
}
// Healthy-time refresh only (takes the loader lock).
inline void refreshModules(){
    HMODULE list[192]{};DWORD needed=0;HANDLE process=GetCurrentProcess();
    if(!K32EnumProcessModules(process,list,sizeof(list),&needed))return;
    const unsigned next=1-moduleActive.load(std::memory_order_acquire);
    unsigned count=0;
    for(unsigned i=0;i<needed/sizeof(HMODULE)&&i<192;++i){
        MODULEINFO info{};if(!K32GetModuleInformation(process,list[i],&info,sizeof(info)))continue;
        Module& m=modules[next][count++];m.base=reinterpret_cast<uintptr_t>(info.lpBaseOfDll);m.size=info.SizeOfImage;
        m.name[0]=0;K32GetModuleBaseNameW(process,list[i],m.name,63);
    }
    moduleCount[next].store(count,std::memory_order_release);moduleActive.store(next,std::memory_order_release);
}
inline void address(Line& l,uintptr_t value){
    l.x(value);
    if(const Module* m=find(value)){l.s(" ");l.w(m->name);l.s("+");l.x(value-m->base);}
}
// Unwind with the images' .pdata, then list raw return-address words.
inline void stack(const CONTEXT& start,const char* tag){
    CONTEXT c=start;
    for(unsigned depth=0;depth<48;++depth){
        Line l;l.s(tag);l.s(" frame=");l.u(depth);l.s(" rip=");address(l,c.Rip);emit(l);
        DWORD64 image=0;PRUNTIME_FUNCTION fn=RtlLookupFunctionEntry(c.Rip,&image,nullptr);
        if(!fn){ // leaf: return address at RSP
            if(!c.Rsp||IsBadReadPtr(reinterpret_cast<void*>(c.Rsp),8))break;
            c.Rip=*reinterpret_cast<DWORD64*>(c.Rsp);c.Rsp+=8;
        } else {
            void* handlerData=nullptr;DWORD64 frame=0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,c.Rip,fn,&c,&handlerData,&frame,nullptr);
        }
        if(!c.Rip)break;
    }
    if(!start.Rsp||IsBadReadPtr(reinterpret_cast<void*>(start.Rsp),8*160))return;
    const auto* words=reinterpret_cast<const uint64_t*>(start.Rsp);unsigned shown=0;
    for(unsigned i=0;i<160&&shown<32;++i){
        const Module* m=find(static_cast<uintptr_t>(words[i]));if(!m)continue;
        Line l;l.s(tag);l.s(" stackword slot=");l.u(i);l.s(" value=");address(l,static_cast<uintptr_t>(words[i]));emit(l);++shown;
    }
}
// R88l (audit: the stall watchdog unwound the SUSPENDED main thread with RtlLookupFunctionEntry/
// RtlVirtualUnwind/IsBadReadPtr, which can block on loader/function-table locks that thread holds). The
// watchdog now copies the context and the live stack while the thread is suspended (cpu_sampler.h method) and
// unwinds this copy after ResumeThread: register values inside the copied range are mapped into it, and a frame
// whose RSP or frame register leaves the copy ends the walk. copied: bytes from the real RSP (0 = RIP/RSP only).
inline void stackCopy(const CONTEXT& start,const uint8_t* copy,SIZE_T copied,const char* tag){
    {Line l;l.s(tag);l.s(" rip=");address(l,start.Rip);l.s(" rsp=");l.x(start.Rsp);l.s(" copied=");l.u(copied);emit(l);}
    if(!copy||copied<16)return;
    const uintptr_t real0=start.Rsp,real1=start.Rsp+copied,base=reinterpret_cast<uintptr_t>(copy);
    auto map=[&](DWORD64& r){if(r>=real0&&r<real1)r=r-real0+base;};
    CONTEXT u=start;map(u.Rsp);
    for(unsigned depth=0;depth<48;++depth){
        const DWORD64 pc=u.Rip;if(!pc)break;
        if(depth){Line l;l.s(tag);l.s(" frame=");l.u(depth);l.s(" rip=");address(l,pc);emit(l);}
        map(u.Rbp);map(u.Rbx);map(u.Rsi);map(u.Rdi);map(u.R12);map(u.R13);map(u.R14);map(u.R15);
        if(u.Rsp<base||u.Rsp+16>base+copied)break;
        DWORD64 image=0;PRUNTIME_FUNCTION fn=RtlLookupFunctionEntry(pc,&image,nullptr);
        if(fn&&!(fn->UnwindData&1)){
            const unsigned frameRegister=reinterpret_cast<const uint8_t*>(image+fn->UnwindData)[3]&0x0f;
            if(frameRegister){const DWORD64 value=(&u.Rax)[frameRegister];if(value<base||value>=base+copied)break;}
        }
        if(!fn){if(depth)break;u.Rip=*reinterpret_cast<const DWORD64*>(u.Rsp);u.Rsp+=8;continue;}
        void* handlerData=nullptr;DWORD64 frame=0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,pc,fn,&u,&handlerData,&frame,nullptr);
    }
    const auto* words=reinterpret_cast<const uint64_t*>(copy);unsigned shown=0;
    for(SIZE_T i=0;i<copied/8&&i<160&&shown<32;++i){
        const Module* m=find(static_cast<uintptr_t>(words[i]));if(!m)continue;
        Line l;l.s(tag);l.s(" stackword slot=");l.u(i);l.s(" value=");address(l,static_cast<uintptr_t>(words[i]));emit(l);++shown;
    }
}
inline void breadcrumbs(const char* tag){
    const uint64_t next=ringNext.load(std::memory_order_acquire);
    const uint64_t first=next>ringSize?next-ringSize:0;
    Line h;h.s(tag);h.s(" last runtime log lines (oldest first):");emit(h);
    for(uint64_t i=first;i<next;++i){
        const char* t=ring[i%ringSize];unsigned n=0;while(n<sizeof(ring[0])&&t[n])++n;
        raw("  ",2);raw(t,n);raw("\r\n",2);
    }
}
inline void dump(EXCEPTION_POINTERS* error,DWORD thread,const char* why){
    if(!miniDumpWrite||dumps.exchange(1)!=0)return;
    HANDLE out=CreateFileW(dumpPath.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    Line l;l.s("MINIDUMP ");l.s(why);
    if(out==INVALID_HANDLE_VALUE){l.s(" failed: cannot create file");emit(l);return;}
    MINIDUMP_EXCEPTION_INFORMATION info{}; // dbghelp packs this to 4 bytes
    info.ThreadId=thread;info.ExceptionPointers=error;info.ClientPointers=FALSE;
    const int type=MiniDumpNormal|MiniDumpWithThreadInfo|MiniDumpWithUnloadedModules|MiniDumpWithIndirectlyReferencedMemory;
    const BOOL ok=miniDumpWrite(GetCurrentProcess(),GetCurrentProcessId(),out,type,error?&info:nullptr,nullptr,nullptr);
    CloseHandle(out);
    l.s(ok?" written: ":" failed: ");l.w(dumpPath.c_str());emit(l);
}

// SOMA H5755AP's set: access violation, illegal instruction, integer divide by zero, privileged instruction,
// stack overflow, heap corruption, stack buffer overrun.
inline bool traced(DWORD code){
    return code==0xC0000005u||code==0xC000001Du||code==0xC0000094u||code==0xC0000096u||
        code==0xC00000FDu||code==0xC0000374u||code==0xC0000409u;
}
// Heap corruption and stack buffer overrun are never handled and may not reach the unhandled filter.
inline bool fatalAtFirstChance(DWORD code){return code==0xC0000374u||code==0xC0000409u;}
// The full record: registers, unwound stack, breadcrumbs and (the first crash) one minidump. Caller holds Locked.
inline void crashRecord(EXCEPTION_POINTERS* error,const char* why){
    const unsigned n=crashes.fetch_add(1)+1;
    if(n>4)return;
    const DWORD code=error->ExceptionRecord->ExceptionCode;
    const auto& r=*error->ExceptionRecord;const auto& c=*error->ContextRecord;
    Line l;l.s("EXCEPTION n=");l.u(n);l.s(" code=");l.x(code);l.s(" ");l.s(why);l.s(" thread=");l.u(GetCurrentThreadId());
    l.s(mainThreadId==GetCurrentThreadId()?" (main)":"");l.s(" tick=");l.u(GetTickCount64());
    l.s(" frames=");l.u(frames.load());emit(l);
    Line a;a.s("  address=");address(a,reinterpret_cast<uintptr_t>(r.ExceptionAddress));
    for(unsigned i=0;i<r.NumberParameters&&i<2;++i){a.s(" param");a.u(i);a.s("=");a.x(r.ExceptionInformation[i]);}
    emit(a);
    Line g;g.s("  rax=");g.x(c.Rax);g.s(" rbx=");g.x(c.Rbx);g.s(" rcx=");g.x(c.Rcx);g.s(" rdx=");g.x(c.Rdx);
    g.s(" rsi=");g.x(c.Rsi);g.s(" rdi=");g.x(c.Rdi);g.s(" rsp=");g.x(c.Rsp);g.s(" rbp=");g.x(c.Rbp);emit(g);
    if(code!=0xC00000FDu)stack(c,"  CRASH"); // a stack overflow has no stack left to walk safely
    if(n==1){breadcrumbs("  CRASH");dump(error,GetCurrentThreadId(),why);}
}
// R88l (audit: the first-chance handler saw HANDLED exceptions of any module (drivers, overlays, IsBadReadPtr
// probes), labelled them CRASH, wrote a full minidump mid-game and spent the budget of 4). First chance is now a
// bounded one-line log labelled "first-chance" (no stack walk, no minidump); the full CRASH record and the dump
// are written by the unhandled-exception filter below, i.e. only for an exception nothing handled. Exception:
// heap corruption / stack buffer overrun are recorded in full at first chance (fatal; they may bypass the filter).
inline LONG CALLBACK vectored(EXCEPTION_POINTERS* error){
    if(!error||!error->ExceptionRecord||!error->ContextRecord)return EXCEPTION_CONTINUE_SEARCH;
    const DWORD code=error->ExceptionRecord->ExceptionCode;
    if(!traced(code))return EXCEPTION_CONTINUE_SEARCH;
    if(writing())return EXCEPTION_CONTINUE_SEARCH;   // R88l: nested fault inside the trace on this thread
    if(fatalAtFirstChance(code)){Locked lock;crashRecord(error,"fatal (first-chance)");return EXCEPTION_CONTINUE_SEARCH;}
    const unsigned n=firstChance.fetch_add(1)+1;
    if(n>16)return EXCEPTION_CONTINUE_SEARCH;
    Locked lock;
    const auto& r=*error->ExceptionRecord;
    Line l;l.s("first-chance n=");l.u(n);l.s(" code=");l.x(code);l.s(" thread=");l.u(GetCurrentThreadId());
    l.s(mainThreadId==GetCurrentThreadId()?" (main)":"");l.s(" address=");address(l,reinterpret_cast<uintptr_t>(r.ExceptionAddress));
    if(r.NumberParameters>1){l.s(" param1=");l.x(r.ExceptionInformation[1]);}
    l.s(" tick=");l.u(GetTickCount64());l.s(" (may be handled; not a crash by itself)");emit(l);
    return EXCEPTION_CONTINUE_SEARCH;
}
// R88l: last chance (no handler took the exception): the full CRASH record and the minidump, then the
// previously installed filter (CRT/game), whose result is returned unchanged.
inline LONG WINAPI unhandled(EXCEPTION_POINTERS* error){
    if(error&&error->ExceptionRecord&&error->ContextRecord&&traced(error->ExceptionRecord->ExceptionCode)&&
       !fatalAtFirstChance(error->ExceptionRecord->ExceptionCode)&&!writing()){
        Locked lock;crashRecord(error,"unhandled");
    }
    return previousFilter?previousFilter(error):EXCEPTION_CONTINUE_SEARCH;
}

inline std::atomic<bool> stopped{false};
// The SDL swap runs on the game's main (render/update) thread. BvrStart runs
// on the launcher's remote thread, so the main thread is captured here.
inline std::atomic<bool> mainCaptured{false};
inline void beat(){
    if(!mainCaptured.exchange(true)){
        HANDLE h=nullptr;
        DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),&h,
            THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,0);
        // R88l: the stack range for the watchdog's copy (this thread's TIB and its stack reservation).
        const uintptr_t high=reinterpret_cast<uintptr_t>(reinterpret_cast<NT_TIB*>(NtCurrentTeb())->StackBase);
        MEMORY_BASIC_INFORMATION reserve{};
        if(high&&VirtualQuery(reinterpret_cast<void*>(high-1),&reserve,sizeof(reserve))&&reserve.AllocationBase&&
           reinterpret_cast<uintptr_t>(reserve.AllocationBase)<high){
            mainStackLow=reinterpret_cast<uintptr_t>(reserve.AllocationBase);mainStackHigh=high;
        }
        mainThreadId=GetCurrentThreadId();mainThread=h;
        if(file!=INVALID_HANDLE_VALUE){Locked lock;Line l;l.s("Main thread (first SDL swap): ");l.u(mainThreadId);emit(l);}
    }
    if(!stopped.load(std::memory_order_relaxed))heartbeat.store(GetTickCount64(),std::memory_order_release);
    frames.fetch_add(1,std::memory_order_relaxed);
}
// Native game cleanup: frames legitimately stop; the watchdog stands down.
inline void stop(){
    stopped.store(true,std::memory_order_release);heartbeat.store(0,std::memory_order_release);
    if(file!=INVALID_HANDLE_VALUE){Locked lock;Line l;l.s("Native game cleanup: stall watchdog stood down");emit(l);}
}

// The process's other threads, after the dump: RIP and return-address words
// only. While a thread is suspended nothing but GetThreadContext and a copy
// of its stack runs (1129: unwinding a suspended thread with the image
// function tables could block the watchdog itself). Only threads whose RIP
// is outside a system wait, or whose stack holds a game/Newton/mod address,
// are listed (bounded: 16 threads, 16 words).
inline void otherThreads(){
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
    if(snapshot==INVALID_HANDLE_VALUE)return;
    THREADENTRY32 entry{};entry.dwSize=sizeof(entry);unsigned shown=0;
    const DWORD self=GetCurrentThreadId(),process=GetCurrentProcessId();
    static uint64_t words[1024];
    for(BOOL more=Thread32First(snapshot,&entry);more&&shown<16;more=Thread32Next(snapshot,&entry)){
        if(entry.th32OwnerProcessID!=process||entry.th32ThreadID==self||entry.th32ThreadID==mainThreadId)continue;
        HANDLE thread=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT,FALSE,entry.th32ThreadID);
        if(!thread)continue;
        CONTEXT c{};c.ContextFlags=CONTEXT_CONTROL;SIZE_T copied=0;bool got=false;
        if(SuspendThread(thread)!=DWORD(-1)){
            got=GetThreadContext(thread,&c)!=0;
            if(got)ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(c.Rsp),words,sizeof(words),&copied);
            ResumeThread(thread);
        }
        CloseHandle(thread);
        if(!got)continue;
        const Module* at=find(static_cast<uintptr_t>(c.Rip));
        bool interesting=at&&std::wcscmp(at->name,L"ntdll.dll")!=0&&std::wcscmp(at->name,L"win32u.dll")!=0;
        for(size_t i=0;i<copied/8&&!interesting;++i){const Module* m=find(static_cast<uintptr_t>(words[i]));
            interesting=m&&(!_wcsicmp(m->name,L"newton.dll")||!_wcsicmp(m->name,L"bunker_vr.dll")||!_wcsicmp(m->name,L"AmnesiaTheBunker.exe"));}
        if(!interesting)continue;
        ++shown;
        Line h;h.s("  THREAD id=");h.u(entry.th32ThreadID);h.s(" rip=");address(h,static_cast<uintptr_t>(c.Rip));emit(h);
        unsigned listed=0;
        for(size_t i=0;i<copied/8&&listed<16;++i){
            if(!find(static_cast<uintptr_t>(words[i])))continue;
            Line l;l.s("    word=");l.u(i);l.s(" ");address(l,static_cast<uintptr_t>(words[i]));emit(l);++listed;
        }
    }
    CloseHandle(snapshot);
}
inline DWORD WINAPI watchdog(void*){
    uint64_t lastRefresh=0,reportedStall=0;unsigned captures=0;
    for(;;){
        Sleep(1000);
        const uint64_t now=GetTickCount64(),beatAt=heartbeat.load(std::memory_order_acquire);
        if(!beatAt)continue; // first frame not presented yet (startup)
        const uint64_t age=now>beatAt?now-beatAt:0;
        if(age<10000){
            if(reportedStall){
                Locked lock;
                Line l;l.s("STALL ended: main thread presented again after ");l.u(now-reportedStall+10000);l.s(" ms (not a hang)");emit(l);
                reportedStall=0;captures=0;
            }
            if(now-lastRefresh>15000){refreshModules();lastRefresh=now;}
            continue;
        }
        if(!reportedStall)reportedStall=beatAt+10000;
        if(captures>=3||age<10000+captures*10000ull)continue;
        ++captures;
        // R88l: the stack copy buffer (the whole reservation plus a zero tail), allocated before any suspend.
        constexpr SIZE_T tail=64*1024;
        static uint8_t* copy=nullptr;static SIZE_T limit=0;
        if(!copy&&mainStackHigh>mainStackLow){
            limit=mainStackHigh-mainStackLow;
            copy=static_cast<uint8_t*>(VirtualAlloc(nullptr,limit+tail,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
            if(!copy)limit=0;
        }
        Locked lock;
        Line l;l.s("STALL capture=");l.u(captures);l.s(": main thread has not presented a frame for ");l.u(age);
        l.s(" ms; frames=");l.u(frames.load());l.s(" tick=");l.u(now);emit(l);
        CONTEXT c{};c.ContextFlags=CONTEXT_FULL;
        if(mainThread&&SuspendThread(mainThread)!=DWORD(-1)){
            // R88l: while suspended only GetThreadContext and a copy of the live stack (no unwinder, no probes).
            const bool got=GetThreadContext(mainThread,&c)!=0;SIZE_T copied=0;
            if(got&&copy&&c.Rsp>=mainStackLow&&c.Rsp<mainStackHigh&&mainStackHigh-c.Rsp<=limit)
                if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(c.Rsp),copy,mainStackHigh-c.Rsp,&copied))copied=0;
            ResumeThread(mainThread);
            if(got){if(copy)std::memset(copy+copied,0,tail);stackCopy(c,copy,copied,"  STALL");}   // unwound after the resume
            else {Line e;e.s("  STALL main thread context unavailable");emit(e);}
        } else {Line e;e.s("  STALL main thread could not be suspended");emit(e);}
        if(captures==1)breadcrumbs("  STALL");
        // The dump first (it holds every thread), then the other-thread scan.
        if(captures==2){dump(nullptr,0,"main thread stalled 20 s");otherThreads();}
    }
}

// Called once from BvrStart (the launcher's remote thread).
inline void install(const std::wstring& logDirectory,const char* identity){
    if(ready.exchange(true))return;
    const std::wstring stem=logDirectory+L"\\bunker-vr-"+std::to_wstring(GetCurrentProcessId());
    file=CreateFileW((stem+L"-crash.log").c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return;
    dumpPath=stem+L".dmp";
    wchar_t system[MAX_PATH]{};
    if(GetSystemDirectoryW(system,MAX_PATH)){
        if(HMODULE help=LoadLibraryW((std::wstring(system)+L"\\dbghelp.dll").c_str()))
            miniDumpWrite=reinterpret_cast<MiniDumpWrite>(reinterpret_cast<void*>(GetProcAddress(help,"MiniDumpWriteDump")));
    }
    refreshModules();
    Line l;l.s("Bunker VR crash/hang trace READY | ");l.s(identity);l.s(" | pid=");l.u(GetCurrentProcessId());
    l.s(" | read-only exception trace (SOMA H5755AP set; first-chance: one bounded line, unhandled: full record + minidump)");
    l.s(" + 10 s main-thread stall watchdog; nothing is swallowed or changed");
    emit(l);
    AddVectoredExceptionHandler(1,vectored);
    // R88l: last-chance record; the previous filter keeps its result (chained, never replaced in effect).
    previousFilter=SetUnhandledExceptionFilter(unhandled);
    if(HANDLE t=CreateThread(nullptr,64*1024,watchdog,nullptr,0,nullptr))CloseHandle(t);
}
}
