// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace bvr::convex {
// Geometry only. Metres in one common frame; caller owns support validity,
// rigid transforms, native permissions and any floating-point state guard.
struct Vec {double x=0,y=0,z=0;};
inline Vec operator+(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec operator-(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec operator-(Vec a){return {-a.x,-a.y,-a.z};}
inline Vec operator*(Vec a,double t){return {a.x*t,a.y*t,a.z*t};}
inline double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline bool finite(Vec a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
inline double length(Vec a){return std::sqrt(dot(a,a));}
enum class DistanceState {Separated,Touching,Unconverged,Invalid};
struct Distance {
    DistanceState state=DistanceState::Invalid;
    double lower=0,upper=std::numeric_limits<double>::infinity();
    Vec a{},b{},normal{}; // normal points from B toward A when separated.
    Vec separatingNormal{}; // Axis that actually certifies the stored lower bound.
    unsigned iterations=0,supportCalls=0;
};
struct Options {double absolute=1e-8,relative=1e-9;unsigned iterations=64;};
namespace detail {
struct Vertex {Vec a,b;Vec difference()const{return a-b;}};
// Solve a <=3 dimensional affine projection. Singular subsets are skipped;
// all of their lower-dimensional subsets are considered separately.
inline bool solve(double a[3][4],unsigned n,double x[3]){
    double scale=0;for(unsigned i=0;i<n;++i)for(unsigned j=0;j<n;++j)scale=std::max(scale,std::fabs(a[i][j]));
    if(!std::isfinite(scale)||scale==0)return false;
    for(unsigned col=0;col<n;++col){
        unsigned pivot=col;for(unsigned i=col+1;i<n;++i)if(std::fabs(a[i][col])>std::fabs(a[pivot][col]))pivot=i;
        if(std::fabs(a[pivot][col])<=scale*1e-14)return false;
        for(unsigned j=col;j<=n;++j)std::swap(a[col][j],a[pivot][j]);
        const double divisor=a[col][col];for(unsigned j=col;j<=n;++j)a[col][j]/=divisor;
        for(unsigned i=0;i<n;++i)if(i!=col){const double f=a[i][col];for(unsigned j=col;j<=n;++j)a[i][j]-=f*a[col][j];}
    }
    for(unsigned i=0;i<n;++i){x[i]=a[i][n];if(!std::isfinite(x[i]))return false;}return true;
}
inline bool reduce(std::array<Vertex,5>& vertices,unsigned& count,Vec& a,Vec& b){
    double best=std::numeric_limits<double>::infinity(),bestWeight[5]{};
    for(unsigned mask=1;mask<(1u<<count);++mask){
        unsigned indices[4]{},n=0;bool oversized=false;
        for(unsigned i=0;i<count;++i)if(mask&(1u<<i)){if(n==4){oversized=true;break;}indices[n++]=i;}
        if(oversized)continue;
        double weight[4]{1,0,0,0};
        if(n>1){
            const auto origin=vertices[indices[0]].difference();Vec basis[3]{};double matrix[3][4]{},solution[3]{};
            for(unsigned i=1;i<n;++i)basis[i-1]=vertices[indices[i]].difference()-origin;
            for(unsigned i=0;i<n-1;++i){for(unsigned j=0;j<n-1;++j)matrix[i][j]=dot(basis[i],basis[j]);matrix[i][n-1]=-dot(basis[i],origin);}
            if(!solve(matrix,n-1,solution))continue;
            for(unsigned i=1;i<n;++i){weight[i]=solution[i-1];weight[0]-=weight[i];}
        }
        bool inside=true;double sum=0;for(unsigned i=0;i<n;++i){inside=inside&&std::isfinite(weight[i])&&weight[i]>=-1e-12;weight[i]=std::max(0.,weight[i]);sum+=weight[i];}
        if(!inside||sum<=0||!std::isfinite(sum))continue;
        Vec difference{};for(unsigned i=0;i<n;++i)difference=difference+vertices[indices[i]].difference()*(weight[i]/sum);
        const double squared=dot(difference,difference);if(!std::isfinite(squared)||squared>=best)continue;
        best=squared;for(auto& w:bestWeight)w=0;for(unsigned i=0;i<n;++i)bestWeight[indices[i]]=weight[i]/sum;
    }
    if(!std::isfinite(best))return false;
    std::array<Vertex,5> selected{};unsigned used=0;a={};b={};
    for(unsigned i=0;i<count;++i)if(bestWeight[i]>0){
        a=a+vertices[i].a*bestWeight[i];b=b+vertices[i].b*bestWeight[i];selected[used++]=vertices[i];
    }
    vertices=selected;count=used;return used>0&&used<=4&&finite(a)&&finite(b);
}
}

// Support functions must return an extreme point in the supplied direction,
// not merely an approximate point or a broadphase box. No result certifies
// separation for unsupported geometry unless the caller proves that contract.
template<class SupportA,class SupportB>
Distance distance(SupportA&& supportA,SupportB&& supportB,Options options={}){
    Distance result;
    if(!std::isfinite(options.absolute)||options.absolute<=0||!std::isfinite(options.relative)||options.relative<0||options.iterations>256)return result;
    std::array<detail::Vertex,5> vertices{};unsigned count=1;
    const auto support=[&](Vec d){++result.supportCalls;return detail::Vertex{supportA(d),supportB(-d)};};
    vertices[0]=support({1,0,0});if(!finite(vertices[0].a)||!finite(vertices[0].b))return result;
    result.state=DistanceState::Unconverged;
    for(unsigned iteration=0;iteration<=options.iterations;++iteration){
        result.iterations=iteration;
        if(!detail::reduce(vertices,count,result.a,result.b)){result.state=DistanceState::Invalid;return result;}
        const Vec v=result.a-result.b;result.upper=length(v);
        if(!std::isfinite(result.upper)){result.state=DistanceState::Invalid;return result;}
        if(result.upper<=options.absolute){result.lower=0;result.normal={};result.separatingNormal={};result.state=DistanceState::Touching;return result;}
        result.normal=v*(1/result.upper);
        const auto next=support(-result.normal);
        if(!finite(next.a)||!finite(next.b)){result.state=DistanceState::Invalid;return result;}
        const double lower=std::max(0.,dot(result.normal,next.difference()));
        if(lower>result.lower){result.lower=lower;result.separatingNormal=result.normal;}
        const double tolerance=options.absolute+options.relative*result.upper;
        if(result.lower>result.upper+tolerance){result.state=DistanceState::Invalid;return result;}
        if(result.upper-result.lower<=tolerance){result.state=DistanceState::Separated;return result;}
        if(iteration==options.iterations)return result;
        bool duplicate=false;for(unsigned i=0;i<count;++i){const auto d=vertices[i].difference()-next.difference();duplicate=duplicate||dot(d,d)<=1e-28;}
        if(duplicate)return result;
        vertices[count++]=next;
    }
    return result;
}

enum class SweepState {Clear,Hit,Uncertain,Invalid};
struct Sweep {SweepState state=SweepState::Invalid;double time=0,bound=0;Distance closest{};Vec separatingNormal{};unsigned queries=0,boundEvaluations=0;};
// The bound provider must bound closure of the CURRENT certified separation
// plane over the remaining interval. Use Distance.separatingNormal, not a
// different witness normal. Each interval is proven before advancing.
template<class Evaluate,class ClosingBound>
Sweep sweepWithBound(Evaluate&& evaluate,ClosingBound&& closingBound,double duration,double contactTolerance=1e-7,unsigned limit=128){
    Sweep result;
    if(!std::isfinite(duration)||duration<0||!std::isfinite(contactTolerance)||contactTolerance<=0||!limit||limit>1024)return result;
    for(unsigned i=0;i<limit;++i){
        result.closest=evaluate(result.time);++result.queries;const auto& d=result.closest;
        if(d.state==DistanceState::Invalid||!std::isfinite(d.lower)||!std::isfinite(d.upper)||d.lower<0||d.upper<d.lower-contactTolerance)return result;
        if(d.lower>0)result.separatingNormal=d.separatingNormal;
        if(d.state==DistanceState::Touching||d.upper<=contactTolerance){result.state=SweepState::Hit;return result;}
        if(d.lower<=0){result.state=SweepState::Uncertain;return result;}
        const double remaining=duration-result.time;
        if(remaining==0){result.state=SweepState::Clear;return result;}
        const double speedBound=closingBound(d);++result.boundEvaluations;result.bound=speedBound;
        if(!std::isfinite(speedBound)||speedBound<0)return result;
        if(speedBound==0||d.lower>remaining*speedBound){result.state=SweepState::Clear;return result;}
        const double advance=d.lower/speedBound;
        if(!std::isfinite(advance)||advance<=0||result.time+advance==result.time){result.state=SweepState::Uncertain;return result;}
        result.time=std::min(duration,result.time+advance);
    }
    result.state=SweepState::Uncertain;return result;
}
// A global relative point-speed bound is valid for every separation axis.
// evaluate(t) must represent the ACTUAL rigid shapes at t seconds. A bound
// that ignores rotation or changing forces invalidates a clear claim.
template<class Evaluate>
Sweep sweep(Evaluate&& evaluate,double duration,double speedBound,double contactTolerance=1e-7,unsigned limit=128){
    if(!std::isfinite(speedBound)||speedBound<0)return {};
    return sweepWithBound(evaluate,[&](const Distance&){return speedBound;},duration,contactTolerance,limit);
}
}
