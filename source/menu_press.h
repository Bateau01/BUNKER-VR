// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// Menu input is independent of world/hand/camera authority (SOMA S26FM).
// Each bound source must first be observed released. A held button cannot
// reopen a menu after focus, binding, or map changes.
class MenuPress {
public:
    void reset(){*this=MenuPress{};}
    void sample(uint64_t epoch,uint64_t inputEpoch,int64_t frame,uint64_t now,
                bool focused,const bool (&active)[3],const bool (&down)[3]) {
        if(!epoch||!inputEpoch||frame<=0||!focused){reset();return;}
        if(epoch!=mapEpoch||inputEpoch!=generation){reset();mapEpoch=epoch;generation=inputEpoch;}
        if(frame==lastFrame)return;
        if(frame<lastFrame||now<sampleTime){reset();return;}
        if(lastFrame&&now-sampleTime>100){reset();mapEpoch=epoch;generation=inputEpoch;}
        lastFrame=frame;sampleTime=now;
        for(unsigned i=0;i<3;++i){
            if(!active[i]){armed[i]=false;pending&=~(1u<<i);continue;}
            if(!down[i]){armed[i]=true;continue;}
            if(armed[i]){pending|=1u<<i;pressTime=now;armed[i]=false;}
        }
    }
    // slots (optional): which sources made the accepted press (bit i = source i), 0 when not accepted.
    bool consume(uint64_t epoch,uint64_t now,unsigned* slots=nullptr){
        const bool accepted=pending&&epoch==mapEpoch&&now>=pressTime&&now-pressTime<=100;
        if(slots)*slots=accepted?pending:0u;
        pending=0;return accepted;
    }
private:
    uint64_t mapEpoch=0,generation=0,sampleTime=0,pressTime=0;
    int64_t lastFrame=0;bool armed[3]{};unsigned pending=0;
};
}
