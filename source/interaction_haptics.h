// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cmath>
namespace bvr {
enum class HapticCue:unsigned {None,Ready,Confirm,Strong};
struct HapticPulse {float amplitude=0;int64_t duration=0;};
// Engine-thread queue only. Feedback never grants interaction permission.
// SOMA H576AC/AD/AL: distinct waveforms, strongest semantic pulse wins, but
// an explicitly protected readiness cue gets one submission before stronger
// feedback. Expired events cannot play after loading or tracking recovery.
class InteractionHaptics {
    struct Request {uint64_t epoch=0,input=0,time=0;HapticCue cue=HapticCue::None;bool protect=false,shoulder=false;} pending[2];
    struct Frame {uint64_t epoch=0,input=0;int64_t time=0;} delivered[2];
    bool enabled_=true;
    float strength_=1;
public:
    bool configure(bool enabled,float strength) {
        if(!std::isfinite(strength))return false;
        strength=strength<0?0:strength>1?1:strength;
        if(enabled_!=enabled||strength_!=strength)clear();
        enabled_=enabled;strength_=strength;return true;
    }
    bool enabled()const{return enabled_;}
    float strength()const{return strength_;}
    bool active()const{return enabled_&&strength_>0;}
    bool hasPending(unsigned side)const{return side<2&&pending[side].cue!=HapticCue::None;}
    void clear(){for(unsigned side=0;side<2;++side){pending[side]={};delivered[side]={};}}
    void discard(unsigned side){if(side<2)pending[side]={};}
    // Accepted actions may open a native hint/UI before the XR flush. Preserve
    // their confirmation; readiness no longer promises an available action.
    void suppressReadiness(unsigned side=2){for(unsigned i=0;i<2;++i){
        if(side<2&&i!=side)continue;
        auto& request=pending[i];
        if(request.cue==HapticCue::Ready)request={};
        else request.protect=false;
    }}
    bool queue(uint64_t epoch,uint64_t input,uint64_t now,unsigned side,HapticCue cue,bool protect=false,bool shoulder=false) {
        if(!active()||!epoch||!input||side>=2||cue<HapticCue::Ready||cue>HapticCue::Strong||(protect&&cue!=HapticCue::Ready))return false;
        auto& request=pending[side];
        if(request.epoch!=epoch||request.input!=input||now<request.time||now-request.time>100||request.cue==HapticCue::None)request={epoch,input,now,cue,protect,shoulder};
        else {
            if(cue==HapticCue::Ready)request.shoulder&=shoulder;
            if(cue>request.cue)request.cue=cue;
            request.protect|=protect;
        }
        return true;
    }
    HapticPulse take(uint64_t epoch,uint64_t input,uint64_t now,unsigned side,int64_t frame) {
        if(!active()||side>=2)return {};
        auto& request=pending[side];
        if(frame<=0||request.epoch!=epoch||request.input!=input||now<request.time||now-request.time>100){request={};return {};}
        auto& previous=delivered[side];
        if(previous.epoch==epoch&&previous.input==input&&frame<=previous.time) {
            if(frame<previous.time)request={};
            return {};
        }
        const auto cue=request.protect?HapticCue::Ready:request.cue;
        const bool shoulder=request.shoulder;
        if(cue!=HapticCue::None)previous={epoch,input,frame};
        if(request.protect&&request.cue>HapticCue::Ready)request.protect=false;
        else request={};
        switch(cue) {
        case HapticCue::Ready:return { (shoulder?.07f:.18f)*strength_,shoulder?40'000'000:-1};
        case HapticCue::Confirm:return {.38f*strength_,18'000'000};
        case HapticCue::Strong:return {.62f*strength_,36'000'000};
        default:return {};
        }
    }
};
}
