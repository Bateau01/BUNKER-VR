// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <windows.h>
#include <cwchar>
#include <cstdint>

namespace bvr {
// One naturally aligned, atomic model + component mask per hand. No engine
// objects, paths or device serials cross the boundary.
struct ControllerModelSession {
    HANDLE mapping=nullptr;
    volatile LONG64* hands=nullptr;
    ControllerModelSession()=default;
    ControllerModelSession(const ControllerModelSession&)=delete;
    ~ControllerModelSession(){
        if(hands)UnmapViewOfFile(const_cast<LONG64*>(hands));
        if(mapping)CloseHandle(mapping);
    }
    bool open(DWORD pid,bool create){
        if(hands)return true;
        wchar_t name[80]{};
        std::swprintf(name,80,L"Local\\BunkerVR_ControllerHints_1_%lu",pid);
        mapping=create?CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,16,name):
                       OpenFileMappingW(FILE_MAP_WRITE,FALSE,name);
        if(!mapping)return false;
        hands=static_cast<volatile LONG64*>(MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,16));
        if(!hands){CloseHandle(mapping);mapping=nullptr;}
        return hands!=nullptr;
    }
    unsigned model(unsigned side,unsigned part) const{
        if(!hands||side>=2||part>=32)return 0;
        const auto value=uint64_t(InterlockedCompareExchange64(hands+side,0,0));
        return (uint32_t(value)&(1u<<part))?unsigned(value>>32):0;
    }
    void publish(unsigned side,uint32_t model,uint32_t mask){
        InterlockedExchange64(hands+side,static_cast<LONG64>((uint64_t(model)<<32)|mask));
    }
};
}
