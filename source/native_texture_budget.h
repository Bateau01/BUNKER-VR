// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
namespace bvr {
void initializeNativeTextureBudget(uintptr_t base,LogFunction logger);
// Native VR settings preference; default is off. No flag-file/env override.
void requestNativeTextureBudget(bool enabled);
bool nativeTextureBudgetAvailable();
bool nativeTextureBudgetRequested();
unsigned nativeTextureBudgetMiB();
// Game/graphics owner only. Pass false on suspend, stop and graphics teardown.
void stepNativeTextureBudget(bool running);
}
