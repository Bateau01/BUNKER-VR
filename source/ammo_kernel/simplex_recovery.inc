// SPDX-License-Identifier: GPL-3.0-or-later
#include "owned_native_simplex_seed.h"
// Private fixture-owned candidate. No production body registration service.
namespace ownedSeedRecovery {
std::atomic<unsigned> mode{0};std::atomic<uint64_t> counts[12]{};
int recover(void* context,void** face,const float* guess,int original){
    const unsigned selected=mode.load(std::memory_order_acquire);
    if(!selected||original!=1||!ownedDiscrete::proxy||!observedPairAdmitted||scopePlatform!=1||!geometricDepth||!nativeConstraints)return original;
    using CCD=int (*)(const void*);
    const auto ccd=symbol<CCD>(GetModuleHandleW(L"Newton.dll"),"NewtonBodyGetContinuousCollisionMode");
    if(!ccd||ccd(precisionBody)!=1)return original;
    if(ownedQueryObserver::read<int>(ownedDiscrete::proxy,0xa8)!=1||
        (ownedQueryObserver::read<uint32_t>(ownedDiscrete::proxy,0xd0)&1))return original;
    ++counts[0];ownedQueryObserver::FP fp;
    const auto read=ownedQueryObserver::read<void*>;
    if(read(context,0x28a0)!=ownedDiscrete::proxy||read(context,0x2888)!=precisionBody||
        read(context,0x2880)!=read(ownedDiscrete::proxy,0)||read(ownedDiscrete::proxy,8)!=precisionBody||
        !guess||guess[0]!=0||guess[1]!=0||guess[2]!=0){++counts[1];return original;}
    auto* reference=read(context,0x2898);auto* floating=read(context,0x2890);bool owned=false;
    for(unsigned i=0;i<scopeLeafCount;++i)owned=owned||reference==scopeLeaves[i];
    const auto module=reinterpret_cast<uintptr_t>(GetModuleHandleW(L"Newton.dll"));
    nativeVertices::Snapshot a,b;bvr::convex::Pose relative;
    if(!owned||!nativeVertices::snapshot(reference,module,a)||!nativeVertices::snapshot(floating,module,b)||a.method!=0x69620||b.method!=0x50f30||
        !bvr::convex::poseFromNewton(static_cast<const float*>(context),relative)){++counts[1];return original;}
    ++counts[2];
    const auto supportA=[&](bvr::convex::Vec n){return a.support(n);};
    const auto supportB=[&](bvr::convex::Vec n){return relative.point(b.support(relative.localDirection(n)));};
    const auto proof=ownedNativeSeed::containingTetrahedron(supportA,supportB);
    if(proof.state!=ownedNativeSeed::State::Ready){++counts[3];return original;}++counts[4];
    alignas(16) unsigned char scratch[0x28d0]{};std::memcpy(scratch,context,0x28c4);
    std::array<bvr::convex::Vec,4> rounded{};
    for(unsigned i=0;i<4;++i){
        const auto d=proof.seed[i].difference(),s=proof.seed[i].a+proof.seed[i].b;
        const float difference[4]{float(d.x),float(d.y),float(d.z),0},average[4]{float(s.x),float(s.y),float(s.z),0};
        rounded[i]={difference[0],difference[1],difference[2]};
        std::memcpy(scratch+0x70+i*16,difference,sizeof(difference));std::memcpy(scratch+0xa70+i*16,average,sizeof(average));
    }
    if(ownedNativeSeed::containmentMargin(rounded)<=1e-6){++counts[5];return original;}++counts[6];
    const auto orient=reinterpret_cast<bool (*)(const void*)>(module+0x83720);
    if(!orient(scratch))for(unsigned offset: {0x70u,0xa70u}){
        unsigned char temporary[16];std::memcpy(temporary,scratch+offset+16,16);std::memcpy(scratch+offset+16,scratch+offset+32,16);std::memcpy(scratch+offset+32,temporary,16);
    }
    if(!orient(scratch)){++counts[7];return original;}
    const unsigned tetraCount=4;std::memcpy(scratch+0x2874,&tetraCount,sizeof(tetraCount));
    void* checkedFace=nullptr;const auto valid=updateSimdOriginal(scratch,&checkedFace,guess);
    if(valid!=2){++counts[8];return original;}++counts[9];
    if(selected==1){++counts[10];return original;}
    // Only current simplex value arrays/count change. All native object,
    // matrix, proxy, output, face topology and lifecycle references stay put.
    std::memcpy(static_cast<char*>(context)+0x70,scratch+0x70,64);
    std::memcpy(static_cast<char*>(context)+0xa70,scratch+0xa70,64);
    std::memcpy(static_cast<char*>(context)+0x2874,&tetraCount,sizeof(tetraCount));
    *face=nullptr;++counts[11];return 2;
}
}


