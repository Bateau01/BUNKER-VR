// SPDX-License-Identifier: GPL-3.0-or-later
// PRIVATE exact-c214 diagnostic candidate. No production registration/service.
namespace freshContactDepth {
using namespace bvr::convex;
using Get=void* (*)(const void*);using Next=void* (*)(const void*,const void*);
using Read=void (*)(const void*,float*);using Info=void (*)(const void*,void*);
using CCD=int (*)(const void*);using Construct=float* (*)(float*,const float*,const float*);
using Ray=float (*)(const void*,const float*,const float*,float*,int*);
Get first=nullptr,material=nullptr,body0=nullptr,body1=nullptr,world=nullptr,shape=nullptr;
Next next=nullptr;Read matrix=nullptr;Info info=nullptr;CCD ccd=nullptr;Ray ray=nullptr;Construct construct=nullptr;
std::atomic<unsigned> mode{0},inFlight{0};std::atomic<uint64_t> counts[16]{};
uintptr_t moduleBase=0;
constexpr float allowance=.0001f,reach=.126f;
template<class T>T read(const void* p,unsigned offset){T result{};std::memcpy(&result,static_cast<const unsigned char*>(p)+offset,sizeof(result));return result;}
// prepare() writes every field, including the complete material snapshot,
// before an entry is consumed. Only the first 'count' entries are readable.
struct Change {unsigned char* material;float old,value;unsigned char before[0xa0];};
struct Changes {Change items[128];unsigned count=0;};
bool configure(HMODULE module){
    moduleBase=reinterpret_cast<uintptr_t>(module);
    first=symbol<Get>(module,"NewtonContactJointGetFirstContact");next=symbol<Next>(module,"NewtonContactJointGetNextContact");material=symbol<Get>(module,"NewtonContactGetMaterial");
    body0=symbol<Get>(module,"NewtonJointGetBody0");body1=symbol<Get>(module,"NewtonJointGetBody1");world=symbol<Get>(module,"NewtonBodyGetWorld");shape=symbol<Get>(module,"NewtonBodyGetCollision");
    matrix=symbol<Read>(module,"NewtonBodyGetMatrix");info=symbol<Info>(module,"NewtonCollisionGetInfo");ccd=symbol<CCD>(module,"NewtonBodyGetContinuousCollisionMode");
    ray=symbol<Ray>(module,"NewtonCollisionRayCast");construct=reinterpret_cast<Construct>(moduleBase+0xa020);
    return first&&next&&material&&body0&&body1&&world&&shape&&matrix&&info&&ccd&&ray&&construct;
}
bool currentDepth(const void* point,const Pose& source,const Pose& previousSource,const Pose& partner,const Pose& previousPartner,
                  void* partnerShape,float old,float& updated){
    const auto* bytes=static_cast<const unsigned char*>(point);auto* leaf=read<void*>(point,0x30);bool owned=false;
    for(unsigned i=0;i<scopeLeafCount;++i)owned|=leaf==scopeLeaves[i];
    if(!owned||read<void*>(point,0x20)!=precisionBody){++counts[3];return false;}
    alignas(16) unsigned char record[512]{};info(leaf,record);const int kind=read<int>(record,64);
    if(kind!=0&&kind!=6){++counts[3];return false;}
    const float identity[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned i=0;i<16;++i){const float value=read<float>(record,i*4);if(!std::isfinite(value)||std::fabs(value-identity[i])>1e-6f){++counts[3];return false;}}
    nativeVertices::Snapshot cloud;if(!nativeVertices::snapshot(leaf,moduleBase,cloud)||cloud.count>256){++counts[3];return false;}
    float rawNormal[3]{};std::memcpy(rawNormal,bytes+0x10,sizeof(rawNormal));Vec n{rawNormal[0],rawNormal[1],rawNormal[2]};
    const double size=length(n);if(!std::isfinite(size)||size<.99||size>1.01||!std::isfinite(old)||std::fabs(old)>reach){++counts[4];return false;}n=n*(1/size);
    const auto oldPoint=previousSource.point(cloud.support(previousSource.localDirection(-n)));
    const auto pointNow=source.point(cloud.support(source.localDirection(-n)));
    const auto previousPlane=oldPoint+n*(double(old)+allowance);
    const auto acceptedPlane=partner.point(previousPartner.localDirection(previousPlane-previousPartner.origin));
    const auto start=pointNow+n*reach,end=pointNow-n*reach;
    const auto localStart=partner.localDirection(start-partner.origin),localEnd=partner.localDirection(end-partner.origin);
    alignas(16) float a[4]{float(localStart.x),float(localStart.y),float(localStart.z),0};
    alignas(16) float b[4]{float(localEnd.x),float(localEnd.y),float(localEnd.z),0},normal[4]{};int attribute=0;
    ++counts[5];const float fraction=ray(partnerShape,a,b,normal,&attribute);
    if(!std::isfinite(fraction)||fraction<0||fraction>1){++counts[6];return false;}
    auto hitNormal=partner.direction({normal[0],normal[1],normal[2]});const double normalSize=length(hitNormal);
    if(!std::isfinite(normalSize)||normalSize<.99||normalSize>1.01){++counts[6];return false;}hitNormal=hitNormal*(1/normalSize);
    const auto hit=start+(end-start)*fraction;
    // The ray confirms the already accepted feature; it cannot select another
    // parallel surface and manufacture a new contact/phantom barrier.
    if(dot(n,hitNormal)<.99999||std::fabs(dot(n,hit-acceptedPlane))>1e-5){++counts[7];return false;}
    const double depth=dot(n,hit-pointNow)-allowance;
    if(!std::isfinite(depth)||std::fabs(depth)>reach){++counts[4];return false;}
    updated=float(depth);++counts[8];return true;
}
void prepare(void* joint,Changes& changes){
    if(!constraintAdmitted(joint)||!precisionBody||scopePlatform!=1||ccd(precisionBody)!=1){++counts[1];return;}
    auto* source=body0(joint);auto* partner=body1(joint);
    if(source!=precisionBody||!partner||world(source)!=scopeWorld||world(partner)!=scopeWorld){++counts[1];return;}
    auto* otherShape=shape(partner);alignas(16) unsigned char record[512]{};
    if(!otherShape){++counts[2];return;}info(otherShape,record);const int kind=read<int>(record,64);
    if(kind!=0&&kind!=9){++counts[2];return;} // No user-mesh callback or compound extension.
    alignas(16) float now[2][16]{},before[2][16]{};matrix(source,now[0]);matrix(partner,now[1]);
    for(unsigned i=0;i<2;++i)construct(before[i],reinterpret_cast<const float*>(static_cast<unsigned char*>(joint)+0x90+i*16),
        reinterpret_cast<const float*>(static_cast<unsigned char*>(joint)+0x70+i*16));
    Pose current[2],previous[2];
    for(unsigned i=0;i<2;++i)if(!poseFromNewton(now[i],current[i])||!poseFromNewton(before[i],previous[i])){++counts[4];return;}
    bool moved=false;
    for(unsigned i=0;i<2;++i)for(unsigned j=0;j<16;++j)moved|=now[i][j]!=before[i][j];
    if(!moved){++counts[11];return;}
    for(unsigned col=0;col<3;++col)for(unsigned row=0;row<3;++row)
        if(std::fabs(now[1][col*4+row]-before[1][col*4+row])>1e-6f){++counts[2];return;}
    unsigned visited=0;
    for(auto* node=first(joint);node;node=next(joint,node)){
        if(++visited>128){changes.count=0;++counts[10];return;}
        auto* point=static_cast<unsigned char*>(material(node));if(!point){++counts[3];continue;}
        const float old=read<float>(point,0x48);float fresh=0;
        if(!currentDepth(point,current[0],previous[0],current[1],previous[1],otherShape,old,fresh))continue;
        if(changes.count==128){changes.count=0;++counts[10];return;}
        auto& change=changes.items[changes.count];change.material=point;change.old=old;change.value=fresh;
        std::memcpy(change.before,point,sizeof(change.before));
        ++changes.count;
    }
}
}
unsigned freshDepthDerivative(void* joint,void* descriptor){
    const unsigned mode=freshContactDepth::mode.load(std::memory_order_acquire);
    if(!mode)return derivativeOriginal(joint,descriptor);
    freshContactDepth::inFlight.fetch_add(1,std::memory_order_acq_rel);++freshContactDepth::counts[0];
    const auto fp=_mm_getcsr();freshContactDepth::Changes changes;freshContactDepth::prepare(joint,changes);
    if(mode==2)for(unsigned i=0;i<changes.count;++i){auto& change=changes.items[i];std::memcpy(change.material+0x48,&change.value,4);++freshContactDepth::counts[9];}
    _mm_setcsr(fp);
    // Exact6dd50 emits rows through6ddf0 and invokes no user/script callbacks.
    // Its cached material inputs are borrowed exclusively for this current
    // joint's native Jacobian call, never stored beyond the call.
    const auto result=derivativeOriginal(joint,descriptor);
    if(mode==2)for(unsigned i=0;i<changes.count;++i){auto& change=changes.items[i];std::memcpy(change.material+0x48,&change.old,4);
        if(std::memcmp(change.before,change.material,sizeof(change.before)))++freshContactDepth::counts[13];
        else ++freshContactDepth::counts[12];}
    freshContactDepth::inFlight.fetch_sub(1,std::memory_order_acq_rel);return result;
}
