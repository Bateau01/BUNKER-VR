// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../convex_distance.h"
#include <cstdint>
#include <cstring>
namespace nativeVertices {
// PRIVATE exact-build reader, not a stale-pointer validator. Caller supplies a
// CURRENT shape from an executing owned Newton query, after DLL hash admission.
// c214d873...: scalar vtable slot2 is 69620 convex,6f7e0 box,50f30 mesh polygon.
// Evidence: 1.1.0-actual-convex-support-methods.json, native-box-support-and-info,
// native-hull-info-writer; native-support-info-layout-001.json.
// Raw vertices are in INTERNAL collision space. The solver's relative matrix
// already composes shape offsets; DO NOT apply the public support API's offset
// a second time. Each bounded copy dies with this query; no borrowed pointers
// or shape identities are retained. No engine writes, cache or graphics work.
struct Snapshot {
    static constexpr unsigned capacity=512;
    std::array<bvr::convex::Vec,512> points{};
    unsigned count=0;uintptr_t method=0;
    void setPoint(unsigned i,bvr::convex::Vec value){points[i]=value;}
    bvr::convex::Vec support(bvr::convex::Vec d)const{
        if(!count)return {NAN,NAN,NAN};unsigned best=0;
        for(unsigned i=1;i<count;++i)if(bvr::convex::dot(points[i],d)>bvr::convex::dot(points[best],d))best=i;
        return points[best];
    }
};
// CCD copies only count initialized vertices. Trivial slots have no default
// numeric initialization; never read/copy an unused slot. No borrowed storage.
class CompactSnapshot {
    struct Point {double x,y,z;};
    std::array<Point,512> storage;
public:
    static constexpr unsigned capacity=512;
    unsigned count=0;uintptr_t method=0;
    CompactSnapshot() noexcept {} // count/method initialize; slots do not.
    CompactSnapshot(const CompactSnapshot& source) noexcept {assign(source);}
    CompactSnapshot& operator=(const CompactSnapshot& source) noexcept {if(this!=&source)assign(source);return *this;}
    void assign(const CompactSnapshot& source) noexcept {
        count=source.count<=capacity?source.count:0;method=source.method;
        if(count)std::memcpy(storage.data(),source.storage.data(),count*sizeof(Point));
    }
    void setPoint(unsigned i,bvr::convex::Vec value){if(i<capacity)storage[i]={value.x,value.y,value.z};}
    bvr::convex::Vec point(unsigned i)const {
        if(i>=count||i>=capacity)return {NAN,NAN,NAN};
        const auto& p=storage[i];return {p.x,p.y,p.z};
    }
    bvr::convex::Vec support(bvr::convex::Vec d)const {
        if(!count||count>capacity)return {NAN,NAN,NAN};auto best=point(0);
        double bestProjection=bvr::convex::dot(best,d);
        for(unsigned i=1;i<count;++i){
            const auto p=point(i);
            const auto projection=bvr::convex::dot(p,d);
            if(projection>bestProjection){best=p;bestProjection=projection;}
        }
        return best;
    }
};
template<class T>T read(const void* p,unsigned offset){T value;std::memcpy(&value,static_cast<const char*>(p)+offset,sizeof(value));return value;}
template<class Output>inline bool snapshot(const void* shape,uintptr_t module,Output& out){
    out.count=0;out.method=0;if(!shape||!module)return false;
    const auto* table=read<const uintptr_t*>(shape,0);if(!table)return false;
    out.method=table[2]-module;
    if(out.method==0x6f7e0){
        float high[3]{},low[3]{};std::memcpy(high,static_cast<const char*>(shape)+0x140,sizeof(high));std::memcpy(low,static_cast<const char*>(shape)+0x150,sizeof(low));
        for(unsigned i=0;i<3;++i)if(!std::isfinite(high[i])||!std::isfinite(low[i])||low[i]>high[i])return false;
        for(unsigned i=0;i<8;++i)out.setPoint(i,{i&1?high[0]:low[0],i&2?high[1]:low[1],i&4?high[2]:low[2]});out.count=8;return true;
    }
    const char* vertices=nullptr;unsigned count=0;
    if(out.method==0x69620){
        // The actual public hull-info writer50540 copies these fields into
        // record[80] count,record[84] stride16,record[96] borrowed vertex ptr.
        count=read<uint16_t>(shape,0x136);vertices=read<const char*>(shape,0x118);
    }else if(out.method==0x50f30){
        // Current mesh polygon's native support loops count at950 and its
        // clipped localPoly at150, stride16. Not its original mesh vertex pool.
        const int n=read<int>(shape,0x950);if(n<3||n>64)return false;count=unsigned(n);vertices=static_cast<const char*>(shape)+0x150;
    }else return false;
    if(!vertices||count<3||count>Output::capacity)return false;
    for(unsigned i=0;i<count;++i){float p[3]{};std::memcpy(p,vertices+i*16,sizeof(p));const bvr::convex::Vec value{p[0],p[1],p[2]};out.setPoint(i,value);if(!bvr::convex::finite(value))return false;}
    out.count=count;return true;
}
}
