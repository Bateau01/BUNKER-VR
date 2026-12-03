// SPDX-License-Identifier: GPL-3.0-or-later
#include "startup_gate.h"
#include <winternl.h>

namespace bvr {
namespace {
template<class T> bool read(HANDLE process,uintptr_t address,T& value) {
    SIZE_T count=0;
    return ReadProcessMemory(process,reinterpret_cast<const void*>(address),&value,sizeof(value),&count) && count==sizeof(value);
}
}
StartupGate::~StartupGate() {
    // Failed startup has no gameplay or saves. Do not strand a spinning child
    // or allow an uncertain partially installed bridge to enter the game.
    if(!completed) {TerminateProcess(process,ERROR_DLL_INIT_FAILED);WaitForSingleObject(process,5000);}
}
bool StartupGate::writeCode(const unsigned char* bytes) {
    DWORD previous=0,ignored=0;SIZE_T count=0;
    void* destination=reinterpret_cast<void*>(entry);
    if(!VirtualProtectEx(process,destination,2,PAGE_EXECUTE_READWRITE,&previous)) return false;
    bool written=WriteProcessMemory(process,destination,bytes,2,&count) && count==2;
    bool restored=VirtualProtectEx(process,destination,2,previous,&ignored)!=FALSE;
    bool flushed=FlushInstructionCache(process,destination,2)!=FALSE;
    return written && restored && flushed;
}
bool StartupGate::arm() {
    using Query=NTSTATUS (NTAPI*)(HANDLE,PROCESSINFOCLASS,PVOID,ULONG,PULONG);
    auto query=reinterpret_cast<Query>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryInformationProcess")));
    PROCESS_BASIC_INFORMATION info{};ULONG count=0;
    if(!query || query(process,ProcessBasicInformation,&info,sizeof(info),&count)<0 || !info.PebBaseAddress) return false;
    // Windows x64 PEB ImageBaseAddress. This private offset is not trusted on
    // its own: check remote PE architecture, bounds and committed image pages.
    uintptr_t image=0;
    if(!read(process,reinterpret_cast<uintptr_t>(info.PebBaseAddress)+0x10,image)) return false;
    IMAGE_DOS_HEADER dos{};IMAGE_NT_HEADERS64 pe{};
    if(!read(process,image,dos) || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<0 || dos.e_lfanew>0x100000) return false;
    if(!read(process,image+dos.e_lfanew,pe) || pe.Signature!=IMAGE_NT_SIGNATURE || pe.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 || pe.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC) return false;
    auto rva=pe.OptionalHeader.AddressOfEntryPoint;
    if(rva<pe.OptionalHeader.SizeOfHeaders || rva>=pe.OptionalHeader.SizeOfImage-2) return false;
    entry=image+rva;
    MEMORY_BASIC_INFORMATION region{};
    if(!VirtualQueryEx(process,reinterpret_cast<void*>(entry),&region,sizeof(region)) || region.Type!=MEM_IMAGE || region.State!=MEM_COMMIT || region.AllocationBase!=reinterpret_cast<void*>(image)) return false;
    if(!read(process,entry,original)) return false;
    const unsigned char loop[2]={0xeb,0xfe};
    if(!writeCode(loop)) return false;
    armed=true;
    if(ResumeThread(thread)==DWORD(-1)) return false;
    suspended=false;
    return true;
}
bool StartupGate::waitAtEntry(DWORD timeoutMilliseconds) {
    if(!armed || suspended) return false;
    ULONGLONG deadline=GetTickCount64()+timeoutMilliseconds;
    do {
        if(WaitForSingleObject(process,0)==WAIT_OBJECT_0) return false;
        if(SuspendThread(thread)==DWORD(-1)) return false;
        suspended=true;
        CONTEXT context{};context.ContextFlags=CONTEXT_CONTROL;
        if(!GetThreadContext(thread,&context)) return false;
        // Leave the main thread suspended at an instruction boundary outside
        // the loader lock. Remote LoadLibrary can now run without a race.
        if(context.Rip==entry) return true;
        if(ResumeThread(thread)==DWORD(-1)) return false;
        suspended=false;
        Sleep(10);
    } while(GetTickCount64()<deadline);
    return false;
}
bool StartupGate::release() {
    if(!armed || !suspended || !writeCode(original)) return false;
    armed=false;
    if(ResumeThread(thread)==DWORD(-1)) return false;
    suspended=false;completed=true;
    return true;
}
}
