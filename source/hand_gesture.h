// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
namespace bvr {
struct HandGesture {
    unsigned squeeze=0,index=0;
    bool operator==(const HandGesture& other)const{return squeeze==other.squeeze&&index==other.index;}
    void curls(float (&out)[5])const {
        const float grip=.5f*squeeze;out[0]=.55f*grip;out[1]=.5f*index;
        for(unsigned i=2;i<5;++i)out[i]=grip;
    }
};
// SOMA H549 hysteresis and H545 six distinct physics-step observations.
// Selection never commits a visual pose: the caller commits only after the
// corresponding collision body has completed its dormant warm-up.
class HandGestureSelector {
public:
    static unsigned level(unsigned current,float value) {
        if(current==0)return value>.82f?2:value>.36f?1:0;
        if(current==1)return value<.16f?0:value>.82f?2:1;
        return value<.16f?0:value<.64f?1:2;
    }
    bool initialize(float squeeze,float index) {
        reset();if(!validInput(squeeze,index))return false;
        applied={level(0,squeeze),level(0,index)};valid=true;return true;
    }
    bool observe(uint64_t step,float squeeze,float index,bool blocked=false) {
        if(!valid||!step||!validInput(squeeze,index)||blocked){cancel();return false;}
        if(step<=lastStep)return false;
        // R88e (bob/dreamscene 1834 at 120 Hz: the free hand never rebuilt a gesture body): this runs
        // once per render, so with 120 Hz physics and a 90 Hz display one render in three or four skips
        // a Newton step, and requiring contiguous steps cancelled almost every candidate. R88i (audit): at
        // 45 fps reprojection renders advance ~2.7 steps each, so skips of up to 3 steps keep the count;
        // six distinct observations are still required. A longer gap (a hitch or a pause) restarts
        // stability as before. 60 Hz physics with renders at or above 60 Hz observes every step, unchanged.
        if(lastStep&&step>lastStep+4)cancel();
        lastStep=step;
        const HandGesture next{level(applied.squeeze,squeeze),level(applied.index,index)};
        if(next==applied){cancel();return false;}
        if(!(next==candidate)){candidate=next;stable=1;pending=false;return false;}
        if(stable<6)++stable;
        pending=stable>=6;return pending;
    }
    bool request(HandGesture& out)const{if(!pending)return false;out=candidate;return true;}
    const HandGesture& current()const{return applied;}
    void commit(const HandGesture& pose){applied=pose;valid=true;lastStep=0;cancel();}
    void cancel(){pending=false;stable=0;candidate=applied;}
    void reset(){valid=false;lastStep=0;applied={};cancel();}
private:
    static bool validInput(float a,float b){return std::isfinite(a)&&std::isfinite(b)&&a>=0&&a<=1&&b>=0&&b<=1;}
    bool valid=false,pending=false;unsigned stable=0;uint64_t lastStep=0;
    HandGesture applied{},candidate{};
};
}
