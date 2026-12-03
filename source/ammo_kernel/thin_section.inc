// SPDX-License-Identifier: GPL-3.0-or-later
// PRIVATE c214 numerical bridge for the verified882b0 fallback only.
// The native 3.90625mm step can cross an entire thin convex child. Obtain an
// authentic native section just inside that child, then map it to the plane
// the caller requested. The caller's existing projection maps it back onto
// its original accepted contact plane. No body, shape or caller input writes.
#include <cfloat>
namespace ownedThinSection {
std::atomic<unsigned> mode{0};std::atomic<uint64_t> counts[20]{};
bool compatible=false;

bool configure(unsigned char* base){
    const unsigned char call[]{0xff,0x90,0xe8,0,0,0};
    compatible=base&&!std::memcmp(base+0x88474,call,6)&&!std::memcmp(base+0x887b2,call,6)&&!std::memcmp(base+0x857ee,call,6)&&!std::memcmp(base+0x883d0,call,6)&&!std::memcmp(base+0x88722,call,6);
    return compatible;
}
uintptr_t adjust(Section original,void* shape,const float* n,const float* p,float* output,uintptr_t result,uintptr_t caller){
    const auto selected=mode.load(std::memory_order_acquire);if(!selected)return result;
    ++counts[0];if(uint32_t(result)){++counts[2];return result;}
    const auto* input=ownedSectionProbe::input;
    if(!compatible||!candidateManifoldScope||!observedPairAdmitted||!input||!input->valid||currentSectionContext!=input->scratch.context){++counts[17];return result;}
    const auto module=reinterpret_cast<uintptr_t>(GetModuleHandleW(L"Newton.dll"));
    const auto rva=caller-module;
    const bool boundary=rva==0x883d6||rva==0x88728;
    if(boundary&&!ownedNeighborhood::owners(*input,true)){++counts[18];return result;}
    if(!boundary&&rva!=0x8847a&&rva!=0x887b8&&rva!=0x857f4){++counts[3];return result;}
    ++counts[1];ownedQueryObserver::FP fp;
    void* reference=nullptr;void* floating=nullptr;
    std::memcpy(&reference,input->scratch.context+0x2898,8);std::memcpy(&floating,input->scratch.context+0x2890,8);
    const auto* cloud=shape==reference?&input->reference:shape==floating?&input->floating:nullptr;
    if(!cloud||!cloud->count||cloud->count>128||!n||!p||!output){++counts[4];return result;}
    double norm=0,projection=0,lo=INFINITY,hi=-INFINITY,maxima[3]{};
    for(unsigned j=0;j<3;++j){
        if(!std::isfinite(n[j])||!std::isfinite(p[j])){++counts[4];return result;}
        norm+=double(n[j])*n[j];projection+=double(n[j])*p[j];
    }
    if(!std::isfinite(norm)||std::fabs(norm-1)>1e-5){++counts[4];return result;}
    for(unsigned i=0;i<cloud->count;++i){
        const auto x=cloud->point(i);const double a[]{x.x,x.y,x.z};double d=0;
        for(unsigned j=0;j<3;++j){if(!std::isfinite(a[j])){++counts[4];return result;}d+=double(n[j])*a[j];maxima[j]=std::max(maxima[j],std::fabs(a[j]));}
        lo=std::min(lo,d);hi=std::max(hi,d);
    }
    const double width=hi-lo,step=.00390625*norm;
    double sum=0;for(unsigned j=0;j<3;++j)sum+=std::fabs(double(n[j]))*(maxima[j]+std::fabs(double(p[j])));
    // Conservative error bound for two XYZ float dot products, subtraction
    // and round-trip point coordinates. Native8f60 uses three components.
    constexpr double u=double(FLT_EPSILON)*.5,gamma=(16*u)/(1-16*u);
    const double error=gamma*sum+double(FLT_MIN)*16;
    if(!std::isfinite(width)||!std::isfinite(error)||width<=0||error<=0||error*8>=width){++counts[6];return result;}
    double target=0;
    if(boundary){
        // Original zero section at a support boundary. Retry only inside its
        // computed float roundoff interval; do not use the native3.9mmfallback
        // to replace a contact footprint on a tapered child.
        const double lowDistance=std::fabs(projection-lo),highDistance=std::fabs(projection-hi);
        if(std::min(lowDistance,highDistance)>error*4){++counts[5];return result;}
        target=lowDistance<=highDistance?lo+error*2:hi-error*2;
    }else{
        if(width>=step||projection<=hi||std::fabs(projection-(lo+step))>error*4){++counts[5];return result;}
        constexpr double precisionScale=100.;
        target=lo+std::max(error*2,std::min(width*.5,step/precisionScale));
    }
    alignas(16) float point[4]{p[0],p[1],p[2],p[3]},scratch[256*4]{},published[256*4]{};
    for(unsigned j=0;j<3;++j)point[j]=float(double(p[j])+n[j]*(target-projection)/norm);
    double actual=0;for(unsigned j=0;j<3;++j)actual+=double(n[j])*point[j];
    if(!std::isfinite(actual)||actual<=lo+error*.5||actual>=hi-error*.5){++counts[6];return result;}
    const auto count=uint32_t(original(shape,n,point,scratch));
    if(!count){++counts[7];return result;}
    if(count>256){++counts[8];return result;}
    double maximum=0;
    for(unsigned i=0;i<count;++i){
        double d=0;for(unsigned j=0;j<3;++j){const auto x=scratch[i*4+j];if(!std::isfinite(x)){++counts[8];return result;}d+=double(n[j])*x;}
        if(std::fabs(d-actual)>error*4){++counts[15];return result;}
        for(unsigned j=0;j<3;++j)published[i*4+j]=float(double(scratch[i*4+j])+n[j]*(projection-actual)/norm);
        published[i*4+3]=scratch[i*4+3];double mapped=0;
        for(unsigned j=0;j<3;++j){if(!std::isfinite(published[i*4+j])){++counts[8];return result;}mapped+=double(n[j])*published[i*4+j];}
        maximum=std::max(maximum,std::fabs(mapped-projection));
    }
    if(maximum>error*8){++counts[16];return result;}
    ++counts[9];++counts[boundary?14:rva==0x887b8?13:12];

    if(selected==1){++counts[10];return result;}
    std::memcpy(output,published,count*16);++counts[11];return count;
}
}




