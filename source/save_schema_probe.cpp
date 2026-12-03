// SPDX-License-Identifier: GPL-3.0-or-later
#include "bunker_native_addresses.h"
#include "save_schema_probe.h"
#include "script_type_id.h"
#include <MinHook.h>
#include <cstring>
#include <atomic>
#include <new>
namespace bvr {
namespace {
using Writer=void (*)(void*,void*,void*,void*);
using Classifier=void (*)(void*,uint32_t,void**,uint32_t*);
using PropertyType=uint32_t (*)(void*,unsigned);
Writer originalWriter=nullptr;
Classifier originalClassifier=nullptr;
PropertyType originalPropertyType=nullptr;
using WriteLock=void (*)(void*);
WriteLock originalWriteLock=nullptr;
LogFunction log=nullptr;
struct TypeRace {
    alignas(16) unsigned char engine[0x1700]{};
    alignas(16) unsigned char type[64]{},data[64]{};
    HANDLE reached=nullptr,proceed=nullptr,semaphore=nullptr;
    uint32_t result=0;
    bool repair=false;
};
std::atomic<TypeRace*> race{nullptr};
bool raceAttempted=false;
void writeLock(void* lock) {
    auto* fixture=race.load(std::memory_order_acquire);
    if(fixture&&lock==fixture->engine+0x1648) {
        SetEvent(fixture->reached);
        WaitForSingleObject(fixture->proceed,5000);
    }
    originalWriteLock(lock);
}
bool typeRaceProbe(bool repair) {
    // The real engine and all registered types remain untouched. Only the
    // verified fields read on the contested-cache path exist in this fixture.
    auto* fixture=new(std::nothrow) TypeRace;
    if(!fixture){log("Private type-ID race: allocation failed");return false;}
    fixture->repair=repair;
    static_assert(sizeof(CRITICAL_SECTION)==0x28,"Native AngelScript lock layout");
    auto* lock=reinterpret_cast<CRITICAL_SECTION*>(fixture->engine+0x1648);
    InitializeCriticalSection(lock);
    fixture->semaphore=CreateSemaphoreW(nullptr,10,10,nullptr);
    fixture->reached=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    fixture->proceed=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    auto cleanup=[&] {
        if(fixture->reached)CloseHandle(fixture->reached);
        if(fixture->proceed)CloseHandle(fixture->proceed);
        if(fixture->semaphore)CloseHandle(fixture->semaphore);
        DeleteCriticalSection(lock);delete fixture;
    };
    if(!fixture->semaphore||!fixture->reached||!fixture->proceed){cleanup();log("Private type-ID race: handles failed");return false;}
    std::memcpy(fixture->engine+0x1670,&fixture->semaphore,sizeof(fixture->semaphore));
    const uint32_t invalid=UINT32_MAX,flags=0x40,registered=0x100004a9;
    std::memcpy(fixture->type+0x2c,&invalid,4);
    std::memcpy(fixture->type+0x30,&flags,4);
    void* type=fixture->type;std::memcpy(fixture->data+8,&type,sizeof(type));
    race.store(fixture,std::memory_order_release);
    HANDLE worker=CreateThread(nullptr,0,[](void* raw)->DWORD {
        auto* item=static_cast<TypeRace*>(raw);
        item->result=probeNativeScriptTypeId(item->engine,item->data,item->repair);return 0;
    },fixture,0,nullptr);
    if(!worker){race.store(nullptr,std::memory_order_release);cleanup();log("Private type-ID race: thread failed");return false;}
    const bool observed=WaitForSingleObject(fixture->reached,5000)==WAIT_OBJECT_0;
    // Simulate the winner publishing while this contender is at the lock.
    std::memcpy(fixture->type+0x2c,&registered,4);
    SetEvent(fixture->proceed);
    const bool joined=WaitForSingleObject(worker,5000)==WAIT_OBJECT_0;
    CloseHandle(worker);
    if(!joined) {
        // Do not free memory/handles that an unexpected live worker could use.
        // The bounded private-process runner will retire the entire fixture.
        log("Private type-ID race: worker timeout; fixture retained");return false;
    }
    race.store(nullptr,std::memory_order_release);
    const uint32_t cached=probeNativeScriptTypeId(fixture->engine,fixture->data,repair);
    alignas(16) unsigned char invalidData[64]{};
    const uint32_t invalidToken=0xdead;
    std::memcpy(invalidData,&invalidToken,4);
    const bool invalidPreserved=probeNativeScriptTypeId(fixture->engine,invalidData,repair)==invalid;
    const bool passed=observed&&fixture->result==(repair?registered:invalid)&&cached==registered&&invalidPreserved;
    log("Private type-ID race: repair=%d observed=%d returned=0x%08x cached=0x%08x invalidPreserved=%d passed=%d",
        repair,observed,fixture->result,cached,invalidPreserved,passed);
    cleanup();
    return passed;
}
struct Observation {
    void* serializer=nullptr;
    void* object=nullptr;
    uint32_t type=0,index=0;
    uint64_t serial=0;
    uintptr_t engine=0,lookup=0,primitiveSize=0,propertyType=0;
};
thread_local Observation current{};
thread_local uint64_t sequence=0;
thread_local unsigned rows=0;
struct Event {
    Observation observation{};
    DWORD thread=0;
    uint32_t handle=0;
    bool classification=false;
    char name[128]{};
    std::atomic<bool> ready{false};
};
constexpr unsigned capacity=8192;
Event events[capacity];
std::atomic<unsigned> written{0};
unsigned consumed=0;
bool overflowReported=false;
void record(bool classification,const char* name=nullptr,uint32_t handle=0) {
    const unsigned index=written.fetch_add(1,std::memory_order_relaxed);
    if(index>=capacity)return;
    auto& event=events[index];
    event.observation=current;event.thread=GetCurrentThreadId();
    event.classification=classification;event.handle=handle;
    if(name)std::memcpy(event.name,name,sizeof(event.name));
    event.ready.store(true,std::memory_order_release);
}
template<class T>T method(void* object,unsigned offset) {
    uintptr_t table=0,address=0;
    std::memcpy(&table,object,sizeof(table));
    std::memcpy(&address,reinterpret_cast<void*>(table+offset),sizeof(address));
    return reinterpret_cast<T>(address);
}
void writer(void* serializer,void* object,void* output,void* references) {
    const auto saved=current;
    current={};
    // Inspect names only. GetPropertyTypeId is NOT passive: it can lazily
    // register a type. The propertyType hook observes the original call below
    // instead of warming the cache before the native writer reaches it.
    const unsigned count=method<unsigned (*)(void*)>(object,0x28)(object);
    if(rows<2048&&count<4096)for(unsigned index=0;index<count;++index) {
        const char* name=method<const char* (*)(void*,unsigned)>(object,0x38)(object,index);
        if(!name||std::strcmp(name,"mvRandomItemDrops"))continue;
        current={serializer,object,0,index,0};
        uintptr_t objectTable=0;
        std::memcpy(&objectTable,object,sizeof(objectTable));
        std::memcpy(&current.propertyType,reinterpret_cast<const void*>(objectTable+0x30),sizeof(current.propertyType));
        // Identify the actual registry used by each worker, without invoking
        // either lookup. These slots are verified in the native classifier.
        std::memcpy(&current.engine,static_cast<const unsigned char*>(serializer)+0x98,sizeof(current.engine));
        if(current.engine) {
            uintptr_t table=0;
            std::memcpy(&table,reinterpret_cast<const void*>(current.engine),sizeof(table));
            std::memcpy(&current.lookup,reinterpret_cast<const void*>(table+0x1c8),sizeof(current.lookup));
            std::memcpy(&current.primitiveSize,reinterpret_cast<const void*>(table+0x1e0),sizeof(current.primitiveSize));
        }
        break;
    }
    originalWriter(serializer,object,output,references);
    current=saved;
}
uint32_t propertyType(void* object,unsigned index) {
    const uint32_t type=originalPropertyType(object,index);
    if(rows<2048&&current.object==object&&current.index==index) {
        current.type=type;current.serial=++sequence;
        record(false);++rows;
    }
    return type;
}
void classifier(void* serializer,uint32_t type,void** result,uint32_t* handle) {
    originalClassifier(serializer,type,result,handle);
    if(rows>=2048||!current.serial||serializer!=current.serializer||type!=current.type)return;
    // Returned native type descriptor begins with its MSVC string, as used by
    // the stock mismatch diagnostic. Copy only bounded text while it is live.
    char name[128]{};
    if(result&&*result) {
        uint64_t length=0,capacity=0;
        const auto* value=static_cast<const unsigned char*>(*result);
        std::memcpy(&length,value+16,sizeof(length));
        std::memcpy(&capacity,value+24,sizeof(capacity));
        if(length<sizeof(name)&&capacity>=length) {
            const char* text=reinterpret_cast<const char*>(value);
            if(capacity>15)std::memcpy(&text,value,sizeof(text));
            if(text)std::memcpy(name,text,static_cast<size_t>(length));
        }
    }
    record(true,name,handle?*handle:0);
    ++rows;
}
}
void flushSaveSchemaProbe() {
    if(!log)return;
    if(!raceAttempted){raceAttempted=true;if(typeRaceProbe(false))typeRaceProbe(true);}
    const auto count=written.load(std::memory_order_relaxed);
    // The graphics owner drains copied values only. Worker threads neither
    // acquire the runtime log lock nor perform file I/O while serializing.
    while(consumed<count&&consumed<capacity) {
        const auto& event=events[consumed];
        if(!event.ready.load(std::memory_order_acquire))break;
        const auto& item=event.observation;
        if(event.classification)
            log("Save schema classification: thread=%lu sample=%llu type=0x%08x class=%s handle=%u",
                event.thread,static_cast<unsigned long long>(item.serial),item.type,event.name,event.handle);
        else {
            log("Save schema property: thread=%lu sample=%llu object=%p serializer=%p index=%u type=0x%08x",
                event.thread,static_cast<unsigned long long>(item.serial),item.object,item.serializer,item.index,item.type);
            log("Save schema engine: thread=%lu sample=%llu engine=%p lookup=%p primitiveSize=%p propertyType=%p",
                event.thread,static_cast<unsigned long long>(item.serial),reinterpret_cast<void*>(item.engine),
                reinterpret_cast<void*>(item.lookup),reinterpret_cast<void*>(item.primitiveSize),reinterpret_cast<void*>(item.propertyType));
        }
        ++consumed;
    }
    if(count>capacity&&!overflowReported){overflowReported=true;log("Save schema diagnostic overflow: incomplete");}
}
bool prepareSaveSchemaProbe(uintptr_t base,LogFunction logger) {
    wchar_t option[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)!=1||option[0]!=L'1'||
       GetEnvironmentVariableW(L"BUNKER_VR_SAVE_SCHEMA_PROBE",option,4)!=1||option[0]!=L'1')return true;
    log=logger;
    auto writerAddress=reinterpret_cast<void*>(base+bvr::retail::save_object_writer);
    auto classifierAddress=reinterpret_cast<void*>(base+bvr::retail::save_property_classifier);
    auto propertyAddress=reinterpret_cast<void*>(base+bvr::retail::script_object_property_type_id);
    auto lockAddress=reinterpret_cast<void*>(base+bvr::retail::script_engine_write_lock);
    if(MH_CreateHook(writerAddress,reinterpret_cast<void*>(writer),reinterpret_cast<void**>(&originalWriter))!=MH_OK||
       MH_CreateHook(classifierAddress,reinterpret_cast<void*>(classifier),reinterpret_cast<void**>(&originalClassifier))!=MH_OK||
       MH_CreateHook(propertyAddress,reinterpret_cast<void*>(propertyType),reinterpret_cast<void**>(&originalPropertyType))!=MH_OK||
       MH_CreateHook(lockAddress,reinterpret_cast<void*>(writeLock),reinterpret_cast<void**>(&originalWriteLock))!=MH_OK||
       MH_QueueEnableHook(writerAddress)!=MH_OK||MH_QueueEnableHook(classifierAddress)!=MH_OK||
       MH_QueueEnableHook(propertyAddress)!=MH_OK||MH_QueueEnableHook(lockAddress)!=MH_OK)return false;
    log("Private read-only save schema diagnostic enabled; image=%p",reinterpret_cast<void*>(base));
    return true;
}
}
