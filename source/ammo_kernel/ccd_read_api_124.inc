// SPDX-License-Identifier: GPL-3.0-or-later
// Bind only module functions; never cache a world/body/shape or its data.
// Existing exact DLL hash admission precedes configure. Hook lifetime owns
// this immutable table; clearing requires stopped callbacks and joined workers.
namespace ccdReadApi124 {
using Read=void (*)(const void*,float*);using Predict=void (*)(const void*,float,float*,float*);
using World=void* (*)(const void*);using Ccd=int (*)(const void*);
struct Api {uintptr_t base=0;Read matrix=nullptr,centre=nullptr;Predict predict=nullptr;World world=nullptr;Ccd ccd=nullptr;};
Api table;std::atomic<const Api*> published{nullptr};
template<class T>T resolve(HMODULE module,const char* name){
    T result=nullptr;const auto address=GetProcAddress(module,name);
    static_assert(sizeof(result)==sizeof(address));std::memcpy(&result,&address,sizeof(result));return result;
}
bool configure(HMODULE module){
    Api next;next.base=reinterpret_cast<uintptr_t>(module);if(!next.base)return false;
    next.matrix=resolve<Read>(module,"NewtonBodyGetMatrix");
    next.centre=resolve<Read>(module,"NewtonBodyGetCentreOfMass");
    next.world=resolve<World>(module,"NewtonBodyGetWorld");
    next.ccd=resolve<Ccd>(module,"NewtonBodyGetContinuousCollisionMode");
    next.predict=reinterpret_cast<Predict>(next.base+0x60520);
    if(!next.matrix||!next.centre||!next.world||!next.ccd)return false;
    table=next;published.store(&table,std::memory_order_release);return true;
}
void clear(){published.store(nullptr,std::memory_order_release);table={};}
}
