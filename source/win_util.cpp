// SPDX-License-Identifier: GPL-3.0-or-later
#include "win_util.h"
#include <bcrypt.h>
#include <vector>
#include <cstdio>
namespace bvr {
std::wstring modulePath(HMODULE module) {
    std::vector<wchar_t> buffer(32768);
    DWORD size=GetModuleFileNameW(module,buffer.data(),static_cast<DWORD>(buffer.size()));
    return size && size<buffer.size()?std::wstring(buffer.data(),size):std::wstring{};
}
std::wstring parentPath(const std::wstring& path) {auto at=path.find_last_of(L"\\/");return at==std::wstring::npos?std::wstring{}:path.substr(0,at);}
std::wstring systemError(DWORD error) {
    wchar_t* message=nullptr;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER|FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,nullptr,error,0,reinterpret_cast<wchar_t*>(&message),0,nullptr);
    std::wstring result=message?message:L"Unknown system error";if(message) LocalFree(message);return result;
}
std::string sha256File(const std::wstring& path) {
    HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(file==INVALID_HANDLE_VALUE) return {};
    BCRYPT_ALG_HANDLE algorithm=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;
    std::string output;
    if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0) {
        DWORD objectSize=0,bytes=0;
        if(BCryptGetProperty(algorithm,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&objectSize),sizeof(objectSize),&bytes,0)>=0 && objectSize && objectSize<1024*1024) {
            std::vector<unsigned char> object(objectSize),buffer(65536);
            if(BCryptCreateHash(algorithm,&hash,object.data(),objectSize,nullptr,0,0)>=0) {
                bool ok=true;
                for(;;) {DWORD read=0;if(!ReadFile(file,buffer.data(),static_cast<DWORD>(buffer.size()),&read,nullptr)) {ok=false;break;}
                    if(!read) break;if(BCryptHashData(hash,buffer.data(),read,0)<0) {ok=false;break;}}
                unsigned char digest[32];
                if(ok && BCryptFinishHash(hash,digest,sizeof(digest),0)>=0) {char text[65];for(unsigned i=0;i<32;++i) std::snprintf(text+i*2,3,"%02x",digest[i]);output=text;}
                BCryptDestroyHash(hash);
            }
        }
        BCryptCloseAlgorithmProvider(algorithm,0);
    }
    CloseHandle(file);return output;
}
}
