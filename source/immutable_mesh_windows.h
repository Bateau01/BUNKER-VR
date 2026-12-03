// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>
namespace bvr {
// Conservative mesh-local Y/Z acceleration for an axially loaded fine mesh.
// X is deliberately not culled. All packets preserve authored polygon order,
// winding and attributes. Build before publication; select() never writes or
// allocates. Returned arrays remain valid until this object's destruction,
// including concurrent and nested native queries.
class ImmutableMeshWindows {
public:
    struct Packet {int faces=0;const int* indices=nullptr;const int* counts=nullptr;const int* attributes=nullptr;};
    static constexpr unsigned cells=6;
private:
    struct Bounds {float lo[2]{},hi[2]{};};
    struct Storage {std::vector<int> indices,counts,attributes;};
    std::array<Storage,cells*cells*cells*cells> packets;
    float edge[2][cells+1]{};
    Packet original;
    bool ready=false;
    static unsigned slot(unsigned a,unsigned b,unsigned c,unsigned d){return ((a*cells+b)*cells+c)*cells+d;}
public:
    ImmutableMeshWindows(const float* vertices,size_t vertexCount,const int* indices,
                         const int* counts,const int* attributes,size_t faces)
        :original{static_cast<int>(faces),indices,counts,attributes} {
        if(!vertices||!vertexCount||!indices||!counts||!attributes||!faces||faces>65536)return;
        std::vector<Bounds> bounds(faces);std::vector<size_t> offsets(faces+1);
        for(size_t f=0;f<faces;++f) {
            if(counts[f]<3||counts[f]>32)return;
            offsets[f+1]=offsets[f]+static_cast<unsigned>(counts[f]);
            auto& box=bounds[f];
            for(int j=0;j<counts[f];++j) {
                const int index=indices[offsets[f]+j];if(index<0||static_cast<size_t>(index)>=vertexCount)return;
                for(unsigned axis=0;axis<2;++axis) {
                    const float value=vertices[index*3+axis+1];if(!std::isfinite(value))return;
                    if(!j)box.lo[axis]=box.hi[axis]=value;
                    else {box.lo[axis]=std::min(box.lo[axis],value);box.hi[axis]=std::max(box.hi[axis],value);}
                }
            }
        }
        for(unsigned axis=0;axis<2;++axis) {
            float lo=bounds[0].lo[axis],hi=bounds[0].hi[axis];
            for(const auto& box:bounds){lo=std::min(lo,box.lo[axis]);hi=std::max(hi,box.hi[axis]);}
            if(!(hi>lo))return;
            for(unsigned i=0;i<=cells;++i)edge[axis][i]=i==cells?hi:lo+(hi-lo)*(float(i)/float(cells));
        }
        for(unsigned a=0;a<cells;++a)for(unsigned b=a;b<cells;++b)
        for(unsigned c=0;c<cells;++c)for(unsigned d=c;d<cells;++d) {
            // The full-range packet uses the unchanged source arrays.
            if(!a&&b==cells-1&&!c&&d==cells-1)continue;
            auto& out=packets[slot(a,b,c,d)];
            for(size_t f=0;f<faces;++f) {
                const auto& box=bounds[f];
                if(box.hi[0]<edge[0][a]||box.lo[0]>edge[0][b+1]||
                   box.hi[1]<edge[1][c]||box.lo[1]>edge[1][d+1])continue;
                out.indices.insert(out.indices.end(),indices+offsets[f],indices+offsets[f+1]);
                out.counts.push_back(counts[f]);out.attributes.push_back(attributes[f]);
            }
        }
        ready=true;
    }
    ImmutableMeshWindows(const ImmutableMeshWindows&)=delete;
    ImmutableMeshWindows& operator=(const ImmutableMeshWindows&)=delete;
    Packet select(const float* lower,const float* upper)const {
        if(!ready||!lower||!upper)return original;
        for(unsigned axis=0;axis<3;++axis)if(!std::isfinite(lower[axis])||!std::isfinite(upper[axis])||lower[axis]>upper[axis])return original;
        unsigned lo[2]{},hi[2]{};
        for(unsigned axis=0;axis<2;++axis) {
            // Every source triangle lies within these closed mesh bounds.
            // A disjoint query has no possible face, including swept queries.
            // Never substitute a tighter box for the supplied native bounds.
            if(upper[axis+1]<edge[axis][0]||lower[axis+1]>edge[axis][cells])return {};
            while(lo[axis]+1<cells&&lower[axis+1]>edge[axis][lo[axis]+1])++lo[axis];
            while(hi[axis]+1<cells&&upper[axis+1]>edge[axis][hi[axis]+1])++hi[axis];
            if(hi[axis]<lo[axis])return original;
        }
        if(!lo[0]&&hi[0]==cells-1&&!lo[1]&&hi[1]==cells-1)return original;
        const auto& out=packets[slot(lo[0],hi[0],lo[1],hi[1])];
        return {static_cast<int>(out.counts.size()),out.indices.data(),out.counts.data(),out.attributes.data()};
    }
    bool valid()const{return ready;}
    size_t bytes()const {
        size_t total=sizeof(*this);
        for(const auto& p:packets)total+=sizeof(int)*(p.indices.capacity()+p.counts.capacity()+p.attributes.capacity());
        return total;
    }
};
}
