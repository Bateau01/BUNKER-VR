// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
namespace bvr {
// Explicit isolated-test diagnostic. Records one fault without repairing,
// suppressing or changing it. No handler is installed in ordinary gameplay.
inline LogFunction privateCrashLog=nullptr;
inline volatile LONG privateCrashRecorded=0;
inline LONG CALLBACK privateCrashException(EXCEPTION_POINTERS* error) {
    if(!error||!error->ExceptionRecord||!error->ContextRecord||!privateCrashLog||
       error->ExceptionRecord->ExceptionCode!=EXCEPTION_ACCESS_VIOLATION||
       InterlockedCompareExchange(&privateCrashRecorded,1,0)!=0)return EXCEPTION_CONTINUE_SEARCH;
    const auto& c=*error->ContextRecord;
    privateCrashLog("Private crash: code=%08lx rip=%llx rsp=%llx rcx=%llx rdx=%llx rax=%llx rbx=%llx rdi=%llx rsi=%llx",
        error->ExceptionRecord->ExceptionCode,c.Rip,c.Rsp,c.Rcx,c.Rdx,c.Rax,c.Rbx,c.Rdi,c.Rsi);
    HMODULE faultModule=nullptr;wchar_t faultPath[MAX_PATH]{};
    if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(c.Rip),&faultModule)) {
        GetModuleFileNameW(faultModule,faultPath,MAX_PATH);
        privateCrashLog("Private crash site131: %ls + 0x%llx",faultPath,
            static_cast<unsigned long long>(c.Rip-reinterpret_cast<uintptr_t>(faultModule)));
    }
    for(unsigned i=0;i<error->ExceptionRecord->NumberParameters&&i<EXCEPTION_MAXIMUM_PARAMETERS;++i)
        privateCrashLog("Private crash parameter131: index=%u value=0x%llx",i,
            static_cast<unsigned long long>(error->ExceptionRecord->ExceptionInformation[i]));
    uintptr_t stack[48]{};SIZE_T copied=0;
    if(ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(c.Rsp),stack,sizeof(stack),&copied)&&copied==sizeof(stack))
        for(unsigned i=0;i<48;++i) {
            HMODULE module=nullptr;wchar_t path[MAX_PATH]{};
            if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(stack[i]),&module)) {
                GetModuleFileNameW(module,path,MAX_PATH);
                privateCrashLog("Private crash stack word %u: %ls + 0x%llx",i,path,
                    static_cast<unsigned long long>(stack[i]-reinterpret_cast<uintptr_t>(module)));
            }
        }
    return EXCEPTION_CONTINUE_SEARCH;
}
inline void installPrivateCrashProbe(bool isolated,LogFunction logger) {
    wchar_t flag[4]{};
    if(!isolated||GetEnvironmentVariableW(L"BUNKER_VR_CRASH_PROBE",flag,4)!=1||flag[0]!=L'1')return;
    privateCrashLog=logger;
    if(AddVectoredExceptionHandler(1,privateCrashException))logger("Private one-fault crash capture enabled");
}
}
