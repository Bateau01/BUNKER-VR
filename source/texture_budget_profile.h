// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstring>
#include "bunker_edition.h"

namespace bvr {
struct TextureBudgetProfile {
    uintptr_t manager;
    uintptr_t threshold;
};

inline constexpr TextureBudgetProfile textureBudgetProfile(std::string_view gameHash) {
    const auto edition=bunkerEdition(gameHash);
    return {retailAddress(edition,0x3c29d0,0x3bb640),
            retailAddress(edition,0x9828f0,0x94b8f0)};
}

// Both retail 1.9 upload managers compare r8 against the same 64-bit
// streaming threshold at +0x424. The neighboring global used on entry
// controls a different limit. Verify the exact reference before writing.
inline bool matchesTextureBudgetReference(const unsigned char* instruction,
                                          TextureBudgetProfile profile) {
    if(!profile.manager || std::memcmp(instruction,"\x4c\x3b\x05",3)!=0) return false;
    int32_t displacement;
    std::memcpy(&displacement,instruction+3,sizeof(displacement));
    return int64_t(profile.manager)+0x424+7+displacement==int64_t(profile.threshold);
}
}
