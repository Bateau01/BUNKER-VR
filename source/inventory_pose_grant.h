// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_press_identity.h"
#include "entity_identity.h"
#include <cmath>
namespace bvr {
// Values only. The producer must be the accepted inventory-source gesture;
// neither a published hand pose nor a held squeeze can construct permission.
struct InventoryPoseSource {
    NativeHandPressIdentity physical{};
    uint64_t publication=0,scriptScope=0;
    int64_t prediction=0;
    float squeeze=0;
    unsigned side=2;
};
struct InventoryPoseBinding {
    uint64_t reservation=0;
    EntityIdentity owner{};
    unsigned tool=0;
};
enum class InventoryPosePhase {Empty,Offered,Bound,Claimed,Replacing,Ready};
enum class InventorySourceCheck {Rejected,Waiting,Claimable};
// A short, source-specific transaction. It does not create an input edge,
// resolve engine pointers, authorize a native item or move a physics body.
// The engine owner must perform and acknowledge each native operation.
class InventoryPoseGrant {
    InventoryPoseSource source_{};
    InventoryPoseBinding binding_{};
    InventoryPosePhase phase_=InventoryPosePhase::Empty;
    uint64_t serial_=0,token_=0,start_=0,observedAt_=0,publication_=0,hand_=0;
    int64_t prediction_=0;
    float squeeze_=0;
    struct Seen {uint64_t epoch=0,generation=0;int64_t press=0;} seen_[2];
    uint64_t lastPublication_=0;
    unsigned frames_=0;   // distinct input publications observed since the offer
    // R20: the transaction (offer, bind, claim, hand rebuild, warm step, ready)
    // takes ~4-5 game frames. A pure 200 ms lifetime expired every shoulder
    // draw at <=25 fps (shotgunshellslow 6/6 cancelled at 23 fps). Lifetime is
    // now the later of 200 ms and the first kMaxFrames input frames, never
    // beyond kMaxAge. Each observation must still be within 100 ms of the last.
public:
    static constexpr unsigned kMaxFrames=8;
    static constexpr uint64_t kMaxAge=1000;
private:
    bool fresh(uint64_t now)const {
        if(!token_||now<start_||now<observedAt_||now-observedAt_>100)return false;
        const auto age=now-start_;
        return age<=200||(frames_<=kMaxFrames&&age<=kMaxAge);
    }
public:
    // Cancellation preserves anti-replay history and the nonce serial.
    void cancel(){source_={};binding_={};phase_=InventoryPosePhase::Empty;
        token_=start_=observedAt_=publication_=hand_=0;prediction_=0;squeeze_=0;frames_=0;}
    bool tick(uint64_t now){if(!fresh(now)){cancel();return false;}return true;}
    uint64_t offer(const InventoryPoseSource& source,uint64_t now) {
        if(token_||serial_==UINT64_MAX||source.side>=2||!source.publication||!source.scriptScope||
           !source.physical.epoch||!source.physical.world||!source.physical.hand||!source.physical.step||
           !source.physical.inputGeneration||source.physical.press<=0||source.physical.consumed||
           source.prediction<source.physical.press||source.physical.processedPrediction>source.prediction||source.publication<=lastPublication_||
           !std::isfinite(source.squeeze)||source.squeeze<.28f||source.squeeze>1)return 0;
        const auto& seen=seen_[source.side];
        if(seen.epoch==source.physical.epoch&&seen.generation==source.physical.inputGeneration&&
           source.physical.press<=seen.press)return 0;
        source_=source;token_=++serial_;start_=observedAt_=now;publication_=source.publication;frames_=0;
        prediction_=source.prediction;squeeze_=source.squeeze;hand_=source.physical.hand;phase_=InventoryPosePhase::Offered;
        seen_[source.side]={source.physical.epoch,source.physical.inputGeneration,source.physical.press};
        lastPublication_=source.publication;return token_;
    }
    // Call for EVERY source-hand input observation, including invalid tracking.
    // Repeated viewport observations never renew freshness or the deadline.
    bool observe(uint64_t epoch,uint64_t world,uint64_t generation,uint64_t publication,
                 int64_t prediction,uint64_t now,bool tracked,float squeeze) {
        if(!tick(now))return false;
        const auto& p=source_.physical;
        if(!tracked||epoch!=p.epoch||world!=p.world||generation!=p.inputGeneration||
           !std::isfinite(squeeze)||squeeze<.28f||squeeze>1||
           publication<publication_||prediction<prediction_){cancel();return false;}
        if(publication==publication_||prediction==prediction_) {
            if(publication!=publication_||prediction!=prediction_){cancel();return false;}
            return true;
        }
        publication_=publication;prediction_=prediction;squeeze_=squeeze;observedAt_=now;++frames_;return true;
    }
    bool bind(uint64_t token,uint64_t scope,const InventoryPoseBinding& binding,uint64_t now) {
        if(token!=token_)return false; // A foreign token cannot cancel its owner.
        if(!tick(now))return false;
        if(phase_!=InventoryPosePhase::Offered||scope!=source_.scriptScope||!binding.reservation||
           binding.owner.isInvalid()||(binding.tool!=3&&binding.tool!=4))return false;
        binding_=binding;phase_=InventoryPosePhase::Bound;return true;
    }
    InventorySourceCheck sourceCheck(uint64_t token,const NativeHandPressIdentity& p,uint64_t now) {
        if(token!=token_)return InventorySourceCheck::Rejected;
        if(!tick(now))return InventorySourceCheck::Rejected;
        if(phase_!=InventoryPosePhase::Bound)return InventorySourceCheck::Rejected;
        const auto& s=source_.physical;
        if(p.epoch!=s.epoch||p.world!=s.world||p.inputGeneration!=s.inputGeneration||p.hand!=hand_||
           p.press!=s.press||p.step<s.step||p.processedPrediction>prediction_){cancel();return InventorySourceCheck::Rejected;}
        if(p.consumed){cancel();return InventorySourceCheck::Rejected;}
        return p.processedPrediction>=p.press?InventorySourceCheck::Claimable:InventorySourceCheck::Waiting;
    }
    // Call only AFTER the native source-claim consumes the original world
    // press (including an expired, still unconsumed edge). It must not mint one.
    bool claimed(uint64_t token,const NativeHandPressIdentity& p,uint64_t now) {
        if(token!=token_)return false;
        if(!tick(now)||phase_!=InventoryPosePhase::Bound)return false;
        auto unconsumed=p;unconsumed.consumed=false;
        if(!p.consumed||sourceCheck(token,unconsumed,now)!=InventorySourceCheck::Claimable)return false;
        phase_=InventoryPosePhase::Claimed;return true;
    }
    // Native collision replacement owns old->new identity. Both staged and
    // rollback bodies require a subsequent complete warm step. A rollback
    // cannot reuse the retired hand's input; only this claimed grant survives.
    bool replaced(uint64_t token,uint64_t oldHand,uint64_t newHand,bool authored,uint64_t now) {
        if(token!=token_)return false;
        if(!tick(now)||phase_!=InventoryPosePhase::Claimed||oldHand!=hand_||!newHand||newHand==oldHand)return false;
        hand_=newHand;phase_=authored?InventoryPosePhase::Replacing:InventoryPosePhase::Claimed;return true;
    }
    bool warmed(uint64_t token,uint64_t hand,uint64_t now) {
        if(token!=token_)return false;
        if(!tick(now)||phase_!=InventoryPosePhase::Replacing||hand!=hand_)return false;
        phase_=InventoryPosePhase::Ready;return true;
    }
    // Consume immediately BEFORE the single inventory-continuity/handoff
    // attempt. Failure still retires it; no retry against another body/owner.
    bool consume(uint64_t token,const InventoryPoseBinding& binding,uint64_t hand,uint64_t now) {
        if(token!=token_)return false;
        if(!tick(now)||phase_!=InventoryPosePhase::Ready||hand!=hand_||
           binding.reservation!=binding_.reservation||binding.owner!=binding_.owner||binding.tool!=binding_.tool)return false;
        cancel();return true;
    }
    uint64_t token()const{return token_;}
    uint64_t hand()const{return hand_;}
    int64_t prediction()const{return prediction_;}
    float squeeze()const{return squeeze_;}
    const InventoryPoseSource& source()const{return source_;}
    const InventoryPoseBinding& binding()const{return binding_;}
    InventoryPosePhase phase()const{return phase_;}
};
}
