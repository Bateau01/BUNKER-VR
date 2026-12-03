// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "native_collision_query.h"
#include "solid_bounds.h"
#include <vector>
namespace bvr {
// Adapted from SOMA VR S26JA ark_query_ct / CPU72. Value-only bounds live
// for this call. The caller proves children belong to current live parents.
struct ConvexQueryChild {void* shape=nullptr;const void* collision=nullptr;};
struct CompoundQueryStats {unsigned pairs=0,skipped=0,bounds=0,handChild=0,otherChild=0;};
using QuerySupport = void (*)(const void*,const float*,float*);
// Owned by a registered, immutable weapon part and reset with its assembly.
// Multiple hand queries in the same physics pose use identical support axes.
struct WeaponQueryBounds {
    Matrix pose{};
    std::vector<const void*> children;
    std::vector<SolidBounds> boxes;
};
inline SolidBounds convexQueryBounds(QuerySupport support,const void* collision,const Matrix& pose){
    if(!support||!collision||!rigidMatrix(pose))return {};
    float lo[3]{},hi[3]{};
    for(unsigned axis=0;axis<3;++axis){
        float direction[4]{pose.m[axis*4],pose.m[axis*4+1],pose.m[axis*4+2],0},point[4]{};
        support(collision,direction,point);
        hi[axis]=direction[0]*point[0]+direction[1]*point[1]+direction[2]*point[2]+pose.m[axis*4+3];
        for(unsigned k=0;k<3;++k)direction[k]=-direction[k];
        support(collision,direction,point);
        lo[axis]=-direction[0]*point[0]-direction[1]*point[1]-direction[2]*point[2]+pose.m[axis*4+3];
        if(!std::isfinite(lo[axis])||!std::isfinite(hi[axis])||lo[axis]>hi[axis])return {};
    }
    return {{lo[0],lo[1],lo[2]},{hi[0],hi[1],hi[2]},true};
}
// A translating rigid child reaches each Cartesian extremum at one endpoint.
inline SolidBounds sweptConvexQueryBounds(QuerySupport support,const void* collision,const Matrix& pose,Vec3 travel){
    auto box=convexQueryBounds(support,collision,pose);
    if(!box.valid || !finite(travel))return {};
    box.minimum={box.minimum.x+std::min(0.f,travel.x),box.minimum.y+std::min(0.f,travel.y),box.minimum.z+std::min(0.f,travel.z)};
    box.maximum={box.maximum.x+std::max(0.f,travel.x),box.maximum.y+std::max(0.f,travel.y),box.maximum.z+std::max(0.f,travel.z)};
    box.valid=finite(box.minimum) && finite(box.maximum);
    return box;
}
inline ShapeQuery filteredCompoundPair(NativeShapeCollision query,QuerySupport support,void* world,
    const std::vector<ConvexQueryChild>& a,const Matrix& am,
    const std::vector<ConvexQueryChild>& b,const Matrix& bm,CompoundQueryStats& stats,WeaponQueryBounds* cache=nullptr){
    if(a.empty()||b.empty()||a.size()>64||b.size()>4096)return ShapeQuery::Invalid;
    SolidBounds hands[64],envelope{};
    for(size_t i=0;i<a.size();++i){
        const auto box=convexQueryBounds(support,a[i].collision,am);++stats.bounds;
        if(!box.valid)return ShapeQuery::Invalid;
        hands[i]=box;
        if(!i)envelope=box;
        else{
            envelope.minimum={std::min(envelope.minimum.x,box.minimum.x),std::min(envelope.minimum.y,box.minimum.y),std::min(envelope.minimum.z,box.minimum.z)};
            envelope.maximum={std::max(envelope.maximum.x,box.maximum.x),std::max(envelope.maximum.y,box.maximum.y),std::max(envelope.maximum.z,box.maximum.z)};
        }
    }
    struct Nearby {size_t index;SolidBounds box;};
    std::vector<Nearby> nearby;
    bool reuse=cache&&cache->boxes.size()==b.size()&&cache->children.size()==b.size()&&
        std::equal(bm.m,bm.m+16,cache->pose.m);
    if(reuse)for(size_t j=0;j<b.size();++j)if(cache->children[j]!=b[j].collision){reuse=false;break;}
    if(cache&&!reuse){
        cache->boxes.clear();cache->children.clear();cache->pose=bm;
        cache->boxes.reserve(b.size());cache->children.reserve(b.size());
    }
    for(size_t j=0;j<b.size();++j){
        const auto box=reuse?cache->boxes[j]:convexQueryBounds(support,b[j].collision,bm);
        if(!reuse)++stats.bounds;
        if(!box.valid)return ShapeQuery::Invalid;
        if(cache&&!reuse){cache->boxes.push_back(box);cache->children.push_back(b[j].collision);}
        if(solidBoundsGap(envelope,box)>.002f){stats.skipped+=unsigned(a.size());continue;}
        nearby.push_back({j,box});
    }
    for(size_t i=0;i<a.size();++i){
        for(const auto& item:nearby){
            // SOMA's conservative 2mm band; touching/uncertain pairs still
            // call the original Bunker primitive query. Do not use count as
            // hit authority: Bunker retains native zero-depth hit results.
            if(solidBoundsGap(hands[i],item.box)>.002f){++stats.skipped;continue;}
            ++stats.pairs;
            const auto result=queryNativePair(query,world,a[i].shape,am,b[item.index].shape,bm);
            if(result!=ShapeQuery::Clear){
                stats.handChild=unsigned(i);stats.otherChild=unsigned(item.index);
                return result;
            }
        }
    }
    return ShapeQuery::Clear;
}
}
