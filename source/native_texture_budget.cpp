// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_texture_budget.h"
#include "texture_budget.h"
#include "texture_budget_profile.h"
#include "target_profile.generated.h"
#include <atomic>
#include <cstring>
namespace bvr {
namespace {
std::atomic<bool> requested{false};
TextureBudgetLease lease;
uint64_t* threshold=nullptr;
LogFunction log=nullptr;
}
void initializeNativeTextureBudget(uintptr_t base,LogFunction logger) {
    log=logger;
    // This entry point runs once, after the runtime has verified the actual game hash.
    constexpr auto profile=textureBudgetProfile(targetSha256);
    if(!profile.manager || !matchesTextureBudgetReference(
            reinterpret_cast<const unsigned char*>(base+profile.manager+0x424),profile)) {
        log("Optional texture budget unavailable: Bunker upload comparison mismatch");return;
    }
    auto* budget=reinterpret_cast<uint64_t*>(base+profile.threshold);
    if(*budget!=TextureBudgetLease::native) {
        log("Optional texture budget unavailable: native threshold already changed");return;
    }
    threshold=budget;
}
void requestNativeTextureBudget(bool enabled) {requested.store(enabled,std::memory_order_release);}
bool nativeTextureBudgetAvailable(){return threshold!=nullptr;}
bool nativeTextureBudgetRequested(){return threshold&&requested.load(std::memory_order_acquire);}
unsigned nativeTextureBudgetMiB(){return threshold?static_cast<unsigned>(*threshold>>20):0;}
void stepNativeTextureBudget(bool running) {
    if(!threshold)return;
    const uint64_t before=*threshold;
    lease.step(running&&requested.load(std::memory_order_acquire),*threshold);
    if(before!=*threshold)log("Texture streaming threshold: %llu MiB; native upload rate and preload priority retained",
        static_cast<unsigned long long>(*threshold>>20));
}
}
