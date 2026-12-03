// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
#include <limits>
namespace bvr {
using NativeSliceCleanup=unsigned (*)(void*,int,const float*,float*);
// For explicitly owned small-contact geometry only. Caller must establish
// lifecycle/thread identity and scope; this is never a global Newton setting.
// Evidence/limits: audit/plan-1.1.0/small-slice-cleanup-impact.json.
inline unsigned smallContactSlice(NativeSliceCleanup original,void* shape,int count,
    const float* normal,float* points,bool& valid) {
    valid=false;
    if(!original||!normal||!points||count<2||count>64)return 0;
    double square=0;for(unsigned axis=0;axis<3;++axis){if(!std::isfinite(normal[axis]))return 0;square+=double(normal[axis])*normal[axis];}
    if(std::fabs(square-1)>1e-4)return 0;
    float source[64*4]{},scaled[64*4]{};double center[3]{};
    for(int i=0;i<count;++i)for(unsigned axis=0;axis<4;++axis){
        const float value=points[i*4+axis];if(!std::isfinite(value))return 0;
        source[i*4+axis]=value;if(axis<3)center[axis]+=value/double(count);
    }
    for(int i=0;i<count;++i){for(unsigned axis=0;axis<3;++axis)scaled[i*4+axis]=float((source[i*4+axis]-center[axis])*100.);scaled[i*4+3]=source[i*4+3];}
    const unsigned result=original(shape,count,normal,scaled);
    if(result>unsigned(count))return 0;
    for(unsigned i=0;i<result;++i){
        double restored[3]{};for(unsigned axis=0;axis<3;++axis){restored[axis]=scaled[i*4+axis]/100.+center[axis];if(!std::isfinite(restored[axis]))return 0;}
        // Cleanup may remove vertices; it must not create/move a section
        // vertex beyond100nm in these metre-space local coordinates.
        double nearest=std::numeric_limits<double>::infinity();
        for(int j=0;j<count;++j){double distance=0;for(unsigned axis=0;axis<3;++axis){const double d=restored[axis]-source[j*4+axis];distance+=d*d;}if(distance<nearest)nearest=distance;}
        if(nearest>1e-14||!std::isfinite(scaled[i*4+3]))return 0;
        for(unsigned axis=0;axis<3;++axis)points[i*4+axis]=float(restored[axis]);points[i*4+3]=scaled[i*4+3];
    }
    valid=true;return result;
}
}
