// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "convex_distance.h"
#include <algorithm>
#include <cmath>

namespace bvr::convex {
// Current-call numeric geometry only. Normal points from partner to reference.
// This intentionally supports a finite planar partner face containing the
// complete reference projection. Edges, small faces and curved contacts reject.
struct PlaneVertexContact {Vec point{};double depth=0;};
enum class EnvelopeState {Ready,Invalid,NoFace,OutsideFace,Capacity,Depth};
struct PlaneEnvelope {
    EnvelopeState state=EnvelopeState::Invalid;
    Vec normal{};
    PlaneVertexContact points[64]{};unsigned count=0;
};
namespace envelopeDetail {
struct Point {double x=0,y=0,height=0;Vec world{};};
inline double turn(const Point& a,const Point& b,const Point& c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
}
inline PlaneEnvelope planeEnvelope(const Vec* reference,unsigned referenceCount,const Vec* partner,
                                  unsigned partnerCount,Vec normal,unsigned capacity){
    PlaneEnvelope result;
    if(!reference||!partner||!referenceCount||referenceCount>64||partnerCount<3||partnerCount>64||
       !finite(normal)||std::fabs(length(normal)-1)>1e-5)return result;
    for(unsigned i=0;i<referenceCount;++i)if(!finite(reference[i]))return result;
    for(unsigned i=0;i<partnerCount;++i)if(!finite(partner[i]))return result;
    double height=-INFINITY,extent=0;Vec origin=partner[0];
    for(unsigned i=0;i<partnerCount;++i){height=std::max(height,dot(normal,partner[i]-origin));extent=std::max(extent,length(partner[i]-origin));}
    // Input normals/poses come through float4 operations. A fixed sub-micron
    // height test can turn one true rectangular face into a single vertex.
    // This bound only finds candidates; exact coplanarity/support certification
    // below prevents it from merging close but distinct faces.
    const double rounding=std::max(1e-12,16.*1.1920928955078125e-7*extent);
    Vec possible[64]{};unsigned possibleCount=0;
    for(unsigned i=0;i<partnerCount;++i)if(height-dot(normal,partner[i]-origin)<=rounding)possible[possibleCount++]=partner[i];
    result.state=EnvelopeState::NoFace;if(possibleCount<3)return result;
    unsigned edge=1;double distance=0;
    for(unsigned i=1;i<possibleCount;++i){const auto delta=possible[i]-possible[0];const auto squared=dot(delta,delta);if(squared>distance){distance=squared;edge=i;}}
    Vec fitted{};double area=0;
    for(unsigned i=1;i<possibleCount;++i){const auto value=envelopeDetail::cross(possible[edge]-possible[0],possible[i]-possible[0]);const auto squared=dot(value,value);if(squared>area){area=squared;fitted=value;}}
    if(area<1e-24)return result;
    fitted=fitted*(1/std::sqrt(area));if(dot(fitted,normal)<0)fitted=-fitted;
    if(dot(fitted,normal)<.999999999)return result;
    const double planar=1e-10*std::max(extent,.001);
    for(unsigned i=0;i<possibleCount;++i)if(std::fabs(dot(fitted,possible[i]-possible[0]))>planar)return result;
    for(unsigned i=0;i<partnerCount;++i)if(dot(fitted,partner[i]-possible[0])>planar)return result;
    normal=fitted;origin=possible[0];height=0;result.normal=normal;
    const Vec seed=std::fabs(normal.x)<.8?Vec{1,0,0}:Vec{0,1,0};
    auto u=envelopeDetail::cross(normal,seed);u=u*(1/length(u));const auto v=envelopeDetail::cross(normal,u);
    envelopeDetail::Point face[64]{},hull[128]{};unsigned count=0;
    for(unsigned i=0;i<possibleCount;++i){
        const auto relative=possible[i]-origin;
        face[count++]={dot(relative,u),dot(relative,v),0,possible[i]};
    }
    result.state=EnvelopeState::NoFace;if(count<3)return result;
    std::sort(face,face+count,[](const auto& a,const auto& b){return a.x<b.x||(a.x==b.x&&a.y<b.y);});
    unsigned used=0;
    for(unsigned i=0;i<count;++i){while(used>=2&&envelopeDetail::turn(hull[used-2],hull[used-1],face[i])<=1e-14)--used;hull[used++]=face[i];}
    const unsigned lower=used;
    for(unsigned i=count-1;i>0;--i){while(used>lower&&envelopeDetail::turn(hull[used-2],hull[used-1],face[i-1])<=1e-14)--used;hull[used++]=face[i-1];}
    if(used<4)return result;--used;
    // All potential features must belong to the actual finite support face.
    // A tiny inward guard deliberately rejects uncertain edge ownership.
    envelopeDetail::Point candidates[64]{};unsigned candidateCount=0;
    for(unsigned i=0;i<referenceCount;++i){
        const auto relative=reference[i]-origin;
        const envelopeDetail::Point p{dot(relative,u),dot(relative,v),dot(relative,normal)-height,reference[i]};
        for(unsigned j=0;j<used;++j){
            const auto& a=hull[j];const auto& b=hull[(j+1)%used];
            const double edge=std::hypot(b.x-a.x,b.y-a.y);
            if(edge<=1e-12||envelopeDetail::turn(a,b,p)<edge*1e-7){result.state=EnvelopeState::OutsideFace;return result;}
        }
        if(p.height<-.125||p.height>.1249){result.state=EnvelopeState::Depth;return result;}
        unsigned same=0;
        while(same<candidateCount&&std::hypot(candidates[same].x-p.x,candidates[same].y-p.y)>1e-8)++same;
        if(same==candidateCount)candidates[candidateCount++]=p;
        else if(p.height<candidates[same].height)candidates[same]=p;
    }
    if(candidateCount>capacity){result.state=EnvelopeState::Capacity;return result;}
    for(unsigned i=0;i<candidateCount;++i){
        const auto& p=candidates[i];result.points[i]={p.world-normal*p.height,-p.height-.0001};
    }
    result.count=candidateCount;result.state=EnvelopeState::Ready;return result;
}
}
