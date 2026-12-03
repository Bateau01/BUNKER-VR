// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace bvr {
class CollisionPolygonSnapshot {
    using Vertex=std::array<float,3>;
    struct Face { size_t begin,end; };
    std::vector<Vertex> vertices;
    std::vector<size_t> ends;
    unsigned budget;
    bool valid=true;

    std::vector<Face> canonicalFaces(){
        std::vector<Face> faces;
        faces.reserve(ends.size());
        size_t begin=0;
        for(size_t end:ends){
            std::sort(vertices.begin()+begin,vertices.begin()+end);
            faces.push_back({begin,end});
            begin=end;
        }
        std::sort(faces.begin(),faces.end(),[&](Face a,Face b){
            return std::lexicographical_compare(vertices.begin()+a.begin,vertices.begin()+a.end,
                                                vertices.begin()+b.begin,vertices.begin()+b.end);
        });
        return faces;
    }
public:
    explicit CollisionPolygonSnapshot(unsigned faceBudget):budget(faceBudget){}
    void append(int count,const float* points){
        if(!valid||!points||count<3||count>256||ends.size()>=budget||vertices.size()+size_t(count)>262144){
            valid=false;
            return;
        }
        for(int i=0;i<count;++i){
            const Vertex vertex{points[3*i],points[3*i+1],points[3*i+2]};
            for(float v:vertex)if(!std::isfinite(v)){valid=false;return;}
            vertices.push_back(vertex);
        }
        ends.push_back(vertices.size());
    }

    bool equals(CollisionPolygonSnapshot& other){
        if(!valid||!other.valid||ends.empty()||ends.size()!=other.ends.size()||vertices.size()!=other.vertices.size())return false;
        // Native body clones often enumerate exactly the same ordered stream.
        if(ends==other.ends && vertices==other.vertices)return true;
        const auto a=canonicalFaces(),b=other.canonicalFaces();
        for(size_t i=0;i<a.size();++i){
            if(a[i].end-a[i].begin!=b[i].end-b[i].begin||
               !std::equal(vertices.begin()+a[i].begin,vertices.begin()+a[i].end,other.vertices.begin()+b[i].begin))return false;
        }
        return true;
    }
};
}
