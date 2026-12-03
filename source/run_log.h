// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <windows.h>
#include <cstdio>
#include <cwchar>
#include <string>
#include <io.h>
#include <fcntl.h>
namespace bvr {
inline FILE* openRunLog(const std::wstring& directory,DWORD pid) {
    wchar_t name[100]{};std::swprintf(name,100,L"\\bunker-vr-%lu.log",pid);
    const std::wstring current=directory+name;
    HANDLE file=CreateFileW(current.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE&&(GetLastError()==ERROR_FILE_EXISTS||GetLastError()==ERROR_ALREADY_EXISTS)) {
        FILETIME now{};GetSystemTimeAsFileTime(&now);
        const auto stamp=(static_cast<unsigned long long>(now.dwHighDateTime)<<32)|now.dwLowDateTime;
        // MoveFile refuses to overwrite an archive. If preservation fails,
        // startup fails instead of truncating somebody's previous evidence.
        bool preserved=false;
        for(unsigned attempt=0;attempt<256;++attempt){
            std::swprintf(name,100,L"\\bunker-vr-%lu-before-%016llx-%u.log",pid,stamp,attempt);
            if(MoveFileW(current.c_str(),(directory+name).c_str())){preserved=true;break;}
            const auto error=GetLastError();
            if(error!=ERROR_FILE_EXISTS&&error!=ERROR_ALREADY_EXISTS)return nullptr;
        }
        if(!preserved)return nullptr;
        file=CreateFileW(current.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    }
    if(file==INVALID_HANDLE_VALUE)return nullptr;
    const int descriptor=_open_osfhandle(reinterpret_cast<intptr_t>(file),_O_WRONLY|_O_TEXT);
    if(descriptor<0){CloseHandle(file);return nullptr;}
    FILE* stream=_fdopen(descriptor,"w");
    if(!stream)_close(descriptor);
    return stream;
}
}
