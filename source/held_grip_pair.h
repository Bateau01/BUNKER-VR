// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
enum class HeldPairRelation {Unknown,Disconnected,Connected};
enum class HeldDriveRole {None,Full,Point,Passive};
struct HeldGripIdentity {
    uint64_t body=0,epoch=0;
    uintptr_t world=0,owner=0;
};
// HQ: property ownership includes every connected body, but force ownership
// belongs to the two actual grabbed segments. Never infer an anchor from the
// fact that a hand shares a sibling's gravity/collision flags.
// Caller proves topology synchronously; this table never caches a graph.
class HeldGripPair {
    struct Slot {HeldGripIdentity identity{};uint64_t order=0;};
    Slot slots[2]{};
    uint64_t serial=0;
    static bool same(const HeldGripIdentity& a,const HeldGripIdentity& b) {
        return a.body==b.body&&a.epoch==b.epoch&&a.world==b.world&&a.owner==b.owner;
    }
public:
    // Stage a copy alongside the native property transaction. A different
    // anchor cannot silently replace a live grab, even on the same owner.
    bool attach(unsigned side,const HeldGripIdentity& id) {
        if(side>=2||!id.body||!id.epoch||!id.world||!id.owner)return false;
        auto& slot=slots[side];
        if(slot.order)return same(slot.identity,id);
        if(serial==UINT64_MAX)return false;
        slot={id,++serial};return true;
    }
    const HeldGripIdentity* at(unsigned side)const {
        return side<2&&slots[side].order?&slots[side].identity:nullptr;
    }
    void release(unsigned side){if(side<2)slots[side]={};}
    bool preferCaughtHandle(unsigned side,const HeldGripIdentity& handle,const HeldGripIdentity& pump){
        if(side>1||!slots[side].order||!slots[1-side].order||handle.body==pump.body||
           handle.owner!=pump.owner||handle.epoch!=pump.epoch||handle.world!=pump.world||
           !same(slots[side].identity,handle)||!same(slots[1-side].identity,pump))return false;
        if(slots[side].order>slots[1-side].order){
            auto old=slots[side].order;slots[side].order=slots[1-side].order;slots[1-side].order=old;
        }
        return true;
    }
    void retire(uint64_t ticket){for(auto& slot:slots)if(slot.identity.body==ticket)slot={};}
    HeldDriveRole role(unsigned side,const HeldGripIdentity& id,HeldPairRelation relation)const {
        if(side>=2||!slots[side].order||!same(slots[side].identity,id))return HeldDriveRole::None;
        const auto& other=slots[1-side];
        if(!other.order)return HeldDriveRole::Full;
        const auto& peer=other.identity;
        if(peer.epoch!=id.epoch||peer.world!=id.world||peer.owner!=id.owner)return HeldDriveRole::Full;
        if(id.body!=peer.body) {
            if(relation==HeldPairRelation::Unknown)return HeldDriveRole::None;
            if(relation==HeldPairRelation::Disconnected)return HeldDriveRole::Full;
        }
        if(slots[side].order<other.order)return HeldDriveRole::Full;
        return id.body==peer.body?HeldDriveRole::Passive:HeldDriveRole::Point;
    }
};
}
