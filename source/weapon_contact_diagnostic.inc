// SPDX-License-Identifier: GPL-3.0-or-later
// Copied live gun eligibility; no borrowed objects or worker-side queries.
// Registration publishes only after verified assembly construction. Diagnostics remain private.
namespace {
std::atomic<bool> weaponContactAny246{false};
std::atomic<uintptr_t> weaponContactBodies246[26]{};
std::atomic<uintptr_t> weaponContactRaw246[26]{};
std::atomic<uintptr_t> freeSolverHandRaw[2]{};
std::atomic<uintptr_t> weaponContactWorlds246[26]{};
std::atomic<uint32_t> weaponContactSeen246[32]{};
bool weaponContactTrace246(){
    static const bool enabled=[](){wchar_t test[4]{},trace[4]{};
        return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)==1&&test[0]==L'1'&&
            GetEnvironmentVariableW(L"BUNKER_VR_GUN_CARRIER_CONTACT_TRACE",trace,4)==1&&trace[0]==L'1';}();
    return enabled;
}
void registerWeaponContact246(unsigned kind,bool source,unsigned part,void* world,void* wrapper,void* raw){
    const unsigned index=(source?20:kind==1?10:0)+part;
    if(index>=26)return;
    weaponContactWorlds246[index].store(reinterpret_cast<uintptr_t>(world));
    weaponContactBodies246[index].store(reinterpret_cast<uintptr_t>(wrapper));
    weaponContactRaw246[index].store(reinterpret_cast<uintptr_t>(raw));
    weaponContactAny246.store(true);
}
void retireWeaponContact246(void* world,const void* raw){
    for(unsigned i=0;i<26;++i)if(weaponContactWorlds246[i].load()==reinterpret_cast<uintptr_t>(world)&&
        (!raw||weaponContactBodies246[i].load()==reinterpret_cast<uintptr_t>(raw))){
        weaponContactRaw246[i].store(0);weaponContactBodies246[i].store(0);weaponContactWorlds246[i].store(0);
    }
    bool any=false;for(const auto& row:weaponContactRaw246)any=any||row.load()!=0;
    weaponContactAny246.store(any);
}
// Only registered, native-owned offered source bodies. The caller has already
// validated current broadphase/world membership; no cached pointer is read.
int offeredWeaponPart655(void* world,const void* wrapper,const void* raw){
    for(unsigned i=20;i<26;++i)
        if(weaponContactWorlds246[i].load()==reinterpret_cast<uintptr_t>(world)&&
           weaponContactBodies246[i].load()==reinterpret_cast<uintptr_t>(wrapper)&&
           weaponContactRaw246[i].load()==reinterpret_cast<uintptr_t>(raw))return int(i-20);
    return -1;
}
bool offeredWeaponWorld655(void* world){
    for(unsigned i=20;i<26;++i)
        if(weaponContactWorlds246[i].load()==reinterpret_cast<uintptr_t>(world)&&
           weaponContactBodies246[i].load()!=0)return true;
    return false;
}
void traceWeaponContact246(const void* first,const void* second,int accepted){
    if(!accepted||!weaponContactTrace246())return;
    unsigned a=31,b=31;
    for(unsigned i=0;i<26;++i){const auto raw=weaponContactBodies246[i].load();
        if(raw&&raw==reinterpret_cast<uintptr_t>(first))a=i;
        if(raw&&raw==reinterpret_cast<uintptr_t>(second))b=i;
    }
    if(a==31&&b==31)return;
    if(a>b)std::swap(a,b);
    const uint32_t bit=uint32_t(1)<<b;
    if(!(weaponContactSeen246[a].fetch_or(bit)&bit)&&log)
        log("Gun contact246: accepted pair=%u,%u raw=%p,%p",a,b,first,second);
}
}
