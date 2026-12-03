// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "weapon_geometry.h"
#include <algorithm>
#include <limits>

namespace bvr {
struct SolidBounds {Vec3 minimum{},maximum{};bool valid=false;};
inline SolidBounds transformSolidBounds(Vec3 low,Vec3 high,const Matrix& matrix){
    if(!finite(low)||!finite(high)||low.x>high.x||low.y>high.y||low.z>high.z||!rigidMatrix(matrix))return {};
    SolidBounds result{{1e30f,1e30f,1e30f},{-1e30f,-1e30f,-1e30f},true};
    for(unsigned corner=0;corner<8;++corner){
        const auto p=transform(matrix,{corner&1?high.x:low.x,corner&2?high.y:low.y,corner&4?high.z:low.z});
        if(!finite(p))return {};
        result.minimum.x=std::min(result.minimum.x,p.x);result.minimum.y=std::min(result.minimum.y,p.y);result.minimum.z=std::min(result.minimum.z,p.z);
        result.maximum.x=std::max(result.maximum.x,p.x);result.maximum.y=std::max(result.maximum.y,p.y);result.maximum.z=std::max(result.maximum.z,p.z);
    }
    return result;
}
inline float solidBoundsGap(const SolidBounds& a,const SolidBounds& b){
    if(!a.valid||!b.valid)return std::numeric_limits<float>::quiet_NaN();
    return std::max(std::max(std::max(b.minimum.x-a.maximum.x,a.minimum.x-b.maximum.x),
        std::max(b.minimum.y-a.maximum.y,a.minimum.y-b.maximum.y)),
        std::max(b.minimum.z-a.maximum.z,a.minimum.z-b.maximum.z));
}
}
