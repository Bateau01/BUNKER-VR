// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include <cstdint>
namespace bvr {
struct WeaponFireIdentity {
    uint64_t epoch=0,generation=0,step=0,hand=0;
    EntityIdentity item{};
    unsigned kind=2;
    bool valid()const{return epoch&&generation&&step&&hand&&kind<2&&!item.isInvalid();}
    bool operator==(const WeaponFireIdentity& other)const {
        return epoch==other.epoch&&generation==other.generation&&step==other.step&&hand==other.hand&&item==other.item&&kind==other.kind;
    }
};
// Engine-thread synchronous authorization only. No engine reference, timestamp
// grace period or later-frame shot is retained. Cancellation never reuses a
// serial, so an older scope cannot close a newly authorized dispatch.
class WeaponFirePermit {
public:
    uint64_t begin(const WeaponFireIdentity& value) {
        if(active||!value.valid()||serial==UINT64_MAX)return 0;
        identity=value;active=true;used=false;return ++serial;
    }
    bool consume(const WeaponFireIdentity& value) {
        if(!active||used||!value.valid()||!(identity==value))return false;
        used=true;return true;
    }
    void end(uint64_t scope){if(scope&&active&&scope==serial)cancel();}
    void cancel(){active=used=false;identity={};}
private:
    WeaponFireIdentity identity{};
    uint64_t serial=0;
    bool active=false,used=false;
};
}
