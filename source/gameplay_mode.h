// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <windows.h>
namespace bvr {
// Production launch enables the existing tracked runtime. Diagnostics remain
// opt-in for isolated fixtures; this flag never selects simulated tracking.
inline bool gameplayRequested() {
    wchar_t value[4]{};
    return GetEnvironmentVariableW(L"BUNKER_VR_GAMEPLAY",value,4)==1&&value[0]==L'1';
}
}
