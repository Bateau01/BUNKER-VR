// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include "entity_identity.h"
#include <cstdint>
namespace bvr {
struct GrabIntentIdentity {
    uint64_t epoch=0,hand=0,step=0,revision=0,inputEpoch=0,scriptScope=0;
    int64_t press=0;
    uintptr_t world=0,contact=0,contactRaw=0,interaction=0,interactionRaw=0,owner=0;
    Vec3 point{};
    // Native acquisition fills these after validating both bodies. Authored
    // callbacks may move an otherwise live object without a physics step.
    Matrix contactPose{},interactionPose{};
    uintptr_t contactCollision=0,interactionCollision=0;
    EntityIdentity ownerID{};
};
// One synchronous script call stack may nominate one grab. This is identity
// tracking only, not permission and not ownership of the nominated bodies.
// Reentrant acquisition invalidates the outer transaction instead of replacing
// the object beneath SetupGrab/OnEnterState. Tokens never repeat after cancel.
class GrabIntent {
    uint64_t serial=0,token=0,scope=0;
    uintptr_t fencedOwner=0;
    bool valid=false;
    bool dispatched=false,completed=false,physicalSetup=false,committed=false;
    GrabIntentIdentity identity{};
public:
    bool busy()const{return token!=0;}
    // Value-only owner survives cancellation until the outer scope unwinds.
    // Otherwise a nested failed acquisition could unblock the original
    // owner's pending OnInteract preparation after its authored callback.
    uint64_t tokenForOwner(uintptr_t owner)const{return owner&&owner==fencedOwner?token:0;}
    // Keep the scope occupied after invalidation. A third recursive attempt
    // must not enter after the second attempt has invalidated the first.
    void cancel(){valid=false;dispatched=completed=physicalSetup=committed=false;identity={};}
    uint64_t begin(const GrabIntentIdentity& value) {
        if(busy()){cancel();return 0;}
        if(serial==UINT64_MAX||!value.epoch||!value.hand||!value.step||!value.revision||!value.inputEpoch||!value.scriptScope||value.press<=0||
           !value.world||!value.contact||!value.contactRaw||!value.interaction||!value.interactionRaw||
           !value.owner||!finite(value.point))return 0;
        identity=value;scope=value.scriptScope;fencedOwner=value.owner;valid=true;token=++serial;return token;
    }
    const GrabIntentIdentity* read(uint64_t requested)const {
        return valid&&token&&requested==token?&identity:nullptr;
    }
    // Successful native preparation must precede any physical ownership
    // commit. A second OnInteract preparation in this transaction is reentry,
    // not another permission to run authored pickup/callback effects.
    bool prepareDispatch(uint64_t requested) {
        if(!read(requested))return false;
        if(dispatched){cancel();return false;}
        dispatched=true;return true;
    }
    bool wasDispatched(uint64_t requested)const{return read(requested)&&dispatched;}
    // A successful legacy OnInteract can still have installed desktop mass,
    // velocity and player-state ownership. Only the explicit physical semantic
    // branch may acknowledge setup, while that one native dispatch is active.
    bool acceptPhysicalSetup(uint64_t requested) {
        if(!read(requested)||!dispatched||completed)return false;
        if(physicalSetup){cancel();return false;}
        physicalSetup=true;return true;
    }
    bool completeDispatch(uint64_t requested,bool accepted) {
        if(!read(requested))return false;
        if(!accepted||!dispatched||completed){cancel();return false;}
        completed=true;return true;
    }
    bool commit(uint64_t requested,GrabIntentIdentity& out) {
        out={};
        if(!read(requested)||!completed||!physicalSetup||committed)return false;
        out=identity;committed=true;return true;
    }
    void finish(uint64_t requested){if(token&&requested==token){cancel();token=scope=0;fencedOwner=0;}}
    // Engine script execution returns on both ordinary completion and script
    // exceptions. An omitted Finish must never poison every subsequent grip.
    // Keep scope separately: cancellation has already erased the borrowed IDs.
    void finishScope(uint64_t completed){if(scope&&completed==scope)finish(token);}
};
}
