// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "capsule_triangle.h"
#include <cstdint>
#include <cstring>
namespace bvr {
using NewtonTreeFaces=int (*)(const void*,const float*,const float*,const float**,int*,int*,const int*,int,const int*);
struct NativeTreeTriangle {Vec3 a,b,c;int attribute=0;};
template<unsigned Capacity=512>struct NativeTreeTriangles {
    NativeTreeTriangle triangles[Capacity]{};unsigned count=0;bool complete=false;
    // Caller validates this is the current live tree collision. Bounds and
    // vertices use tree-local space, before its offset and body transforms.
    bool read(NewtonTreeFaces query,const void* tree,Vec3 lower,Vec3 upper){
        complete=false;count=0;
        if(!query||!tree||!finite(lower)||!finite(upper)||lower.x>upper.x||lower.y>upper.y||lower.z>upper.z)return false;
        struct Indices {int values[Capacity*3]{};uint64_t guard=0xc1d59e6a0a80d544ull;} indices;
        struct Attributes {int values[Capacity]{};uint64_t guard=0xa693e28df1e7dc02ull;} attributes;
        const float lo[4]{lower.x,lower.y,lower.z,0},hi[4]{upper.x,upper.y,upper.z,0};
        const float* vertices=nullptr;int vertexCount=-1,stride=-1;
        const int returned=query(tree,lo,hi,&vertices,&vertexCount,&stride,indices.values,Capacity*3,attributes.values);
        if(indices.guard!=0xc1d59e6a0a80d544ull||attributes.guard!=0xa693e28df1e7dc02ull||returned<0||returned>=int(Capacity))return false;
        if(returned&&(!vertices||vertexCount<=0||vertexCount>0x1000000||stride<12||stride>256||stride%4))return false;
        for(int i=0;i<returned;++i){
            Vec3 points[3];
            for(unsigned k=0;k<3;++k){
                const int index=indices.values[i*3+k];if(index<0||index>=vertexCount)return false;
                const auto offset=uintptr_t(index)*unsigned(stride),base=reinterpret_cast<uintptr_t>(vertices);
                if(base+offset<base||base+offset+sizeof(Vec3)<base+offset)return false;
                std::memcpy(&points[k],reinterpret_cast<const void*>(base+offset),sizeof(Vec3));
                if(!finite(points[k]))return false;
            }
            triangles[i]={points[0],points[1],points[2],attributes.values[i]};
        }
        count=unsigned(returned);complete=true;return true;
    }
    ShapeQuery capsule(const Matrix& frame,float radius,float height)const{
        if(!complete||!rigidMatrix(frame)||!std::isfinite(radius)||radius<=0||!std::isfinite(height)||height<2*radius)return ShapeQuery::Invalid;
        for(unsigned i=0;i<count;++i){const auto& t=triangles[i];
            const auto result=nativeCapsuleTriangle(frame,radius,height,t.a,t.b,t.c);
            if(result!=ShapeQuery::Clear)return result;}
        return ShapeQuery::Clear;
    }
    ShapeQuery fittedCapsule229(const Matrix& frame,float radius,float height)const{
        if(!complete||!rigidMatrix(frame)||!std::isfinite(radius)||radius<=0||!std::isfinite(height)||height<2*radius)return ShapeQuery::Invalid;
        for(unsigned i=0;i<count;++i){const auto& t=triangles[i];
            const auto result=fittedCapsuleTriangle229(frame,radius,height,t.a,t.b,t.c);
            if(result!=ShapeQuery::Clear)return result;}
        return ShapeQuery::Clear;
    }
};
}
