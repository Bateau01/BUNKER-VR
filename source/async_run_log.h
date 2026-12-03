// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from SOMA VR1.1.1 logging_ji.c: bounded text queue and sole disk writer.
#pragma once
#include <windows.h>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <io.h>
namespace bvr {
class AsyncRunLog {
    struct Record {ULONGLONG tick; DWORD thread; char text[2048];};
    static constexpr unsigned capacity=2048;
    Record queue[capacity]{};
    SRWLOCK lock=SRWLOCK_INIT;
    unsigned readAt=0,count=0;
    std::atomic<bool> enabled{false},stopping{false};
    std::atomic<unsigned long long> dropped{0},written{0};
    std::atomic<bool> diskError{false};
    HANDLE workerHandle=nullptr;
    bool used=false;
    FILE* file=nullptr;
    std::wstring path,archivePrefix;
    size_t bytes=0,limit=4*1024*1024;
    void fail(){diskError.store(true);OutputDebugStringA("Bunker VR log writer failed; gameplay continues\n");}
    bool rotate(size_t incoming){
        if(bytes+incoming<=limit)return true;
        if(std::fflush(file)!=0){fail();return false;}
        for(int index=3;index>=1;--index){
            const auto from=index==1?path:archivePrefix+L"."+std::to_wstring(index-1);
            const auto to=archivePrefix+L"."+std::to_wstring(index);
            const bool ok=index==1?CopyFileW(from.c_str(),to.c_str(),FALSE)!=0:
                MoveFileExW(from.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING)!=0;
            if(!ok&&GetLastError()!=ERROR_FILE_NOT_FOUND){fail();return false;}
        }
        if(_chsize_s(_fileno(file),0)!=0||std::fseek(file,0,SEEK_SET)!=0){fail();return false;}
        bytes=0;return true;
    }
    void write(const char* text){
        if(diskError.load())return;
        // Account for CRLF expansion in the text-mode run stream.
        size_t size=std::strlen(text),diskSize=size;
        for(size_t i=0;i<size;++i)if(text[i]=='\n')++diskSize;
        if(!rotate(diskSize))return;
        if(std::fwrite(text,1,size,file)!=size){fail();return;}
        bytes+=diskSize;
    }
    static DWORD WINAPI entry(void* value){static_cast<AsyncRunLog*>(value)->run();return 0;}
    void run(){
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
        for(;;){
            Record record{};bool got=false,done=false;
            AcquireSRWLockExclusive(&lock);
            if(count){record=queue[readAt];readAt=(readAt+1)%capacity;--count;got=true;}
            done=stopping.load()&&!count;
            ReleaseSRWLockExclusive(&lock);
            if(got){
                char line[2140]{};
                std::snprintf(line,sizeof(line),"[%llu t%lu] %s\n",
                    static_cast<unsigned long long>(record.tick),record.thread,record.text);
                write(line);written.fetch_add(1);
            }
            if(!got||done){
                auto lost=dropped.exchange(0);
                if(lost){char line[160]{};std::snprintf(line,sizeof(line),
                    "[log] %llu records dropped: bounded queue capacity or contention\n",lost);write(line);}
                if(std::fflush(file)!=0)fail();
                if(done)break;
                Sleep(25);
            }
        }
    }
public:
    // No destructor: runtime instance lives in the pinned DLL. Never wait in DllMain.
    bool start(FILE* stream,const std::wstring& name,size_t segmentLimit=4*1024*1024){
        if(used||!stream||name.empty()||segmentLimit<4096)return false;
        used=true;
        file=stream;path=name;limit=segmentLimit;
        // R88l (audit: rotations were named <log>-<tick>.1..3, which the support collector and the log prune
        // (runtime/Bunker-VR-Support.ps1, <log>.N and <stem>-before-<hex>-<n>.log.N) never matched, so they were
        // neither collected nor pruned). Rotations are now <log>.1..3. Rotations a previous process with the same
        // PID left are preserved first as <stem>-before-<stamp>-<n>.log.N (run_log.h's before-copy naming; never
        // overwritten); if that fails, this run keeps the old tick-suffixed names instead of overwriting them.
        archivePrefix=path;
        {
            const auto dot=path.rfind(L".log");
            const std::wstring stem=dot!=std::wstring::npos&&dot+4==path.size()?path.substr(0,dot):path;
            FILETIME now{};GetSystemTimeAsFileTime(&now);
            const auto stamp=(static_cast<unsigned long long>(now.dwHighDateTime)<<32)|now.dwLowDateTime;
            wchar_t hex[17]{};std::swprintf(hex,17,L"%016llx",stamp);
            for(int index=1;index<=3;++index){
                const auto old=path+L"."+std::to_wstring(index);
                if(GetFileAttributesW(old.c_str())==INVALID_FILE_ATTRIBUTES)continue;
                bool preserved=false;
                for(unsigned attempt=0;attempt<256&&!preserved;++attempt){
                    const auto to=stem+L"-before-"+hex+L"-"+std::to_wstring(attempt)+L".log."+std::to_wstring(index);
                    if(MoveFileW(old.c_str(),to.c_str()))preserved=true;
                    else if(GetLastError()!=ERROR_FILE_EXISTS&&GetLastError()!=ERROR_ALREADY_EXISTS)break;
                }
                if(!preserved){archivePrefix=path+L"-"+std::to_wstring(GetTickCount64());break;}
            }
        }
        if(std::fflush(file)!=0)return false;
        auto length=_filelengthi64(_fileno(file));if(length<0)return false;
        bytes=static_cast<size_t>(length);
        workerHandle=CreateThread(nullptr,0,entry,this,0,nullptr);
        if(!workerHandle)return false;
        enabled.store(true,std::memory_order_release);return true;
    }
    bool active()const{return enabled.load(std::memory_order_acquire);}
    bool append(const char* format,va_list args){
        if(!active()||!format)return false;
        Record record{};record.tick=GetTickCount64();record.thread=GetCurrentThreadId();
        const int size=std::vsnprintf(record.text,sizeof(record.text),format,args);
        if(size<0||static_cast<size_t>(size)>=sizeof(record.text)){
            const char tail[]=" [truncated]";
            std::memcpy(record.text+sizeof(record.text)-sizeof(tail),tail,sizeof(tail));
        }
        if(!TryAcquireSRWLockExclusive(&lock)){dropped.fetch_add(1);return true;}
        if(!enabled.load()){ReleaseSRWLockExclusive(&lock);return false;}
        if(count<capacity){queue[(readAt+count)%capacity]=record;++count;}
        else dropped.fetch_add(1);
        ReleaseSRWLockExclusive(&lock);
        return true;
    }
    void print(const char* format,...){va_list args;va_start(args,format);append(format,args);va_end(args);}
    // Caller must stop producers first. Used outside loader lock only.
    bool stop(){
        AcquireSRWLockExclusive(&lock);enabled.store(false);stopping.store(true);ReleaseSRWLockExclusive(&lock);
        if(workerHandle){
            if(WaitForSingleObject(workerHandle,2000)!=WAIT_OBJECT_0)return false;
            CloseHandle(workerHandle);workerHandle=nullptr;
        }
        return !diskError.load();
    }
    unsigned long long recordsWritten()const{return written.load();}
};
}
