// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
namespace bvr {
bool prepareNativeMouseFocus(uintptr_t imageBase,bool background,LogFunction log);
void reportNativeMouseFocus();
}
