// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "compound_query_filter.h"
#include "convex_distance.h"
namespace bvr {
// Query-only permission to enlarge a passive hand pose. Unknown/contact never
// authorizes the morph; this is not a replacement for Newton solid response.
inline ShapeQuery boundedMorphPair710(QuerySupport support,const void* a,const Matrix& am,
                                     const void* b,const Matrix& bm){
    if(!support||!a||!b||!rigidMatrix(am)||!rigidMatrix(bm))return ShapeQuery::Invalid;
    const auto vertex=[&](const void* shape,const Matrix& pose,convex::Vec direction){
        const double scale=std::max({std::fabs(direction.x),std::fabs(direction.y),std::fabs(direction.z)});
        if(!std::isfinite(scale)||scale==0)return convex::Vec{NAN,NAN,NAN};
        direction=direction*(1./scale);
        float local[4]{},point[4]{};
        for(unsigned axis=0;axis<3;++axis)
            local[axis]=float(pose.m[axis]*direction.x+pose.m[4+axis]*direction.y+pose.m[8+axis]*direction.z);
        support(shape,local,point);
        // Common frame near A avoids feeding large world translations into GJK.
        return convex::Vec{
            double(pose.m[0])*point[0]+double(pose.m[1])*point[1]+double(pose.m[2])*point[2]+(double(pose.m[3])-am.m[3]),
            double(pose.m[4])*point[0]+double(pose.m[5])*point[1]+double(pose.m[6])*point[2]+(double(pose.m[7])-am.m[7]),
            double(pose.m[8])*point[0]+double(pose.m[9])*point[1]+double(pose.m[10])*point[2]+(double(pose.m[11])-am.m[11])};
    };
    const auto distance=convex::distance([&](convex::Vec v){return vertex(a,am,v);},
                                       [&](convex::Vec v){return vertex(b,bm,v);});
    // Native support is float-valued. Leave a conservative clearance band;
    // neither zero-depth contact nor a nonconverged result grants expansion.
    if(distance.state==convex::DistanceState::Separated&&distance.lower>.0001)return ShapeQuery::Clear;
    return ShapeQuery::Invalid;
}
}
