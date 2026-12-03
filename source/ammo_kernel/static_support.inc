// SPDX-License-Identifier: GPL-3.0-or-later
// PRIVATE exact-c214 candidate. Supplement native current compound contacts;
// leave native material/feedback creation and normal/friction emission intact.
namespace staticSupport {
using namespace bvr::convex;
std::atomic<unsigned> mode{0};std::atomic<uint64_t> counts[16]{};
template<class T>T read(const void* p,unsigned at){T x{};std::memcpy(&x,static_cast<const char*>(p)+at,sizeof(x));return x;}
void complete(void* collector,void* proxy,float duration){
    const auto selected=mode.load(std::memory_order_acquire);if(!selected)return;
    ++counts[0];ownedQueryObserver::FP fp;
    if(!collector||!proxy||!ownedRegistry::token.load()||!std::isfinite(duration)||duration<=0||duration>.016666668f)return;
    const auto count=read<uint16_t>(collector,0x28);auto* points=read<unsigned char*>(collector,0x20);
    if(!count||count>16||!points){++counts[2];return;}
    auto* source=read<void*>(collector,0);auto* other=read<void*>(collector,8);
    if(!source||!other||!ownedPairPermission::frame.continuous||ownedPairPermission::frame.trigger||(read<uint32_t>(proxy,0xd0)&1)||!ownedPairPermission::permitted(source,other)){++counts[3];return;}
    ownedRegistry::Scope owner(ownedRegistry::Kind::Body,source);
    if(source!=precisionBody||!scopeWorld||scopePlatform!=1||!scopeLeafCount||scopeLeafCount>16||!angularOwned(source)){++counts[4];return;}
    auto* root=angularShape(source);auto* staticRoot=angularShape(other);
    ownedRegistry::Registry::Read leases(ownedRegistry::registry,ownedRegistry::token.load());
    const auto* lease=leases?leases.body(reinterpret_cast<uintptr_t>(source),reinterpret_cast<uintptr_t>(root)):nullptr;
    if(!lease||lease->childCount!=scopeLeafCount||angularWorld(other)!=scopeWorld||!staticRoot||read<float>(other,0x16c)!=0){++counts[4];return;}
    const auto module=GetModuleHandleW(L"Newton.dll");const auto base=reinterpret_cast<uintptr_t>(module);
    using Motion=void (*)(const void*,float*);using Info=void (*)(const void*,void*);
    using Ray=float (*)(const void*,const float*,const float*,float*,int*);
    const auto matrix=symbol<Motion>(module,"NewtonBodyGetMatrix"),velocity=symbol<Motion>(module,"NewtonBodyGetVelocity"),omega=symbol<Motion>(module,"NewtonBodyGetOmega");
    const auto info=symbol<Info>(module,"NewtonCollisionGetInfo");const auto ray=symbol<Ray>(module,"NewtonCollisionRayCast");
    const auto sleep=symbol<int (*)(const void*)>(module,"NewtonBodyGetSleepState");
    if(!matrix||!velocity||!omega||!info||!ray||!sleep)return;
    if(sleep(source)||!(read<float>(source,0x16c)>0)){++counts[4];return;}
    float linear[4]{},angular[4]{};velocity(other,linear);omega(other,angular);
    for(unsigned i=0;i<3;++i)if(linear[i]!=0||angular[i]!=0){++counts[4];return;}
    alignas(16) unsigned char staticInfo[512]{};info(staticRoot,staticInfo);
    const auto kind=read<int>(staticInfo,64);if(kind!=0&&kind!=9){++counts[4];return;}
    float sourceMatrix[16]{},staticMatrix[16]{};matrix(source,sourceMatrix);matrix(other,staticMatrix);Pose a,b;
    if(!poseFromNewton(sourceMatrix,a)||!poseFromNewton(staticMatrix,b)){++counts[12];return;}
    const Vec normal{read<float>(points,0x10),read<float>(points,0x14),read<float>(points,0x18)};
    if(!finite(normal)||std::fabs(dot(normal,normal)-1)>1e-5){++counts[5];return;}
    for(unsigned i=0;i<count;++i){
        const auto* p=points+80*i;const Vec n{read<float>(p,0x10),read<float>(p,0x14),read<float>(p,0x18)};
        if(read<void*>(p,0x20)!=source||read<void*>(p,0x28)!=other||!lease->hasChild(read<uintptr_t>(p,0x30))||dot(n,normal)<.999999){++counts[5];return;}
    }
    nativeVertices::Snapshot reference;
    if(!nativeVertices::snapshot(read<void*>(points,0x30),base,reference)){++counts[5];return;}
    const auto oldSupport=a.point(reference.support(a.localDirection(-normal)));
    const double oldDepth=read<float>(points,0x48);
    if(!std::isfinite(oldDepth)||std::fabs(oldDepth)>.125){++counts[5];return;}
    const auto accepted=oldSupport+normal*(oldDepth+.0001);
    auto certify=[&](Vec support,int& attribute,Vec& hit)->bool{
        constexpr double reach=.126;
        const auto start=support+normal*reach,end=support-normal*reach;
        const auto ls=b.localDirection(start-b.origin),le=b.localDirection(end-b.origin);
        float from[4]{float(ls.x),float(ls.y),float(ls.z),0},to[4]{float(le.x),float(le.y),float(le.z),0},n[4]{};
        const auto t=ray(staticRoot,from,to,n,&attribute);if(!std::isfinite(t)||t<0||t>1)return false;
        const auto worldNormal=b.direction({n[0],n[1],n[2]});hit=start+(end-start)*t;
        return finite(hit)&&dot(normal,worldNormal)>.999999&&std::fabs(dot(normal,hit-accepted))<=1e-5;
    };
    int acceptedAttribute=0;Vec hit;
    if(!certify(oldSupport,acceptedAttribute,hit)){++counts[5];return;}
    angularPredictOriginal(source,duration,linear,angular);double speed=0,rotation=0;
    if(!angularBound(source,linear,angular,speed,rotation)){++counts[12];return;}
    const double horizon=(speed+rotation)*duration;
    if(!std::isfinite(horizon)||horizon<=0||horizon>.125){++counts[6];return;}
    ++counts[1];alignas(16) unsigned char combined[32*80]{};
    std::memcpy(combined,points,count*80);unsigned total=count;
    const float identity[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned i=0;i<lease->childCount;++i){
        auto* child=reinterpret_cast<void*>(lease->children[i]);alignas(16) unsigned char childInfo[512]{};info(child,childInfo);
        bool identityOffset=true;for(unsigned j=0;j<16;++j)identityOffset&=std::fabs(read<float>(childInfo,j*4)-identity[j])<1e-6f;
        if(!identityOffset)continue;nativeVertices::Snapshot cloud;
        if(!nativeVertices::snapshot(child,base,cloud))continue;
        const auto support=a.point(cloud.support(a.localDirection(-normal)));const double gap=dot(normal,support-hit);
        if(!finite(support)||!std::isfinite(gap)||gap>horizon||gap<-.125)continue;
        int attribute=0;Vec confirmed;if(!certify(support,attribute,confirmed)||attribute!=acceptedAttribute)continue;
        const float depth=float(-dot(normal,support-confirmed)-.0001);bool duplicate=false;
        for(unsigned j=0;j<total;++j){const auto* p=combined+80*j;const Vec q{read<float>(p,0),read<float>(p,4),read<float>(p,8)};
            duplicate|=read<void*>(p,0x30)==child&&length(q-support)<1e-7&&std::fabs(read<float>(p,0x48)-depth)<1e-7;}
        if(duplicate){++counts[8];continue;}
        if(total>=32){++counts[12];return;}auto* p=combined+80*total++;
        std::memcpy(p,points,80);const float xyz[]{float(support.x),float(support.y),float(support.z),1};
        std::memcpy(p,xyz,16);std::memcpy(p+0x30,&child,8);std::memcpy(p+0x48,&depth,4);++counts[7];
    }
    if(total==count){++counts[15];return;}
    if(selected==1){++counts[9];return;}
    const auto result=pruneImpl(scopeWorld,total,combined,16);
    if(!result||result>16){++counts[13];return;}
    std::memcpy(points,combined,result*80);const uint16_t published=uint16_t(result);std::memcpy(static_cast<char*>(collector)+0x28,&published,2);
    ++counts[10];counts[11]+=total-count;counts[14]+=result;
}
}


