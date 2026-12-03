// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "world_metric.h"
#include "camera_lease.h"
#include "shoulder_admission.h"
#include <cstdint>
namespace bvr {
enum class AmmoHipAction : unsigned {None,Draw,Release};
// A draw is a fresh squeeze inside the backpack retrieval region. Entering
// with a held squeeze cannot draw; an unsuccessful draw consumes that press.
class AmmoHipGesture {
    uint64_t epoch_=0,input_=0,ticket_=0;
    bool armed_=false,ready_=false;
public:
    void clear(){epoch_=input_=ticket_=0;armed_=ready_=false;}
    bool ready()const{return ready_;}
    AmmoHipAction sample(uint64_t epoch,uint64_t input,uint64_t ticket,bool eligible,bool holding,
                         float squeeze,const Matrix& grip,const Matrix& hip,float radius) {
        radius/=gameplayMetric.unitsPerMetre;
        if(!epoch||!input||!ticket||!eligible||!std::isfinite(squeeze)||squeeze<0||squeeze>1||
           !rigidMatrix(grip)||!rigidMatrix(hip)||!std::isfinite(radius)||radius<.05f||radius>.3f) {
            clear();return AmmoHipAction::None;
        }
        if(epoch_!=epoch||input_!=input){clear();epoch_=epoch;input_=input;}
        if(ticket<=ticket_)return AmmoHipAction::None;
        ticket_=ticket;
        const Vec3 local=gameplayMetric.toPhysical(transform(inverseRigid(hip),{grip.m[3],grip.m[7],grip.m[11]}));
        const bool inside=backpackRetrievalScore(local,radius)<=1.f;
        ready_=false;
        if(holding) {
            armed_=false;
            return squeeze<.28f?AmmoHipAction::Release:AmmoHipAction::None;
        }
        if(squeeze<.28f){armed_=true;ready_=inside;return AmmoHipAction::None;}
        if(squeeze<.72f||!armed_)return AmmoHipAction::None;
        armed_=false;
        return inside?AmmoHipAction::Draw:AmmoHipAction::None;
    }
};
}
