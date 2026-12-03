// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_tree_triangles.h"

namespace bvr {
// A one-sided native contact miss for a larger sphere does not prove that
// smaller spheres on the other side of the face also miss. Inspect both sides.
// The caller supplies the current unscaled built-in tree and tree-local centre.
inline bool fingerEnvelopeMissesTree(NewtonTreeFaces faces,const void* tree,Vec3 center,float radius) {
    if(!finite(center)||!std::isfinite(radius)||radius<=0)return false;
    const float padded=radius+.004f;
    NativeTreeTriangles<16> triangles;
    if(!triangles.read(faces,tree,{center.x-padded,center.y-padded,center.z-padded},
                                  {center.x+padded,center.y+padded,center.z+padded}))return false;
    using namespace capsule_triangle_detail;
    const V point=v(center);
    const double scale=std::fabs(point.x)+std::fabs(point.y)+std::fabs(point.z)+1.;
    const double limit=padded+std::max(.00005,2.*std::numeric_limits<float>::epsilon()*scale);
    for(unsigned i=0;i<triangles.count;++i){
        const auto& face=triangles.triangles[i];
        const V a=v(face.a),b=v(face.b),c=v(face.c),normal=cross(sub(b,a),sub(c,a));
        const double distance=pointTriangle(point,a,b,c,normal,dot(normal,normal));
        if(!(distance>limit*limit))return false;
    }
    return true;
}
}
