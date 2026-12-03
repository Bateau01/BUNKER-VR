// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstring>
namespace bvr {
// Bunker tID is three 32-bit words, passed by address at the native ABI.
// The resolver uses a bucket byte, generation at +4 and slot index at +8.
// Preserve all bytes for native copies. The registered native opEquals ignores
// bytes 1..3: these opaque payload bytes are not part of entity identity.
struct EntityIdentity {
    uint32_t words[3]{};
    uint8_t bucket()const{return static_cast<uint8_t>(words[0]);}
    // Registered native tID_Invalid / tID::opEquals: byte bucket, generation,
    // slot. Do not resolve the cancelled-owner sentinel as a live entity.
    bool isInvalid()const{return bucket()==0xffu&&words[1]==UINT32_MAX&&words[2]==UINT32_MAX;}
    bool operator==(const EntityIdentity& other)const {
        return bucket()==other.bucket()&&words[1]==other.words[1]&&words[2]==other.words[2];
    }
    bool operator!=(const EntityIdentity& other)const{return !(*this==other);}
};
static_assert(sizeof(EntityIdentity)==12&&alignof(EntityIdentity)==4,"Bunker tID ABI");
inline EntityIdentity copyEntityIdentity(const void* nativeID) {
    EntityIdentity result;std::memcpy(&result,nativeID,sizeof(result));return result;
}
}
