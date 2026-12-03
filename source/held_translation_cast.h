// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_collision_query.h"
namespace bvr {
// Newton 2.36, Bunker's pinned DLL: export 0x1ca0, inner 0x1c710.
// This API translates a convex shape at a FIXED orientation. It must never
// authorize a rotated endpoint or an unverified compound collision shape.
struct NativeConvexCastContact {
    float point[4]{},normal[4]{},hitNormal[4]{};
    float penetration=0;int contactId=0;const void* body=nullptr;
};
static_assert(sizeof(NativeConvexCastContact)==64);
static_assert(offsetof(NativeConvexCastContact,body)==56);
using NativeCastFilter=unsigned (*)(const void*,const void*,void*);
using NativeConvexCast=int (*)(const void*,const float*,const float*,const void*,float*,
    void*,NativeCastFilter,NativeConvexCastContact*,int,int);
struct HeldTranslationCast {ShapeQuery state=ShapeQuery::Invalid;float fraction=0;};
inline HeldTranslationCast castHeldTranslation(NativeConvexCast cast,const void* world,
    const void* convexShape,bool convexVerified,const Matrix& from,const Matrix& to,
    NativeCastFilter filter,void* context) {
    HeldTranslationCast result;
    if(!cast||!world||!convexShape||!convexVerified||!filter||!rigidMatrix(from)||!rigidMatrix(to))return result;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)
        if(from.m[r*4+c]!=to.m[r*4+c])return result;
    const Vec3 movement{to.m[3]-from.m[3],to.m[7]-from.m[7],to.m[11]-from.m[11]};
    const float lengthSquared=dot(movement,movement);
    // The native hit-normal postprocess divides by translation length.
    // Zero/near-zero movement belongs to an overlap query, not this API.
    if(!std::isfinite(lengthSquared)||lengthSquared<1e-10f||lengthSquared>.25f*.25f)return result;
    float matrix[16];for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)matrix[c*4+r]=from.m[r*4+c];
    const float target[4]{to.m[3],to.m[7],to.m[11],0};
    struct Buffer {NativeConvexCastContact contacts[32];uint64_t guard=0x46eb97501aa352d9ull;} buffer{};
    float fraction=-1;
    const int count=cast(world,matrix,target,convexShape,&fraction,context,filter,buffer.contacts,32,0);
    if(buffer.guard!=0x46eb97501aa352d9ull||count<0||count>32||!std::isfinite(fraction)||fraction<0||fraction>1.2f)return result;
    result.fraction=fraction;
    if(count==0){if(fraction>1)result.state=ShapeQuery::Clear;return result;}
    if(fraction>1)return result;
    for(int i=0;i<count;++i) {
        const auto& hit=buffer.contacts[i];
        if(!hit.body||!finite({hit.point[0],hit.point[1],hit.point[2]})||
            !finite({hit.normal[0],hit.normal[1],hit.normal[2]})||!std::isfinite(hit.penetration))return result;
    }
    result.state=ShapeQuery::Hit;return result;
}
}
