// SPDX-License-Identifier: GPL-3.0-or-later
// Bounded external fault capture for the explicitly named isolated child.
// Does not suppress faults, alter registers, or write process memory.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cstdlib>
#include <cwchar>

void address(DWORD pid,const char* label,uintptr_t value) {
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,pid);
    if(snapshot==INVALID_HANDLE_VALUE)return;
    MODULEENTRY32W module{};module.dwSize=sizeof(module);
    if(Module32FirstW(snapshot,&module))do {
        const auto base=reinterpret_cast<uintptr_t>(module.modBaseAddr);
        if(value>=base&&value-base<module.modBaseSize){
            std::printf("%s %ls + 0x%llx\n",label,module.szModule,static_cast<unsigned long long>(value-base));break;
        }
    }while(Module32NextW(snapshot,&module));
    CloseHandle(snapshot);
}
int wmain(int argc,wchar_t** argv) {
    if(argc!=3)return 2;
    const DWORD pid=std::wcstoul(argv[1],nullptr,10);
    HANDLE process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    if(!process)return 3;
    wchar_t path[32768]{};DWORD count=32768;
    if(!QueryFullProcessImageNameW(process,0,path,&count)||_wcsicmp(path,argv[2])){CloseHandle(process);return 4;}
    if(!DebugActiveProcess(pid)){std::printf("Attach failed: %lu\n",GetLastError());CloseHandle(process);return 5;}
    DebugSetProcessKillOnExit(FALSE);
    const auto start=GetTickCount64();bool exited=false,initialBreak=true;
    while(GetTickCount64()-start<90000) {
        DEBUG_EVENT event{};if(!WaitForDebugEvent(&event,1000))continue;
        DWORD next=DBG_CONTINUE;
        if(event.dwDebugEventCode==EXCEPTION_DEBUG_EVENT) {
            const auto& info=event.u.Exception;const auto& error=info.ExceptionRecord;
            if(error.ExceptionCode==EXCEPTION_BREAKPOINT&&initialBreak)initialBreak=false;
            else next=DBG_EXCEPTION_NOT_HANDLED;
            if(!info.dwFirstChance||error.ExceptionCode==0xc0000409) {
                std::printf("Fault code=%08lx firstChance=%lu thread=%lu parameters=%lu\n",error.ExceptionCode,info.dwFirstChance,event.dwThreadId,error.NumberParameters);
                address(pid,"exception",reinterpret_cast<uintptr_t>(error.ExceptionAddress));
                for(DWORD i=0;i<error.NumberParameters&&i<EXCEPTION_MAXIMUM_PARAMETERS;++i)
                    std::printf("parameter %lu: 0x%llx\n",i,static_cast<unsigned long long>(error.ExceptionInformation[i]));
                HANDLE thread=OpenThread(THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,event.dwThreadId);
                CONTEXT context{};context.ContextFlags=CONTEXT_FULL;
                if(thread&&GetThreadContext(thread,&context)) {
                    address(pid,"instruction",context.Rip);
                    std::printf("registers rcx=%llx rdx=%llx r8=%llx r9=%llx\n",context.Rcx,context.Rdx,context.R8,context.R9);
                    uintptr_t words[192]{};SIZE_T copied=0;
                    if(ReadProcessMemory(process,reinterpret_cast<void*>(context.Rsp),words,sizeof(words),&copied))
                        for(unsigned i=0;i<copied/sizeof(words[0]);++i){char label[32];std::snprintf(label,sizeof(label),"stack-word-%u",i);address(pid,label,words[i]);}
                }
                if(thread)CloseHandle(thread);std::fflush(stdout);
            }
        } else if(event.dwDebugEventCode==CREATE_PROCESS_DEBUG_EVENT&&event.u.CreateProcessInfo.hFile)CloseHandle(event.u.CreateProcessInfo.hFile);
        else if(event.dwDebugEventCode==LOAD_DLL_DEBUG_EVENT&&event.u.LoadDll.hFile)CloseHandle(event.u.LoadDll.hFile);
        else if(event.dwDebugEventCode==EXIT_PROCESS_DEBUG_EVENT){std::printf("Exit code=%lu\n",event.u.ExitProcess.dwExitCode);exited=true;}
        ContinueDebugEvent(event.dwProcessId,event.dwThreadId,next);
        if(exited)break;
    }
    if(!exited)DebugActiveProcessStop(pid);
    CloseHandle(process);return exited?0:6;
}
