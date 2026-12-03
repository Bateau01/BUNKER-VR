// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include <cstdint>
namespace bvr {
struct PanelPoint {float x=.5f,y=.5f;};
// Same view-space metre rectangle as XrRuntime's quad, top-left UV origin.
inline bool panelRay(const Matrix& head,const Matrix& aim,float distance,float aspect,PanelPoint& uv) {
    if(!rigidMatrix(head)||!rigidMatrix(aim)||!std::isfinite(distance)||distance<.75f||distance>4.f||
       !std::isfinite(aspect)||aspect<.25f||aspect>8.f)return false;
    const Matrix local=multiply(inverseRigid(head),aim);
    const float dz=-local.m[10];
    if(dz>=-.0001f)return false;
    const float t=(-distance-local.m[11])/dz;
    if(!std::isfinite(t)||t<0||t>10)return false;
    const float x=local.m[3]-t*local.m[2],y=local.m[7]-t*local.m[6];
    PanelPoint p{.5f+x/2.4f,.5f-y/(2.4f/aspect)};
    if(!std::isfinite(p.x)||!std::isfinite(p.y)||p.x<0||p.x>1||p.y<0||p.y>1)return false;
    uv=p;return true;
}
// Value-only queue. One down/up pair survives sampling faster than GUI draws.
// A new press cannot replace an undelivered release or an owned drag.
class PanelPointer {
public:
    enum Kind {Absent=0,Hover=1,Press=2,Release=3,Drag=4};
    void reset(){*this=PanelPointer{};}
    bool ownsGesture()const{return pendingDown||pendingUp||deliveredDown||physicalDown;}
    void sample(uint64_t epoch,uint64_t generation,unsigned surface,unsigned side,int64_t frame,uint64_t now,
                bool valid,PanelPoint point,float trigger) {
        if(!generation||!surface||side>1||frame<=0||!valid||!std::isfinite(trigger)||trigger<0||trigger>1||
           !std::isfinite(point.x)||!std::isfinite(point.y)||point.x<0||point.x>1||point.y<0||point.y>1){reset();return;}
        if(epoch!=map||generation!=input||surface!=context||side!=hand||frame<sampleFrame||now<stamp||
           (sampleFrame&&now-stamp>100)){reset();map=epoch;input=generation;context=surface;hand=side;}
        if(frame==sampleFrame)return;
        sampleFrame=frame;stamp=now;position=point;available=true;
        if(trigger<.28f){
            armed=true;
            if(physicalDown){physicalDown=false;pendingUp=true;up=point;upAt=now;}
        } else if(trigger>.72f&&armed){
            armed=false;
            if(!pendingDown&&!pendingUp&&!deliveredDown){pendingDown=true;down=point;downAt=now;physicalDown=true;}
        }
    }
    Kind consume(uint64_t epoch,unsigned surface,uint64_t now,PanelPoint& point) {
        if(!available||epoch!=map||surface!=context||now<stamp||now-stamp>100){reset();return Absent;}
        if((pendingDown&&(now<downAt||now-downAt>100))||(pendingUp&&(now<upAt||now-upAt>100))){reset();return Absent;}
        point=position;
        if(consumedFrame!=sampleFrame){
            consumedFrame=sampleFrame;
            if(pendingDown){pendingDown=false;deliveredDown=true;point=down;return Press;}
            if(pendingUp){pendingUp=false;deliveredDown=false;point=up;return Release;}
        }
        return deliveredDown?Drag:Hover;
    }
private:
    uint64_t map=0,input=0,stamp=0,downAt=0,upAt=0;unsigned context=0,hand=0;
    int64_t sampleFrame=0,consumedFrame=0;
    bool available=false,armed=false,physicalDown=false,deliveredDown=false,pendingDown=false,pendingUp=false;
    PanelPoint position{},down{},up{};
};
}
