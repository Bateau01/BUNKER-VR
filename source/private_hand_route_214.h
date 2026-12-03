// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "rotation_vector.h"
#include "native_collision_query.h"
#include <array>
namespace bvr {
// Private robot input planning only. Every candidate is checked against a
// caller-provided CURRENT native query. No body, pointer, input edge or owner
// lives here. Sampling is finite (1mm/.5deg), not mathematical continuous CCD.
enum class PrivateRouteState214 {Empty,Planning,Ready,Blocked,Invalid,StartContact};
struct PrivateRouteProgress225 {
    unsigned candidate=0,segment=0,sample=0,samples=0;
    bool queryLimit=false,hasRejected=false;
    Matrix rejected{};
};
class PrivateHandRoute214 {
    Matrix start_{},goal_{};
    Vec3 corners_[8]{};
    unsigned order_[8]{},candidate_=0,segment_=0,sample_=0,samples_=0,queries_=0,count_=0;
    std::array<Matrix,5> path_{};
    Matrix rejected_{};bool hasRejected_=false;
    PrivateRouteState214 state_=PrivateRouteState214::Empty;
    static Vec3 position(const Matrix& m){return {m.m[3],m.m[7],m.m[11]};}
    static float distance(Vec3 a,Vec3 b){const auto x=subtract(a,b);return std::sqrt(dot(x,x));}
    static Matrix at(Matrix rotation,Vec3 p){rotation.m[3]=p.x;rotation.m[7]=p.y;rotation.m[11]=p.z;return rotation;}
    bool candidate() {
        if(candidate_>=67){state_=PrivateRouteState214::Blocked;return false;}
        count_=0;path_[count_++]=start_;
        // A controller naturally translates while turning. Check that motion
        // before the original separated-axis and corner alternatives.
        if(candidate_==1)path_[count_++]=at(goal_,position(start_));
        else if(candidate_==2)path_[count_++]=at(start_,position(goal_));
        else if(candidate_>=3) {
            unsigned a=0,b=0;
            if(candidate_<11)a=b=order_[candidate_-3];
            else {const unsigned pair=candidate_-11;a=pair/7;b=pair%7;if(b>=a)++b;a=order_[a];b=order_[b];}
            path_[count_++]=at(start_,corners_[a]);
            if(a!=b)path_[count_++]=at(start_,corners_[b]);
            path_[count_++]=at(goal_,corners_[b]);
        }
        path_[count_++]=goal_;segment_=sample_=samples_=0;return true;
    }
public:
    void clear(){*this={};}
    bool begin(const Matrix& start,const Matrix& goal,Vec3 peerLower,Vec3 peerUpper,float movingRadius) {
        clear();
        if(!rigidMatrix(start)||!rigidMatrix(goal)||!finite(peerLower)||!finite(peerUpper)||
           !std::isfinite(movingRadius)||movingRadius<=0||movingRadius>.6f||
           peerLower.x>peerUpper.x||peerLower.y>peerUpper.y||peerLower.z>peerUpper.z||
           distance(position(start),position(goal))>4096.f*.001f){state_=PrivateRouteState214::Invalid;return false;}
        start_=start;goal_=goal;
        // Bounds come from actual native shapes. A sphere about the moving
        // root conservatively encloses every intermediate wrist orientation.
        // Corners are candidates only; native queries still test every edge.
        const float padding=movingRadius+.02f;
        float costs[8]{};
        for(unsigned i=0;i<8;++i){
            corners_[i]={i&1?peerUpper.x+padding:peerLower.x-padding,
                         i&2?peerUpper.y+padding:peerLower.y-padding,
                         i&4?peerUpper.z+padding:peerLower.z-padding};
            order_[i]=i;costs[i]=distance(position(start),corners_[i])+distance(corners_[i],position(goal));
        }
        for(unsigned i=1;i<8;++i){unsigned j=i;while(j&&costs[order_[j]]<costs[order_[j-1]]){std::swap(order_[j],order_[j-1]);--j;}}
        state_=PrivateRouteState214::Planning;return candidate();
    }
    template<class Query> PrivateRouteState214 advance(unsigned budget,Query&& query) {
        if(state_!=PrivateRouteState214::Planning)return state_;
        if(!budget||budget>32){state_=PrivateRouteState214::Invalid;return state_;}
        while(budget--&&state_==PrivateRouteState214::Planning){
            if(queries_>=12000){state_=PrivateRouteState214::Blocked;break;}
            const auto& a=path_[segment_];const auto& b=path_[segment_+1];
            const Vec3 rotation=worldRotationVector(a,b);const float angle=std::sqrt(dot(rotation,rotation));
            if(!samples_){
                samples_=unsigned(std::ceil((std::max)(distance(position(a),position(b))/.001f,angle/.00872664626f)));
                samples_=(std::max)(1u,samples_);if(samples_>4096){state_=PrivateRouteState214::Invalid;break;}
            }
            const float t=float(sample_)/float(samples_);Matrix turn;
            const float scale=angle>1e-7f?std::sin(angle*t*.5f)/angle:t*.5f;
            if(!poseMatrix({rotation.x*scale,rotation.y*scale,rotation.z*scale,std::cos(angle*t*.5f)},{},turn)){
                state_=PrivateRouteState214::Invalid;break;
            }
            Matrix pose=multiply(turn,a);
            const auto pa=position(a),pb=position(b);
            pose.m[3]=pa.x+(pb.x-pa.x)*t;pose.m[7]=pa.y+(pb.y-pa.y)*t;pose.m[11]=pa.z+(pb.z-pa.z)*t;
            const auto result=query(pose);++queries_;
            if(result==ShapeQuery::Invalid){state_=PrivateRouteState214::Invalid;break;}
            if(result==ShapeQuery::Hit){
                rejected_=pose;hasRejected_=true;
                if(!segment_&&!sample_){state_=PrivateRouteState214::StartContact;break;}
                ++candidate_;candidate();continue;
            }
            if(++sample_>samples_){
                sample_=samples_=0;
                if(++segment_+1>=count_)state_=PrivateRouteState214::Ready;
            }
        }
        return state_;
    }
    PrivateRouteState214 state()const{return state_;}
    unsigned queries()const{return queries_;}
    unsigned count()const{return state_==PrivateRouteState214::Ready?count_:0;}
    PrivateRouteProgress225 progress()const {
        return {candidate_,segment_,sample_,samples_,queries_>=12000,hasRejected_,rejected_};
    }
    bool point(unsigned index,Matrix& out)const {
        out=identity();if(state_!=PrivateRouteState214::Ready||index>=count_)return false;out=path_[index];return true;
    }
};
}
