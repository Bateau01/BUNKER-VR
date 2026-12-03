// SPDX-License-Identifier: GPL-3.0-or-later
#include "bunker_native_addresses.h"
#include "script_type_id.h"
#include <MinHook.h>
#include <atomic>
#include <cstring>
namespace bvr {
namespace {
using TypeId=uint32_t (*)(void*,void*);
TypeId original=nullptr;
LogFunction logger=nullptr;
std::atomic<unsigned> recovered{0},unresolved{0};
unsigned lastRecovered=0,lastUnresolved=0;
uint32_t resolve(void* engine,void* datatype,bool count) {
    const uint32_t result=original(engine,datatype);
    if(result!=UINT32_MAX)return result;
    // The verified native contention branch returns its pre-lock cached ID.
    // Retry only after a real object type has acquired a valid cached ID.
    // Keep invalid primitives and the special function-definition type intact.
    void* type=nullptr;
    std::memcpy(&type,static_cast<unsigned char*>(datatype)+8,sizeof(type));
    if(!type||type==static_cast<unsigned char*>(engine)+0x270)return result;
    uint32_t cached=UINT32_MAX;
    std::memcpy(&cached,static_cast<unsigned char*>(type)+0x2c,sizeof(cached));
    if(cached==UINT32_MAX)return result;
    const uint32_t retry=original(engine,datatype);
    if(count)(retry==UINT32_MAX?unresolved:recovered).fetch_add(1,std::memory_order_relaxed);
    return retry;
}
uint32_t typeId(void* engine,void* datatype){return resolve(engine,datatype,true);}
}
bool prepareScriptTypeIdRepair(uintptr_t base,LogFunction log) {
    logger=log;
    void* address=reinterpret_cast<void*>(base+bvr::retail::script_engine_type_id);
    return MH_CreateHook(address,reinterpret_cast<void*>(typeId),reinterpret_cast<void**>(&original))==MH_OK &&
        MH_QueueEnableHook(address)==MH_OK;
}
uint32_t probeNativeScriptTypeId(void* engine,void* datatype,bool repair) {
    return repair?resolve(engine,datatype,false):original(engine,datatype);
}
void flushScriptTypeIdRepairs() {
    const unsigned good=recovered.load(std::memory_order_relaxed),bad=unresolved.load(std::memory_order_relaxed);
    if(logger&&(good!=lastRecovered||bad!=lastUnresolved)) {
        logger("Native type-ID registration retry: recovered=%u unresolved=%u",good,bad);
        lastRecovered=good;lastUnresolved=bad;
    }
}
}
