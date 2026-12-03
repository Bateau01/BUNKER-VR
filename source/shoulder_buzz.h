// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "interaction_haptics.h"
#include <cstring>
namespace bvr {
// Feedback leases only. A publication never grants a pickup or deposit.
class ShoulderBuzz {
    // Routes: 0 shoulder draw/stow, 1 rounds, 2 readied items, 4 carried
    // pickups, 5 ammunition hip; 6/7 revolver hip / shotgun shoulder holster;
    // 8/9 left chest (flashlight) / right chest (watch). 2026-11-10 (user):
    // every holster zone buzzes while a release or grip there would act.
    static constexpr unsigned routes=10;
    struct Source {uint64_t epoch=0,input=0,frame=0,time=0;bool ready=false;} sources[2][routes];
    struct Output {uint64_t epoch=0,input=0,time=0,renewed=0,semantic=0;bool active=false;} outputs[2];
    uint64_t observed[2][routes]{};
public:
    struct Result {HapticPulse pulse{};bool stop=false;};
    // Clearing (no XR output, focus loss, settings) never erases the read-only
    // observation below: background tests have no OpenXR and clear each frame.
    void clear(){uint64_t keep[2][routes];std::memcpy(keep,observed,sizeof(keep));*this={};std::memcpy(observed,keep,sizeof(keep));}
    // Read-only (tests): this route published readiness within the last 100 ms.
    bool live(uint64_t now,unsigned side,unsigned route)const{
        if(side>=2||route>=routes)return false;const auto at=observed[side][route];
        return at&&now>=at&&now-at<=100;
    }
    void revokeReadiness(unsigned side=2){for(unsigned i=0;i<2;++i)
        if(side>=2||i==side)for(auto& source:sources[i])source={};}
    void discard(unsigned side){if(side<2){for(auto& s:sources[side])s={};outputs[side]={};}}
    void publish(uint64_t epoch,uint64_t input,uint64_t now,unsigned side,unsigned route,
                 uint64_t frame,bool ready) {
        if(side>=2||route>=routes)return;
        auto& s=sources[side][route];
        if(!ready||!epoch||!input||!frame){s={};observed[side][route]=0;return;}
        observed[side][route]=now;
        if(s.epoch==epoch&&s.input==input&&s.frame==frame)return;
        if(s.epoch==epoch&&s.input==input&&(frame<s.frame||now<s.time)){s={};return;}
        s={epoch,input,frame,now,true};
    }
    Result take(uint64_t epoch,uint64_t input,uint64_t now,unsigned side,HapticPulse semantic,float strength) {
        if(side>=2)return {semantic,false};
        auto& out=outputs[side];
        bool stop=out.active&&(out.epoch!=epoch||out.input!=input||now<out.time);
        if(out.epoch!=epoch||out.input!=input||now<out.time)out={};
        out.epoch=epoch;out.input=input;out.time=now;
        bool ready=false;
        for(auto& s:sources[side]) {
            if(s.epoch!=epoch||s.input!=input||now<s.time||now-s.time>100)s={};
            ready|=s.ready;
        }
        if(semantic.amplitude>0){
            // Applying an action pulse replaces the old buzz; never stop it
            // next frame merely because the shoulder is no longer eligible.
            out.active=false;out.semantic=now;return {semantic,false};
        }
        if(!ready||!(strength>0)){
            stop|=out.active;out.active=false;return {{},stop};
        }
        if(out.semantic&&now-out.semantic<50)return {{},stop};
        if(!out.active||now-out.renewed>=100){
            out.active=true;out.renewed=now;
            return {{.07f*strength,250'000'000},false};
        }
        return {{},stop};
    }
};
}
