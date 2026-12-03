// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
namespace bvr {
class InventoryGripContinuity;
// SOMA HD/HK: a missed press never acquires an object touched while still held.
// Associate input with ONE completed outer physics step, not a render counter
// or the incremented counter of the next pre-solver pass.
class HandGripEdge {
public:
    // Diagnostics only (R24 support-zone continuity): how many times and why
    // this edge last reset. 0 external, 1 sample invalid, 2 sample new body or
    // generation, 3 sample went backwards, 4 sample gap > 100 ms, 5 beginStep
    // body/step mismatch. Never read by any decision.
    void reset() {resetFor(0);}
    struct Observation { uint64_t body,generation,sampleTime; int64_t press,consumed; bool pressed; uint32_t resets; uint8_t resetWhy; };
    Observation observe()const{return {body,generation,sampleTime,activePress,consumedPress,pressed,resets,resetWhy};}
    struct ClosingReceipt {uint64_t generation=0,time=0,deadline=0;int64_t frame=0,press=0;};
    ClosingReceipt closingReceipt(uint64_t ticket,uint64_t now)const {
        return ticket==body&&closingDeadline>now&&pressed&&activePress>0&&!consumedPress&&fresh(now)
            ?ClosingReceipt{generation,sampleTime,closingDeadline,lastFrame,activePress}:ClosingReceipt{};
    }
    // Only an explicit free-hand geometry replacement can restore this value
    // receipt. No contact edge is published; the warmed hand must touch anew.
    bool resumeClosing(const ClosingReceipt& saved,uint64_t ticket,uint64_t inputEpoch,
                       int64_t frame,uint64_t now,bool active,float squeeze) {
        if(!ticket||!saved.press||saved.generation!=inputEpoch||frame<=saved.frame||
           now<saved.time||now-saved.time>100||now>=saved.deadline||!active||
           !std::isfinite(squeeze)||squeeze<=.55f||squeeze>1||consumedPress||activePress||pending||published)return false;
        reset();body=ticket;generation=inputEpoch;lastFrame=frame;sampleTime=now;
        pressed=true;activePress=saved.press;closingDeadline=saved.deadline;return true;
    }
    // Dispatcher entry, BEFORE any permission callback. Closing contact gets
    // one attempt only. Ordinary original edges retain their existing route.
    bool beginDispatch(uint64_t ticket,uint64_t step,uint64_t now,bool closing,bool contact) {
        if(ticket!=body||step!=physicsStep||!completed||!pressed||!fresh(now)||consumedPress||
           stepInput<activePress)return false;
        if(dispatchStep==step)return false;
        // R88 (user on 1817: grabs spotty): a contact that the dispatcher cannot grab (nothing eligible,
        // a static part out of reach) no longer ends the closing window. The window is spent only when a
        // grab actually begins, which consumes the press (consume() clears closingDeadline), so a native
        // interaction callback still runs at most once per press.
        if(published){dispatchStep=step;return true;}
        if(!closing||!closingDeadline||now>=closingDeadline){closingDeadline=0;return false;}
        if(!contact)return false;
        dispatchStep=closingDispatchStep=step;published=activePress;return published>0;
    }
    bool closingDispatch(uint64_t step)const{return step&&step==closingDispatchStep;}
    void cancelClosing(){closingDeadline=0;}
    // R17 curl catch for grip ZONES (user 2026-11-12: "They should get the curl
    // catch, like in SOMA VR"). The ordinary grab's closing receipt above needs
    // a physical contact; a zone (a radius around a part) has none, so the
    // current uninterrupted, unconsumed press stays claimable for 200 ms after
    // it began, while the hand curls. Claimed once (consumeCatch); a released
    // grip, a later press or an expired window never qualifies.
    int64_t catchPress(uint64_t ticket,uint64_t now)const {
        return ticket&&ticket==body&&pressed&&activePress>0&&!consumedPress&&fresh(now)&&
            pressStamp&&now>=pressStamp&&now-pressStamp<200?activePress:0;
    }
    bool consumeCatch(uint64_t ticket,int64_t press,uint64_t now) {
        if(press<=0||catchPress(ticket,now)!=press)return false;
        consumedPress=press;pending=published=0;closingDeadline=0;return true;
    }
    // R14 remote grab only: the current uninterrupted, unconsumed press keeps
    // its one closing-contact attempt while its own pull is renewed (<= 1 s
    // ahead per call). No edge is published here; contact still decides.
    bool extendClosing(uint64_t ticket,uint64_t now,uint64_t deadline) {
        if(ticket!=body||!pressed||activePress<=0||consumedPress||!fresh(now)||deadline<=now||deadline>now+1000)return false;
        if(deadline>closingDeadline)closingDeadline=deadline;
        return true;
    }
    // Retention only: never action or acquisition authority. A processing gap
    // cannot manufacture a release of an already consumed, still-held press.
    bool staleOwned(uint64_t ticket,uint64_t inputEpoch,int64_t press,uint64_t now)const {
        return ticket&&ticket==body&&inputEpoch&&inputEpoch==generation&&press>0&&
            pressed&&(consumedPress==press||adoptedPress==press)&&now>=sampleTime&&now-sampleTime>100;
    }
    int64_t pendingFreshPress(uint64_t ticket,uint64_t now)const {
        return ticket==body&&pressed&&!consumedPress&&fresh(now)?pending:0;
    }
    struct NeutralArming {uint64_t generation=0,time=0;int64_t frame=0;};
    NeutralArming neutralArming(uint64_t ticket,uint64_t now)const {
        return ticket==body&&armed&&!pressed&&!pending&&!published&&!activePress&&!consumedPress&&fresh(now)
            ?NeutralArming{generation,sampleTime,lastFrame}:NeutralArming{};
    }
    // Same-hand geometry replacement only. A new UNPRESSED warmed sample is
    // required. Never migrate an edge, acquisition or held-press identity.
    bool resumeNeutral(const NeutralArming& saved,uint64_t ticket,uint64_t inputEpoch,
                       int64_t frame,uint64_t now,bool active,float squeeze) {
        if(!saved.generation||saved.generation!=inputEpoch||!ticket||!active||
           frame<=saved.frame||now<saved.time||now-saved.time>100||
           !std::isfinite(squeeze)||squeeze<0||squeeze>.55f||pressed||pending||published||activePress||consumedPress)
            return false;
        reset();body=ticket;generation=inputEpoch;lastFrame=frame;sampleTime=now;armed=true;
        return true;
    }
    // An exact, bounded inventory-source receipt has already claimed this
    // press. This does not publish a contact edge or permit a second claim.
    bool sampleClaimed(uint64_t ticket,uint64_t inputEpoch,int64_t frame,uint64_t now,
                       bool active,float squeeze,int64_t acquisitionPress){
        if(acquisitionPress>0&&consumedPress==acquisitionPress){
            // A queued pickup receipt is not yet a hold: an inactive sample still cancels it.
            if(!active){sample(ticket,inputEpoch,frame,now,active,squeeze);return false;}
            return sampleOwned(ticket,inputEpoch,frame,now,active,squeeze,acquisitionPress);
        }
        sample(ticket,inputEpoch,frame,now,active,squeeze);return false;
    }
    // The native caller must prove an already accepted exact hold binding.
    // Renew only from a NEW currently valid sample after a processing gap;
    // this never republishes the old contact edge or authorizes acquisition.
    bool sampleOwned(uint64_t ticket,uint64_t inputEpoch,int64_t frame,uint64_t now,
                     bool active,float squeeze,int64_t acquisitionPress){
        const bool matching=ticket&&ticket==body&&inputEpoch&&inputEpoch==generation&&acquisitionPress>0&&
            pressed&&(activePress==acquisitionPress||consumedPress==acquisitionPress||adoptedPress==acquisitionPress);
        if(matching&&lastFrame>0&&frame>lastFrame&&now>=sampleTime&&now-sampleTime>100&&active&&
           std::isfinite(squeeze)&&squeeze>=.28f&&squeeze<=1){
            lastFrame=frame;sampleTime=now;activePress=acquisitionPress;
            armed=false;pending=published=0;completed=false;stepInput=0;
            return true;
        }
        // R87 (user on 1783: lag spikes and tracking hiccups dropped held objects): an inactive
        // sample (pose/focus/presentation missing) of the exact owned press is a gap, not a release.
        // The press keeps its identity and ages into staleOwned; only a sampled open grip (or native
        // authority in the hold) ends it. Unowned presses keep the strict reset below.
        if(matching&&!active)return false;
        sample(ticket,inputEpoch,frame,now,active,squeeze);return false;
    }
    // R87 S1 (audit of 1787): during a pose gap the analog input can stay live. A NEW sample of the
    // exact owned press with the grip open (< .28, the caller filters dips) is the player letting go:
    // the press ends here, so the hold is released by the ordinary inactive-hold route. The sample
    // time is not renewed (no pose was observed), nothing is armed (a re-squeeze during the gap
    // cannot start a press) and no edge is published.
    bool openedWithoutPose(uint64_t ticket,uint64_t inputEpoch,int64_t press,int64_t frame,float squeeze){
        if(!ticket||ticket!=body||!inputEpoch||inputEpoch!=generation||press<=0||!pressed||
           !(activePress==press||consumedPress==press||adoptedPress==press)||frame<=lastFrame||
           !std::isfinite(squeeze)||squeeze<0||squeeze>=.28f)return false;
        pressed=armed=false;pending=published=0;activePress=consumedPress=adoptedPress=0;closingDeadline=0;
        return true;
    }
    void sample(uint64_t ticket,uint64_t inputEpoch,int64_t frame,uint64_t now,
                bool active,float squeeze) {
        if(!ticket||!inputEpoch||frame<=0||!active||!std::isfinite(squeeze)||squeeze<0||squeeze>1) {
            resetFor(1);return;
        }
        if(ticket!=body||inputEpoch!=generation) {resetFor(2);body=ticket;generation=inputEpoch;}
        if(frame==lastFrame)return; // repeated eye/render pass is not new input
        if(frame<lastFrame||now<sampleTime){resetFor(3);return;}
        if(lastFrame&&now-sampleTime>100){resetFor(4);body=ticket;generation=inputEpoch;}
        lastFrame=frame;sampleTime=now;
        if(squeeze<.28f) {armed=true;pressed=false;pending=0;published=0;activePress=0;consumedPress=adoptedPress=0;closingDeadline=0;return;}
        if(squeeze>.55f&&!pressed) {
            pressed=true;
            if(armed){activePress=pending=frame;consumedPress=0;closingDeadline=now+200;pressStamp=now;}
            armed=false;
        }
    }
    void beginStep(uint64_t ticket,uint64_t step,uint64_t now,bool eligible) {
        if(ticket!=body||!step||step<=physicsStep) {resetFor(5);return;}
        physicsStep=step;published=0;completed=false;stepInput=0;
        const auto edge=pending;pending=0; // consume even when no contact is possible
        // r87g60 (1789, tr-stallrollback: "Held release reason ... samePress=0 squeeze=1.00" on the step
        // after a solver rollback / refused drive): an ineligible step (hand target cleared) cancelled the
        // press a hold OWNS, so the hold was dropped with the grip closed. As finishStep (R37 U2 row 4), an
        // ineligible step still cancels an unconsumed press (no acquisition from it), never an owned one.
        if(!fresh(now)||!eligible){
            const bool owned=activePress>0&&(consumedPress==activePress||adoptedPress==activePress);
            armed=false;if(!owned)activePress=0;closingDeadline=0;return;
        }
        stepInput=lastFrame;
        if(pressed)published=edge;
    }
    void finishStep(uint64_t ticket,uint64_t step,bool valid) {
        // R37 U2 row 4 (reproduced, tr-twohandprop on 1431: "Native hand solver recovery: rollback=1",
        // then "Held release reason: ... gripHolding=0 ... samePress=0 squeeze=1.00"; also 1421 headset
        // L4): a rejected (rolled back) hand step cancelled the press identity even when a hold had
        // already consumed it, so the held chair, gun or slide was dropped with the grip still closed.
        // A rejected step still cancels an unconsumed press (no acquisition from it); a press a hold
        // owns (consumed or adopted) is kept: only the hand opening releases it.
        if(ticket!=body||step!=physicsStep||!valid){
            const bool owned=ticket==body&&activePress>0&&(consumedPress==activePress||adoptedPress==activePress);
            published=0;if(!owned)activePress=0;completed=false;stepInput=0;closingDeadline=0;return;
        }
        completed=true;
    }
    int64_t read(uint64_t ticket,uint64_t step,uint64_t now)const {
        return ticket==body&&step==physicsStep&&completed&&pressed&&fresh(now)?published:0;
    }
    bool consume(uint64_t ticket,uint64_t step,int64_t edge,uint64_t now) {
        if(edge<=0||read(ticket,step,now)!=edge)return false;
        published=0;consumedPress=edge;closingDeadline=0;return true;
    }
    uint64_t inputGeneration(uint64_t ticket,uint64_t step,int64_t edge,uint64_t now)const {
        return edge>0&&read(ticket,step,now)==edge?generation:0;
    }
    // Validate an already acquired hold using its original press identity.
    // This is deliberately not acquisition authority: read/consume still require
    // the one completed contact step. A later press cannot revive an old hold.
    bool holding(uint64_t ticket,uint64_t inputEpoch,int64_t acquisitionPress,uint64_t now)const {
        return ticket==body&&inputEpoch==generation&&acquisitionPress>0&&activePress==acquisitionPress&&pressed&&fresh(now);
    }
    // Read-only continuity evidence for a separately authorized inventory
    // handoff. Never substitutes for read/consume in world contact selection.
    bool heldIdentity(uint64_t ticket,uint64_t now,uint64_t& inputEpoch,int64_t& press)const {
        inputEpoch=0;press=0;
        if(ticket!=body||!completed||!pressed||activePress<=0||!fresh(now))return false;
        inputEpoch=generation;press=activePress;return true;
    }
    // R13 #9 (world-grabbed flare could not ignite, equipdrop 1149a "Flare
    // transfer refused: step=transfer"): the grab's press was consumed, then
    // the hand body was rebuilt for the equipped item's tool while the grip
    // stayed closed. The reset leaves pressed && !armed with no identity, so a
    // separately authorized inventory handoff found no continuity. This adopts
    // the CURRENT continuous press once (never a later press: a release sets
    // armed and clears pressed). Inventory continuity only: nothing is
    // published, read or consumed as a world-contact edge.
    bool adoptContinuingPress(uint64_t ticket,uint64_t now,uint64_t& inputEpoch,int64_t& press) {
        inputEpoch=0;press=0;
        if(ticket!=body||!completed||!pressed||armed||activePress||pending||published||lastFrame<=0||!fresh(now))return false;
        activePress=adoptedPress=lastFrame;
        inputEpoch=generation;press=activePress;return true;
    }
    int64_t completedInput(uint64_t ticket,uint64_t step,uint64_t now)const {
        return ticket==body&&step==physicsStep&&completed&&fresh(now)?stepInput:0;
    }
    bool consumed(uint64_t ticket,uint64_t inputEpoch,int64_t press,uint64_t now)const {
        return holding(ticket,inputEpoch,press,now)&&consumedPress==press;
    }
    // A separately accepted body-slot gesture can arrive after the original
    // contact edge's physics step. Claim its SAME continuing press once,
    // without publishing a new world-contact edge or accepting a later grip.
    bool claimAuthorizedSource(uint64_t ticket,uint64_t inputEpoch,int64_t press,uint64_t now) {
        if(!completed||consumedPress||!holding(ticket,inputEpoch,press,now))return false;
        pending=published=0;consumedPress=press;closingDeadline=0;return true;
    }
    // Observe BEFORE sample clears a released press. A missing pose/focus,
    // stale sample or replayed eye frame is cancellation, never a user drop.
    bool releasing(uint64_t ticket,uint64_t inputEpoch,int64_t press,int64_t frame,
                   uint64_t now,bool active,float squeeze)const {
        return active&&std::isfinite(squeeze)&&squeeze>=0&&squeeze<.28f&&
            frame>lastFrame&&frame>press&&consumed(ticket,inputEpoch,press,now);
    }
    // Inventory-source arbitration AFTER ordinary direct-grab dispatch. It
    // may claim an expired edge of this same uninterrupted press, but cannot
    // manufacture or republish an acquisition edge. The caller separately
    // owns an exact, bounded source grant and native inventory permission.
    bool claimProcessedSource(uint64_t ticket,uint64_t inputEpoch,int64_t press,uint64_t now) {
        if(!holding(ticket,inputEpoch,press,now)||!completed||stepInput<press||
           consumedPress==press||pending||(published&&published!=press))return false;
        published=0;consumedPress=press;closingDeadline=0;return true;
    }
    // Native caller must validate an exact saved-item restoration capability first.
    // No read/consume contact edge is published by this continuation.
    bool restoreConsumedHold325(uint64_t ticket,uint64_t inputEpoch,int64_t frame,uint64_t now,
                                uint64_t completedStep,float squeeze){
        if(!adoptInventoryHold(ticket,inputEpoch,frame,frame,now,completedStep,squeeze))return false;
        consumedPress=frame;return true;
    }
private:
    friend class InventoryGripContinuity;
    // Only the separate inventory-continuity wrapper can adopt a source hold.
    // It exposes no contact-edge read/consume API. The native caller must first
    // consume the exact source-specific pose grant and validate a warmed body.
    bool adoptInventoryHold(uint64_t ticket,uint64_t inputEpoch,int64_t press,int64_t frame,
                            uint64_t now,uint64_t completedStep,float squeeze){
        if(!ticket||!inputEpoch||press<=0||frame<press||!completedStep||!std::isfinite(squeeze)||
           squeeze<.28f||squeeze>1||armed||activePress||pending||published||
           (body&&(body!=ticket||generation!=inputEpoch))||frame<lastFrame||now<sampleTime||
           (lastFrame&&now-sampleTime>100))return false;
        body=ticket;generation=inputEpoch;lastFrame=frame;sampleTime=now;physicsStep=completedStep;
        pressed=completed=true;activePress=press;pending=published=consumedPress=0;
        adoptedPress=press; // source receipt, not a world-contact edge
        // Adopting continuity does not assert that this render sample was
        // processed by the newly warmed body, nor publish a world-grab edge.
        stepInput=0;return true;
    }
    bool fresh(uint64_t now)const{return lastFrame>0&&now>=sampleTime&&now-sampleTime<=100;}
    void resetFor(uint8_t why){const auto count=resets+1;*this=HandGripEdge{};resets=count;resetWhy=why;}
    uint32_t resets=0;uint8_t resetWhy=0;
    uint64_t body=0,generation=0,sampleTime=0,physicsStep=0;
    uint64_t closingDeadline=0,dispatchStep=0,closingDispatchStep=0,pressStamp=0;
    int64_t lastFrame=0,pending=0,published=0,activePress=0,stepInput=0,consumedPress=0,adoptedPress=0;
    bool armed=false,pressed=false,completed=false;
};
}
