// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
namespace bvr {
bool prepareScriptTypeIdRepair(uintptr_t base,LogFunction log);
void flushScriptTypeIdRepairs();
uint32_t probeNativeScriptTypeId(void* engine,void* datatype,bool repair);
}
