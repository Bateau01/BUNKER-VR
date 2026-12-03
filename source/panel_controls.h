// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cmath>
namespace bvr {
// Up, down, left, right, confirm, cancel. Values only; no engine references.
class PanelControls {
public:
    enum {Count=6,Confirm=4,Cancel=5};
    // -1 unknown, 0 released, 1 pressed, 2 valid hysteresis band (not release).
    static int direction(float value,bool positive){
        if(!std::isfinite(value)||value < -1.f||value>1.f)return -1;
        value=positive?value:-value;
        return value>=.55f?1:(value<=.25f?0:2);
    }
    void reset(){*this=PanelControls{};}
    void sample(uint64_t epoch,uint64_t generation,int64_t frame,uint64_t now,
                unsigned surface,unsigned page,bool focused,const int (&signals)[Count]){
        if(!epoch||!generation||frame<=0||!surface||!page||!focused){reset();return;}
        if(map!=epoch||input!=generation||panel!=surface||screen!=page||frame<lastFrame||now<stamp||
           (lastFrame&&now-stamp>100)){
            reset();map=epoch;input=generation;panel=surface;screen=page;
        }
        if(frame==lastFrame)return;
        lastFrame=frame;stamp=now;
        for(unsigned i=0;i<Count;++i){
            auto& s=states[i];const int value=signals[i];
            if(value<0||value>2){s={};continue;}
            s.active=true;
            if(s.pending&&(now<s.pressedAt||now-s.pressedAt>100))s.pending=false;
            if(value==0){s.armed=true;s.down=false;}
            else if(value==1&&s.armed){s.armed=false;s.down=true;s.pending=true;s.pressedAt=now;}
        }
    }
    // Return active:4, accepted hold:2, fresh press:1. Each consumer clears only
    // its own edge; held state remains for native GUI repeat timing.
    unsigned consume(uint64_t epoch,unsigned surface,unsigned page,unsigned action,uint64_t now){
        if(surface!=panel)return 0; // An inactive HUD cannot retire current input.
        if(action>=Count)return 0;
        if(epoch!=map||page!=screen||now<stamp||now-stamp>100){reset();return 0;}
        auto& s=states[action];if(!s.active)return 0;
        const bool press=s.pending&&now>=s.pressedAt&&now-s.pressedAt<=100;
        s.pending=false;return 4u|(s.down?2u:0u)|(press?1u:0u);
    }
private:
    struct State{bool active=false,armed=false,down=false,pending=false;uint64_t pressedAt=0;};
    State states[Count]{};
    uint64_t map=0,input=0,stamp=0;int64_t lastFrame=0;unsigned panel=0,screen=0;
};
}
