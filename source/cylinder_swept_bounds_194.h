// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include "hand_frame.h"
#include <algorithm>
#include <cmath>
namespace bvr {
struct CylinderBounds194 {double lower[3]{},upper[3]{};};
inline bool validCylinderBounds194(const CylinderBounds194& b){
    for(unsigned i=0;i<3;++i)if(!std::isfinite(b.lower[i])||!std::isfinite(b.upper[i])||
        b.lower[i]>b.upper[i]||std::fabs(b.lower[i])>100000||std::fabs(b.upper[i])>100000)return false;
    return true;
}
// Enclose rotations of an ALREADY padded native local AABB. No Newton padding
// is inferred/subtracted. The verified mechanism is a fixed-axis rigid hinge.
inline bool cylinderSweptBounds194(const CylinderBounds194& local,const Matrix& start,
    Vec3 hinge,Vec3 axis,double angle,CylinderBounds194& swept){
    if(!validCylinderBounds194(local)||!rigidMatrix(start)||!finite(hinge)||!finite(axis)||
       !std::isfinite(angle)||angle<0||angle>2||!unit(axis))return false;
    double radius=0,magnitude=1;bool first=true;
    for(unsigned corner=0;corner<8;++corner){
        const double p[3]{corner&1?local.upper[0]:local.lower[0],corner&2?local.upper[1]:local.lower[1],corner&4?local.upper[2]:local.lower[2]};
        double w[3]{};for(unsigned r=0;r<3;++r){w[r]=double(start.m[r*4+3]);for(unsigned c=0;c<3;++c)w[r]+=double(start.m[r*4+c])*p[c];
            if(first)swept.lower[r]=swept.upper[r]=w[r];else{swept.lower[r]=std::min(swept.lower[r],w[r]);swept.upper[r]=std::max(swept.upper[r],w[r]);}
            magnitude=std::max(magnitude,std::fabs(w[r]));}
        const double d[3]{w[0]-hinge.x,w[1]-hinge.y,w[2]-hinge.z};
        const double cross[3]{d[1]*axis.z-d[2]*axis.y,d[2]*axis.x-d[0]*axis.z,d[0]*axis.y-d[1]*axis.x};
        radius=std::max(radius,std::sqrt(cross[0]*cross[0]+cross[1]*cross[1]+cross[2]*cross[2]));first=false;
    }
    const double travel=radius*angle+.001+1e-6*magnitude;
    if(!std::isfinite(travel))return false;
    for(unsigned i=0;i<3;++i){swept.lower[i]-=travel;swept.upper[i]+=travel;}
    return validCylinderBounds194(swept);
}
inline bool cylinderBoundsDisjoint194(const CylinderBounds194& a,const CylinderBounds194& b){
    if(!validCylinderBounds194(a)||!validCylinderBounds194(b))return false;
    for(unsigned i=0;i<3;++i)if(a.lower[i]>b.upper[i]+.001||b.lower[i]>a.upper[i]+.001)return true;
    return false;
}
}
