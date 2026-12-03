// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
namespace bvr {
bool prepareSaveSchemaProbe(uintptr_t base,LogFunction logger);
void flushSaveSchemaProbe();
}
