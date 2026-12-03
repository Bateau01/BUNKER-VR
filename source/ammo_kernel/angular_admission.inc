// SPDX-License-Identifier: GPL-3.0-or-later
// Private current-fixture admission parity; not a production registry.
namespace ownedAngularAdmission {
std::atomic<unsigned> mode{0},step{0},used{0};std::atomic<uint64_t> counts[20]{};
void admit(unsigned kind,void* other,float delta){
    ++counts[kind?1:0];const auto selected=mode.load(std::memory_order_acquire);if(!selected)return;
    ownedQueryObserver::FP fp;
    if(!(angularMode.load(std::memory_order_acquire)&1)||!precisionBody||!other||other==precisionBody||!angularOwned(precisionBody)||angularWorld(other)!=scopeWorld){++counts[2];return;}
    if(!std::isfinite(delta)||delta<=0||delta>.016666668f){++counts[3];return;}
    using Sleep=int (*)(const void*);const auto sleep=symbol<Sleep>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetSleepState");
    if(!sleep||sleep(precisionBody)){++counts[4];return;}
    float mass=0,x=0,y=0,z=0;angularMass(other,&mass,&x,&y,&z);
    if(!std::isfinite(mass)||mass<0||(kind==1&&mass==0)){++counts[5];return;}
    alignas(16) float v[4]{},w[4]{};angularPredictOriginal(precisionBody,delta,v,w);double linear=0,rotation=0;
    const auto shape=angularShape(precisionBody);const float minimum=shape?angularField<float>(shape,0x74):0;
    if(!angularBound(precisionBody,v,w,linear,rotation)||!std::isfinite(minimum)||minimum<=.001f||minimum>=.03f){++counts[6];return;}
    if(rotation<=0||(rotation+(combinedPointMotion.load(std::memory_order_acquire)?linear:0))*delta<=.25*minimum){++counts[7];return;}
    ++counts[8];angularLock(scopeWorld);const auto flags=angularField<uint32_t>(precisionBody,0x1ec);
    if(flags&0x100){angularUnlock(scopeWorld);++counts[9];return;}
    if(selected==1){angularUnlock(scopeWorld);++counts[10];return;}
    const auto changed=flags|0x100;std::memcpy(static_cast<unsigned char*>(precisionBody)+0x1ec,&changed,sizeof(changed));angularUnlock(scopeWorld);
    ++counts[11];++counts[kind?13:12];
}
void cache(void* collector,void* proxy,void* contact,int count,uintptr_t caller){
    if(!mode.load(std::memory_order_acquire)||count<=0||!collector||!proxy||!contact)return;
    const auto rva=caller-reinterpret_cast<uintptr_t>(GetModuleHandleW(L"Newton.dll"));
    // Full exact native cache caller set. RDX is current collector and R8 is
    // current workspace; its body fields are NOT initialized yet.
    if(rva!=0x3cf28&&rva!=0x3d0c8&&rva!=0x3cde1&&rva!=0x3ce91&&rva!=0x3d260&&rva!=0x3d350){++counts[14];return;}
    if(angularField<int>(proxy,0xa8)!=1||(angularField<uint32_t>(proxy,0xd0)&1)){++counts[16];return;}
    auto* a=freshContactDepth::body0(contact);auto* b=freshContactDepth::body1(contact);
    if((a!=precisionBody&&(ownedRoleMode.load()!=2||b!=precisionBody))||!b||angularField<void*>(collector,0x10)!=contact||
        !((angularField<void*>(collector,0)==a&&angularField<void*>(collector,8)==b)||(angularField<void*>(collector,0)==b&&angularField<void*>(collector,8)==a))||
        !referenceContactsOwned(contact)){++counts[15];return;}
    admit(0,a==precisionBody?b:a,angularField<float>(proxy,0xa0));
}
void pair(void* world,void* proxy,unsigned count,float delta){
    completeAngularPair(world,proxy,count,delta);
    if(!mode.load(std::memory_order_acquire)||!observedPairAdmitted||world!=scopeWorld||!proxy||!count||count>128||!angularField<int>(proxy,0xa8))return;
    admit(1,angularField<void*>(proxy,angularField<void*>(proxy,0)==precisionBody?8:0),delta);
}
}





