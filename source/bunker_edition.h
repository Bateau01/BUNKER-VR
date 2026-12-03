// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string_view>

namespace bvr {
enum class BunkerEdition { unknown, steam, epic };

constexpr BunkerEdition bunkerEdition(std::string_view hash) {
    if(hash=="0ff4a67d332fe8490f69d3a8219bacef120195729a7fcd62b1399455256ae519")
        return BunkerEdition::steam;
    if(hash=="377664ba3e6fc84d4f9b04a75a1534868467106e7135fa951167e2c223c2dbd5")
        return BunkerEdition::epic;
    return BunkerEdition::unknown;
}

constexpr uintptr_t retailAddress(BunkerEdition edition,uintptr_t steam,uintptr_t epic) {
    if(edition==BunkerEdition::steam)return steam;
    if(edition==BunkerEdition::epic)return epic;
    return 0;
}
}
