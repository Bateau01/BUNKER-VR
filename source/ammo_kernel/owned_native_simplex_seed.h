// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../convex_motion.h"
namespace ownedNativeSeed {
using namespace bvr::convex;
enum class State {Ready,Separated,Uncertain,Invalid};
struct Result {State state=State::Uncertain;std::array<detail::Vertex,4> seed{};double minimumWeight=0;unsigned supports=0;};
inline double containmentMargin(const std::array<Vec,4>& p){
    Vec basis[3]{p[1]-p[0],p[2]-p[0],p[3]-p[0]};double matrix[3][4]{},weights[3]{};
    for(unsigned row=0;row<3;++row){const auto component=[&](Vec v){return row==0?v.x:row==1?v.y:v.z;};
        for(unsigned col=0;col<3;++col)matrix[row][col]=component(basis[col]);matrix[row][3]=-component(p[0]);}
    if(!detail::solve(matrix,3,weights)||std::min({1-weights[0]-weights[1]-weights[2],weights[0],weights[1],weights[2]})<=1e-10)return 0;
    if(length(p[0]+basis[0]*weights[0]+basis[1]*weights[1]+basis[2]*weights[2])>1e-8)return 0;
    double margin=INFINITY;
    for(auto indices:std::array<std::array<unsigned,3>,4>{{{0,1,2},{0,3,1},{0,2,3},{1,3,2}}}){
        const auto a=p[indices[0]],n=cross(p[indices[1]]-a,p[indices[2]]-a);const double norm=length(n);
        if(!std::isfinite(norm)||norm<=0)return 0;margin=std::min(margin,std::fabs(dot(n,a))/norm);
    }
    return margin;
}
// Double precision support simplex; strict tetrahedron proof only, no contacts.
template<class SupportA,class SupportB>
Result containingTetrahedron(SupportA&& supportA,SupportB&& supportB){
    Result result;
    using Vertex=detail::Vertex;
    std::array<Vertex,128> vertices{};unsigned count=0;
    const auto support=[&](Vec direction){++result.supports;return Vertex{supportA(direction),supportB(-direction)};};
    const auto append=[&](const Vertex& vertex){
        if(!finite(vertex.a)||!finite(vertex.b))return false;
        for(unsigned i=0;i<count;++i)if(dot(vertices[i].difference()-vertex.difference(),vertices[i].difference()-vertex.difference())<1e-26)return true;
        if(count>=vertices.size())return false;vertices[count++]=vertex;return true;
    };
    // Retain the actual origin-reducing simplex. Coarse axial seeds alone do
    // not necessarily contain a shallow overlap at an arbitrary orientation.
    std::array<Vertex,5> simplex{};unsigned simplexCount=1;simplex[0]=support({1,0,0});
    if(!finite(simplex[0].a)||!finite(simplex[0].b)){result.state=State::Invalid;return result;}
    for(unsigned iteration=0;iteration<64;++iteration){
        Vec a{},b{};if(!detail::reduce(simplex,simplexCount,a,b))return result;
        const auto difference=a-b;const double distance=length(difference);
        if(!std::isfinite(distance)){result.state=State::Invalid;return result;}
        if(distance<=1e-10)break;
        const auto normal=difference*(1/distance);const auto next=support(-normal);
        if(!finite(next.a)||!finite(next.b)){result.state=State::Invalid;return result;}
        if(dot(normal,next.difference())>1e-10){result.state=State::Separated;return result;}
        bool duplicate=false;
        for(unsigned i=0;i<simplexCount;++i){const auto d=next.difference()-simplex[i].difference();duplicate|=dot(d,d)<1e-26;}
        if(duplicate)break;simplex[simplexCount++]=next;
    }
    for(unsigned i=0;i<simplexCount;++i)if(!append(simplex[i])){result.state=State::Invalid;return result;}
    constexpr Vec directions[]{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1},
        {1,1,1},{1,1,-1},{1,-1,1},{1,-1,-1},{-1,1,1},{-1,1,-1},{-1,-1,1},{-1,-1,-1}};
    for(auto direction:directions)if(!append(support(direction))){result.state=State::Invalid;return result;}
    unsigned tetra[4]{};double best=0;
    for(unsigned a=0;a<count;++a)for(unsigned b=a+1;b<count;++b)for(unsigned c=b+1;c<count;++c)for(unsigned d=c+1;d<count;++d){
        const unsigned indices[4]{a,b,c,d};const auto origin=vertices[a].difference();Vec basis[3]{};double matrix[3][4]{},weights[3]{};
        for(unsigned i=0;i<3;++i)basis[i]=vertices[indices[i+1]].difference()-origin;
        for(unsigned row=0;row<3;++row){
            const auto component=[&](Vec v){return row==0?v.x:row==1?v.y:v.z;};
            for(unsigned col=0;col<3;++col)matrix[row][col]=component(basis[col]);matrix[row][3]=-component(origin);
        }
        if(!detail::solve(matrix,3,weights))continue;
        const double w0=1-weights[0]-weights[1]-weights[2],smallest=std::min({w0,weights[0],weights[1],weights[2]});
        if(smallest<=1e-10||smallest<=best)continue;
        const auto residual=origin+basis[0]*weights[0]+basis[1]*weights[1]+basis[2]*weights[2];
        if(length(residual)>1e-9)continue;best=smallest;std::copy(indices,indices+4,tetra);
    }
    if(!best)return result; // No strict origin containment: never invent depth.
    const std::array<Vertex,4> seed{vertices[tetra[0]],vertices[tetra[1]],vertices[tetra[2]],vertices[tetra[3]]};
    result.seed=seed;result.minimumWeight=best;result.state=State::Ready;return result;
}

}
