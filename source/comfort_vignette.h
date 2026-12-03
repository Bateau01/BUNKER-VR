// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>
namespace bvr {
inline bool comfortStickMotion(bool ready,unsigned movementHand,bool smoothTurning,
                               bool left,float lx,float ly,bool right,float rx,float ry) {
    if(!ready||movementHand>1)return false;
    const bool active[2]{left,right};const float x[2]{lx,rx},y[2]{ly,ry};
    const unsigned turn=movementHand^1u;
    // R88l: the same radial 0.18 deadzone as LocomotionMove::publish; the per-axis
    // test left diagonal deflections up to ~0.25 moving the player unvignetted.
    return (active[movementHand]&&std::isfinite(x[movementHand])&&std::isfinite(y[movementHand])&&
            std::sqrt(x[movementHand]*x[movementHand]+y[movementHand]*y[movementHand])>.18f)||
           (smoothTurning&&active[turn]&&std::isfinite(x[turn])&&std::fabs(x[turn])>.18f);
}
// Value-only state, sampled once for both eyes. Time is OpenXR nanoseconds.
class ComfortVignette {
public:
    float sample(unsigned mode,bool eligible,bool moving,int64_t time,uint64_t epoch,uint64_t generation) {
        if(!eligible||!mode||mode>3||time<=0){reset();return 0;}
        if(epoch!=world||generation!=input||time<previous){reset();world=epoch;input=generation;}
        if(time==previous)return amount;
        float dt=previous?std::min(float(double(time-previous)*1e-9),.1f):.01f;
        previous=time;
        float goal=(mode==3||moving)?1.f:0.f;
        if(goal>amount)amount=std::min(goal,amount+6.f*dt);
        else amount=std::max(goal,amount-3.f*dt);
        return amount;
    }
    void reset(){previous=0;world=input=0;amount=0;}
private:
    int64_t previous=0;uint64_t world=0,input=0;float amount=0;
};
}
