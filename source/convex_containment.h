// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "convex_distance.h"
#include <vector>
namespace bvr::convex {
// The upper bound is the distance to an actual convex combination of hull
// vertices. It can certify containment without assuming visitor polygons are
// planar. An unconverged lower bound never certifies inclusion by itself.
inline bool pointWithinHull(const std::vector<Vec>& vertices,Vec point,double tolerance,double& upper){
    if(vertices.size()<4||vertices.size()>256||!finite(point)||!std::isfinite(tolerance)||tolerance<=0)return false;
    for(const auto p:vertices)if(!finite(p))return false;
    const auto support=[&](Vec direction){
        Vec selected=vertices.front();double maximum=dot(selected,direction);
        for(const auto p:vertices){const auto value=dot(p,direction);if(value>maximum){maximum=value;selected=p;}}
        return selected;
    };
    const auto result=distance([&](Vec){return point;},support,Options{1e-10,1e-10,128});
    upper=result.upper;
    return result.state!=DistanceState::Invalid&&std::isfinite(upper)&&upper<=tolerance;
}
}
