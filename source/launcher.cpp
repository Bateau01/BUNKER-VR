// SPDX-License-Identifier: GPL-3.0-or-later
// Launches only the verified Bunker executable. Never searches for arbitrary
// injection targets and never terminates a pre-existing game process.
#include "win_util.h"
#include "target_profile.generated.h"
#include "startup_gate.h"
#include "isolated_configuration.h"
#include "controller_model_export.h"
#include <tlhelp32.h>
#include <cstdio>
#include <cwchar>
#include <cstring>
#include <vector>
#include <string>

namespace {
struct Handle {
    HANDLE value=nullptr;
    ~Handle(){if(value && value!=INVALID_HANDLE_VALUE) CloseHandle(value);}
    Handle()=default;explicit Handle(HANDLE h):value(h){}
    Handle(const Handle&)=delete;Handle& operator=(const Handle&)=delete;
};
bool samePath(const std::wstring& a,const std::wstring& b) {return _wcsicmp(a.c_str(),b.c_str())==0;}
uintptr_t remoteModule(DWORD pid,const std::wstring& path,bool basenameOnly=false) {
    for(unsigned attempt=0;attempt<50;++attempt) {
        Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid));
        if(snapshot.value!=INVALID_HANDLE_VALUE) {
            MODULEENTRY32W entry{};entry.dwSize=sizeof(entry);
            if(Module32FirstW(snapshot.value,&entry)) do {
                if(samePath(basenameOnly?entry.szModule:entry.szExePath,path)) return reinterpret_cast<uintptr_t>(entry.modBaseAddr);
            } while(Module32NextW(snapshot.value,&entry));
        }
        Sleep(20);
    }
    return 0;
}
DWORD gameProcess(const std::wstring& executable) {
    Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));
    if(snapshot.value==INVALID_HANDLE_VALUE) return DWORD(-1);
    PROCESSENTRY32W entry{};entry.dwSize=sizeof(entry);
    if(Process32FirstW(snapshot.value,&entry)) do {
        if(_wcsicmp(entry.szExeFile,L"AmnesiaTheBunker.exe")!=0) continue;
        Handle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,entry.th32ProcessID));
        wchar_t path[32768];DWORD size=32768;
        if(!process.value || !QueryFullProcessImageNameW(process.value,0,path,&size)) return DWORD(-1);
        if(samePath(executable,path)) return entry.th32ProcessID;
    } while(Process32NextW(snapshot.value,&entry));
    return 0;
}
bool remoteCall(HANDLE process,uintptr_t function,void* argument,DWORD& exitCode) {
    Handle thread(CreateRemoteThread(process,nullptr,0,reinterpret_cast<LPTHREAD_START_ROUTINE>(function),argument,0,nullptr));
    if(!thread.value) return false;
    if(WaitForSingleObject(thread.value,30000)!=WAIT_OBJECT_0) return false;
    if(!GetExitCodeThread(thread.value,&exitCode)) return false;
    std::printf("Remote startup stage result: 0x%08lx\n",exitCode);
    return true;
}
bool inject(HANDLE process,DWORD pid,const std::wstring& dll) {
    HMODULE local=LoadLibraryExW(dll.c_str(),nullptr,DONT_RESOLVE_DLL_REFERENCES);
    if(!local) return false;
    FARPROC start=GetProcAddress(local,"BvrStart");
    uintptr_t startOffset=start?reinterpret_cast<uintptr_t>(start)-reinterpret_cast<uintptr_t>(local):0;
    FreeLibrary(local);if(!startOffset) return false;
    FARPROC load=GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"LoadLibraryW");
    HMODULE owner=nullptr;
    if(!load || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(load),&owner)) return false;
    std::wstring ownerPath=bvr::modulePath(owner);auto slash=ownerPath.find_last_of(L"\\/");
    uintptr_t remoteOwner=remoteModule(pid,ownerPath.substr(slash+1),true);
    if(!remoteOwner) return false;
    uintptr_t remoteLoad=remoteOwner+reinterpret_cast<uintptr_t>(load)-reinterpret_cast<uintptr_t>(owner);
    SIZE_T length=(dll.size()+1)*sizeof(wchar_t),written=0;
    void* remote=VirtualAllocEx(process,nullptr,length,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!remote) return false;
    if(!WriteProcessMemory(process,remote,dll.c_str(),length,&written) || written!=length) {VirtualFreeEx(process,remote,0,MEM_RELEASE);return false;}
    DWORD result=0;
    // On timeout keep the parameter allocated until the owned child exits;
    // freeing memory still in use by its loader thread would race the loader.
    if(!remoteCall(process,remoteLoad,remote,result)) return false;
    VirtualFreeEx(process,remote,0,MEM_RELEASE);
    uintptr_t remoteDll=remoteModule(pid,dll);
    if(!remoteDll) return false; // LoadLibraryW's 64-bit HMODULE is not its DWORD thread exit code.
    return remoteCall(process,remoteDll+startOffset,nullptr,result) && result==1;
}
int fail(const wchar_t* text,DWORD error=0) {
    std::fwprintf(stderr,L"%ls\n",text);
    if(error) std::fwprintf(stderr,L"%ls (%lu)\n",bvr::systemError(error).c_str(),error);
    return 1;
}
// Read-only desktop mode query for the launch-time settings calibration
// (SOMA SOMA-VR-Settings.ps1 Get-SomaVrMonitorSize parity). Monitor order is
// EnumDisplayMonitors order, as Windows.Forms Screen.AllScreens; -1 = primary.
// Prints "<width> <height> <refresh> <device>" in physical pixels.
struct MonitorList {std::vector<std::wstring> names;int primary=-1;};
BOOL CALLBACK collectMonitor(HMONITOR monitor,HDC,LPRECT,LPARAM data) {
    auto& list=*reinterpret_cast<MonitorList*>(data);
    MONITORINFOEXW info{};info.cbSize=sizeof(info);
    if(GetMonitorInfoW(monitor,&info)){
        if(info.dwFlags&MONITORINFOF_PRIMARY)list.primary=int(list.names.size());
        list.names.emplace_back(info.szDevice);
    }
    return TRUE;
}
int displayMode(const wchar_t* argument) {
    wchar_t* end=nullptr;const long index=std::wcstol(argument,&end,10);
    if(!end||*end)return fail(L"Invalid monitor index. Use -1 for primary, or a zero-based monitor index.");
    MonitorList list;EnumDisplayMonitors(nullptr,nullptr,collectMonitor,reinterpret_cast<LPARAM>(&list));
    const long selected=index==-1?list.primary:index;
    if(index<-1||selected<0||selected>=long(list.names.size()))return fail(L"Invalid monitor index. Use -1 for primary, or a zero-based monitor index.");
    DEVMODEW mode{};mode.dmSize=sizeof(mode);
    if(!EnumDisplaySettingsW(list.names[selected].c_str(),ENUM_CURRENT_SETTINGS,&mode)||mode.dmPelsWidth<640||mode.dmPelsHeight<480)
        return fail(L"Cannot determine the selected monitor pixel resolution. No settings changed.");
    std::wprintf(L"%lu %lu %lu %ls\n",mode.dmPelsWidth,mode.dmPelsHeight,mode.dmDisplayFrequency,list.names[selected].c_str());
    return 0;
}
}
int wmain(int argc,wchar_t** argv) {
    if(argc==5&&!std::wcscmp(argv[1],L"--watch-controller-models"))
        return bvr::controller_model::watch(argv[2],argv[3],std::wcstoul(argv[4],nullptr,10));
    if(argc==4&&!std::wcscmp(argv[1],L"--controller-models"))
        return bvr::controller_model::run(argv[2],argv[3]);
    if(argc==3&&!std::wcscmp(argv[1],L"--display-mode"))return displayMode(argv[2]);
    if(argc!=3 || (std::wcscmp(argv[1],L"--check") && std::wcscmp(argv[1],L"--launch") && std::wcscmp(argv[1],L"--launch-testrange") && std::wcscmp(argv[1],L"--launch-trailer") && std::wcscmp(argv[1],L"--isolated-launch") && std::wcscmp(argv[1],L"--test-launch") && std::wcscmp(argv[1],L"--stop-vr") &&
       std::wcscmp(argv[1],L"--suspend-vr") && std::wcscmp(argv[1],L"--resume-vr"))) {
        std::fwprintf(stderr,L"Usage: bunker_vr_launcher --check|--launch|--launch-testrange|--launch-trailer|--isolated-launch|--test-launch|--stop-vr|--suspend-vr|--resume-vr <game directory>\n");return 2;
    }
    wchar_t full[32768];DWORD length=GetFullPathNameW(argv[2],32768,full,nullptr);
    if(!length || length>=32768) return fail(L"Invalid game directory");
    std::wstring game=full;
    while(game.size()>3 && (game.back()==L'\\' || game.back()==L'/')) game.pop_back();
    std::wstring executable=game+L"\\AmnesiaTheBunker.exe";
    std::wstring directory=bvr::parentPath(bvr::modulePath(nullptr));
    std::wstring dll=directory+L"\\bunker_vr.dll",loader=directory+L"\\openxr_loader.dll";
    if(bvr::sha256File(executable)!=bvr::targetSha256) return fail(L"This executable does not match the analyzed Bunker build. Launch cancelled.");
    if(GetFileAttributesW(dll.c_str())==INVALID_FILE_ATTRIBUTES || GetFileAttributesW(loader.c_str())==INVALID_FILE_ATTRIBUTES) return fail(L"The VR runtime or OpenXR loader is missing beside the launcher.");
    DWORD existing=gameProcess(executable);
    const bool stop=!std::wcscmp(argv[1],L"--stop-vr"),suspend=!std::wcscmp(argv[1],L"--suspend-vr"),resume=!std::wcscmp(argv[1],L"--resume-vr");
    if(stop||suspend||resume) {
        if(!existing || existing==DWORD(-1)) return fail(L"No accessible verified Bunker process is running.");
        uintptr_t remote=remoteModule(existing,dll);
        if(!remote) return fail(L"This Bunker process does not contain this launcher's VR module.");
        HMODULE local=LoadLibraryExW(dll.c_str(),nullptr,DONT_RESOLVE_DLL_REFERENCES);
        if(!local) return fail(L"Cannot inspect the VR module.");
        FARPROC entry=GetProcAddress(local,stop?"BvrStop":"BvrSuspendPresentation");
        uintptr_t offset=entry?reinterpret_cast<uintptr_t>(entry)-reinterpret_cast<uintptr_t>(local):0;
        FreeLibrary(local);if(!offset) return fail(L"The VR module does not support this control.");
        Handle process(OpenProcess(PROCESS_CREATE_THREAD|PROCESS_QUERY_INFORMATION|PROCESS_VM_OPERATION|PROCESS_VM_WRITE|PROCESS_VM_READ,FALSE,existing));
        DWORD result=0;
        if(!process.value || !remoteCall(process.value,remote+offset,reinterpret_cast<void*>(suspend?uintptr_t{1}:uintptr_t{0}),result) || result!=1) return fail(L"Could not request VR state change.");
        std::puts(stop?"VR shutdown requested; the game remains running.":suspend?"VR presentation suspension requested.":"VR presentation resume requested.");return 0;
    }
    if(existing) return fail(L"Bunker is already running. Close it normally before launching VR.");
    std::wprintf(L"Executable verified. Runtime: %ls\n",dll.c_str());
    if(!std::wcscmp(argv[1],L"--check")) return 0;
    // R88l (audit: a normal launch inherited every BUNKER_VR_* variable of the calling environment, and the DLL
    // enables its private test, probe and trailer paths from the environment alone). A normal player launch
    // (--launch, --launch-testrange, --launch-trailer) removes every BUNKER_VR_* variable from the environment the
    // game inherits, except BUNKER_VR_PERF_PROFILE (the supported troubleshooting profile, which
    // Launch-Bunker-VR-Profile.cmd sets explicitly) and BUNKER_VR_LOG_DIR (the runtime log folder). BUNKER_VR_GAMEPLAY and (trailer only) BUNKER_VR_TRAILER are set
    // again below by this launcher. Test and isolated launches keep their own rules (isolated refuses any).
    if(!std::wcscmp(argv[1],L"--launch")||!std::wcscmp(argv[1],L"--launch-testrange")||!std::wcscmp(argv[1],L"--launch-trailer")) {
        LPWCH variables=GetEnvironmentStringsW();
        if(!variables)return fail(L"Could not inspect the launch environment",GetLastError());
        std::vector<std::wstring> names;
        for(const wchar_t* entry=variables;*entry;entry+=std::wcslen(entry)+1){
            if(_wcsnicmp(entry,L"BUNKER_VR_",10)!=0)continue;
            const wchar_t* equals=std::wcschr(entry,L'=');
            std::wstring name=equals?std::wstring(entry,equals):std::wstring(entry);
            // BUNKER_VR_LOG_DIR (R88l): the log folder chosen for a protected install; no private path.
            if(_wcsicmp(name.c_str(),L"BUNKER_VR_PERF_PROFILE")!=0&&_wcsicmp(name.c_str(),L"BUNKER_VR_LOG_DIR")!=0)names.push_back(name);
        }
        FreeEnvironmentStringsW(variables);
        for(const auto& name:names)
            if(!SetEnvironmentVariableW(name.c_str(),nullptr)&&GetLastError()!=ERROR_ENVVAR_NOT_FOUND)
                return fail(L"Could not clear an inherited BUNKER_VR diagnostic variable",GetLastError());
        if(!names.empty())std::wprintf(L"Cleared %u inherited BUNKER_VR diagnostic variable(s) for a normal launch.\n",unsigned(names.size()));
    }
    std::wstring command=L"\""+executable+L"\"";
    // VR test range: the game's own -cfg option selects the test range init
    // (separate BunkerVR_TestRange profile, test-range start map). Bunker
    // splits its command line at every '-', so the program name is given
    // bare (no install path) to keep a hyphenated path from being parsed.
    if(!std::wcscmp(argv[1],L"--launch-testrange")) {
        if(GetFileAttributesW((game+L"\\BunkerVR\\testrange_init.xml").c_str())==INVALID_FILE_ATTRIBUTES ||
           GetFileAttributesW((game+L"\\maps\\bunker_vr_testrange\\bunker_vr_testrange.hpm").c_str())==INVALID_FILE_ATTRIBUTES)
            return fail(L"The VR test range is not installed.");
        command=L"AmnesiaTheBunker.exe -cfg BunkerVR/testrange_init.xml";
    }
    // R88e: the developer's private announcement-trailer session. Its init (own BunkerVR_Trailer profile,
    // soldier_quarters start map) and shortcut are never installed by the setup; without them this refuses.
    if(!std::wcscmp(argv[1],L"--launch-trailer")) {
        if(GetFileAttributesW((game+L"\\BunkerVR\\trailer_init.xml").c_str())==INVALID_FILE_ATTRIBUTES)
            return fail(L"The private trailer scene is not installed.");
        if(!SetEnvironmentVariableW(L"BUNKER_VR_TRAILER",L"1"))return fail(L"Could not mark the trailer session",GetLastError());
        command=L"AmnesiaTheBunker.exe -cfg BunkerVR/trailer_init.xml";
    }
    const bool testLaunch=!std::wcscmp(argv[1],L"--test-launch");
    const bool isolatedLaunch=!std::wcscmp(argv[1],L"--isolated-launch");
    if((testLaunch||isolatedLaunch) && !bvr::isolatedTestConfiguration(game))
        return fail(L"Background tests require a prepared isolated game copy.");
    if(isolatedLaunch) {
        // Normal presentation/input startup, without inherited test overrides.
        // Do not silently accept an environment that could invalidate evidence.
        LPWCH variables=GetEnvironmentStringsW();
        if(!variables)return fail(L"Could not inspect isolated launch environment",GetLastError());
        bool clean=true;
        for(const wchar_t* entry=variables;*entry;entry+=std::wcslen(entry)+1)
            if(_wcsnicmp(entry,L"BUNKER_VR_",10)==0)clean=false;
        FreeEnvironmentStringsW(variables);
        if(!clean)return fail(L"Isolated normal launch requires an environment without BUNKER_VR diagnostic overrides.");
        if(!SetEnvironmentVariableW(L"BUNKER_VR_ISOLATED_PROFILE",L"1"))
            return fail(L"Could not isolate cloud operations",GetLastError());
    }
    if(!testLaunch && !SetEnvironmentVariableW(L"BUNKER_VR_GAMEPLAY",L"1"))
        return fail(L"Could not enable VR gameplay",GetLastError());
    // Steam's normal per-process application identity. This does not bypass
    // Steam initialization, ownership checks, or modify global environment.
#if !defined(BUNKER_VR_EPIC)
    if(!SetEnvironmentVariableW(L"SteamAppId",L"1944430") || !SetEnvironmentVariableW(L"SteamGameId",L"1944430")) return fail(L"Could not set child Steam identity",GetLastError());
#endif
    STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
    // A private Windows desktop keeps game focus, input capture and windows
    // separate from the user's interactive desktop. Never SwitchDesktop.
    struct TestDesktop { HDESK value=nullptr; ~TestDesktop(){if(value)CloseDesktop(value);} } testDesktop;
    wchar_t desktopName[96]{};
    if(testLaunch||isolatedLaunch) {
        std::swprintf(desktopName,96,L"BunkerVRAutomation_%lu",GetCurrentProcessId());
        testDesktop.value=CreateDesktopW(desktopName,nullptr,nullptr,0,GENERIC_ALL,nullptr);
        if(!testDesktop.value)return fail(L"Could not create an isolated test desktop",GetLastError());
        si.lpDesktop=desktopName;si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
        if(testLaunch&&!SetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",L"1"))return fail(L"Cannot set test mode",GetLastError());
    }
    if(!CreateProcessW(executable.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_SUSPENDED,nullptr,game.c_str(),&si,&pi)) return fail(L"Could not start Bunker",GetLastError());
    Handle process(pi.hProcess),thread(pi.hThread);
    bvr::StartupGate gate(pi.hProcess,pi.hThread);
    if(!gate.arm() || !gate.waitAtEntry(15000)) return fail(L"Could not safely hold Bunker before script initialization. This startup child will close.",GetLastError());
    if(!inject(pi.hProcess,pi.dwProcessId,dll)) {
        DWORD error=GetLastError();
        return fail(L"VR startup failed before gameplay. This startup child will close; inspect runtime logs.",error);
    }
    if(!gate.release()) return fail(L"Could not release the verified startup gate. This startup child will close.",GetLastError());
    std::wprintf(L"Bunker VR process started: %lu\n",pi.dwProcessId);
    return 0;
}
