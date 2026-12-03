// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../convex_motion.h"
namespace ownedOverlap {
using namespace bvr::convex;
enum class State {Ready,Separated,Uncertain,Invalid};
struct Result {State state=State::Uncertain;Vec normal{},a{},b{};double lower=0,upper=0;unsigned iterations=0,supports=0;};
struct Face {unsigned a=0,b=0,c=0;Vec normal{};double distance=0;};
// Support-only expanding polytope. Inputs share one metre/world frame. Bounds
// and all workspace are finite; no native pointer, manifold or state is held.
template<class SupportA,class SupportB>
Result penetration(SupportA&& supportA,SupportB&& supportB,double tolerance=1e-7,unsigned limit=128){
    Result result;
    if(!std::isfinite(tolerance)||tolerance<=0||limit>128){result.state=State::Invalid;return result;}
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
    for(unsigned i=0;i<4;++i)vertices[i]=seed[i];count=4;
    std::array<Face,512> faces{};unsigned faceCount=0;
    const auto makeFace=[&](unsigned a,unsigned b,unsigned c,Face& face){
        const auto pa=vertices[a].difference(),ab=vertices[b].difference()-pa,ac=vertices[c].difference()-pa;
        auto n=cross(ab,ac);const double size=length(n),edge=std::max(dot(ab,ab),dot(ac,ac));
        if(!std::isfinite(size)||size<=edge*1e-13||size==0)return false;
        n=n*(1/size);double distance=dot(n,pa);
        if(distance<0){std::swap(b,c);n=-n;distance=-distance;}
        if(!std::isfinite(distance)||distance<=0)return false;
        face={a,b,c,n,distance};return true;
    };
    for(auto indices:std::array<std::array<unsigned,3>,4>{{{0,1,2},{0,3,1},{0,2,3},{1,3,2}}}){
        if(!makeFace(indices[0],indices[1],indices[2],faces[faceCount]))return result;++faceCount;
    }
    for(unsigned iteration=0;iteration<limit;++iteration){
        result.iterations=iteration+1;unsigned closest=0;
        for(unsigned i=1;i<faceCount;++i)if(faces[i].distance<faces[closest].distance)closest=i;
        const Face face=faces[closest];const auto vertex=support(face.normal);
        if(!finite(vertex.a)||!finite(vertex.b)){result.state=State::Invalid;return result;}
        const double upper=dot(face.normal,vertex.difference());result.lower=face.distance;result.upper=upper;
        if(!std::isfinite(upper)||upper<face.distance-tolerance){result.state=State::Invalid;return result;}
        if(upper-face.distance<=tolerance){
            result.normal=-face.normal;
            // Recover real convex-combination witnesses on the source shapes.
            // Translating A just outside the certified supporting plane avoids
            // a guessed barycentric point on a coplanar triangulated face.
            const auto shift=result.normal*(upper+tolerance);
            const auto witness=distance([&](Vec n){return supportA(n)+shift;},supportB,{1e-10,1e-10,128});
            if(witness.state==DistanceState::Invalid||!finite(witness.a)||!finite(witness.b)||witness.upper>3*tolerance)return result;
            result.a=witness.a-shift;result.b=witness.b;result.state=State::Ready;return result;
        }
        if(count>=vertices.size())return result;
        bool duplicate=false;for(unsigned i=0;i<count;++i){const auto d=vertices[i].difference()-vertex.difference();duplicate|=dot(d,d)<1e-26;}
        if(duplicate)return result;
        struct Edge {unsigned a,b;};std::array<Edge,1536> edges{};unsigned edgeCount=0,kept=0;
        const auto edge=[&](unsigned a,unsigned b){
            for(unsigned i=0;i<edgeCount;++i)if(edges[i].a==b&&edges[i].b==a){edges[i]=edges[--edgeCount];return true;}
            if(edgeCount>=edges.size())return false;edges[edgeCount++]={a,b};return true;
        };
        for(unsigned i=0;i<faceCount;++i){
            const auto& current=faces[i];
            if(dot(current.normal,vertex.difference()-vertices[current.a].difference())>1e-12){
                if(!edge(current.a,current.b)||!edge(current.b,current.c)||!edge(current.c,current.a))return result;
            }else faces[kept++]=current;
        }
        if(!edgeCount||kept+edgeCount>faces.size())return result;
        vertices[count]=vertex;
        for(unsigned i=0;i<edgeCount;++i){if(!makeFace(edges[i].a,edges[i].b,count,faces[kept]))return result;++kept;}
        ++count;faceCount=kept;
    }
    return result;
}
}
