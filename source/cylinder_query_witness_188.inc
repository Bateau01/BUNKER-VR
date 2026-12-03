// SPDX-License-Identifier: GPL-3.0-or-later
// Opt-in paired observation only. Never changes the travel/contact decision.
void observeCylinderQuery188(uint64_t epoch,void* world,void* handShape,const Matrix& hand,
    void* cylinder,const Matrix& part,const NativePenetration& baseline){
    if(!privateInputTiming143()||!baseline.valid||!baseline.hit)return;
    static uint64_t observedEpoch=0;static unsigned captures=0;
    if(observedEpoch!=epoch){observedEpoch=epoch;captures=0;}
    if(captures>=8)return;++captures;
    if(!worldContains(world,0x10,reinterpret_cast<uintptr_t>(handShape))||field<int>(handShape,0x1c)!=7||
       field<void*>(handShape,0x68)!=world)return;
    const auto begin=field<uintptr_t>(handShape,0x128),end=field<uintptr_t>(handShape,0x130),capacity=field<uintptr_t>(handShape,0x138);
    if(!begin||end<begin||capacity<end||((end-begin)%sizeof(void*)||end-begin<24*sizeof(void*)||end-begin>fittedHandPartCapacity229*sizeof(void*)))return;
    void* children[fittedHandPartCapacity229]{};
    const unsigned childCount=unsigned((end-begin)/sizeof(void*));
    for(unsigned i=0;i<childCount;++i){
        children[i]=reinterpret_cast<void**>(begin)[i];
        if(!children[i]||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(children[i]))||
           field<void*>(children[i],0x68)!=world||!field<void*>(children[i],0x118))return;
    }
    const auto query=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
    LARGE_INTEGER start{},middle{},finish{},frequency{};QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&start);
    const auto compound=queryNativePenetration(query,world,handShape,hand,cylinder,part);QueryPerformanceCounter(&middle);
    NativePenetration combined{true,false,0};
    const auto callbacks=cylinderHandQueries167.load();
    for(unsigned i=0;i<childCount;++i){auto* child=children[i];
        const auto hit=queryNativePenetration(query,world,child,hand,cylinder,part);
        if(!hit.valid){combined.valid=false;break;}
        combined.hit=combined.hit||hit.hit;combined.depth=std::max(combined.depth,hit.depth);
    }
    QueryPerformanceCounter(&finish);
    const auto ms=[&](LONGLONG a,LONGLONG b){return frequency.QuadPart?double(b-a)*1000./double(frequency.QuadPart):-1.;};
    log("Private cylinder query pair188: capture=%u valid=%d compoundHit=%d unionHit=%d compoundDepth=%g unionDepth=%g baselineDepth=%g compoundMs=%.6f unionMs=%.6f childCallbacks=%llu",
        captures,compound.valid&&combined.valid,compound.hit,combined.hit,compound.depth,combined.depth,baseline.depth,
        ms(start.QuadPart,middle.QuadPart),ms(middle.QuadPart,finish.QuadPart),
        static_cast<unsigned long long>(cylinderHandQueries167.load()-callbacks));
}
