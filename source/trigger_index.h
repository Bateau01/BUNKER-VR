// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_tool_pose.h"
#include <algorithm>
#include <cmath>
namespace bvr {
// R37 U3 row 8 (user on 1421: "when dry firing my revolver or shotgun, my fingers never
// articulated"; decision 2026-11-16: the index finger follows the trigger on guns AND on
// trigger-operated tools, every other grip keeps Henri's fixed pose).
//
// Display only. The drawn index joints are blended per render between two authored poses
// by the trigger value of THIS render's input; the collision shape, its staged trigger-
// stroke swap and every fire gate are unchanged.
//  - Guns (Henri's revolver / shotgun grip, staged or still aligning): from the gun's idle
//    index (on the trigger) to its pressed index. The shot fires at .72 (weaponTriggerStep's
//    hysteresis on-edge), so the drawn finger reaches the pressed pose exactly there.
//  - Trigger tools (the lighter in its three holds; the flare as decided): from the open
//    index (free-hand pose, finger lifted) to Henri's authored index, which is the
//    full-flexion endpoint. A resting (touched) trigger shows the finger on it (.6), as the
//    mechanism grips do. Both endpoints are authored poses, so the drawn index is never
//    driven past the item (it never closes beyond the authored wrap / pressed trigger).
inline constexpr float gunIndexFireTrigger=.72f;
inline float gunIndexDrawWeight(float trigger){
    if(!std::isfinite(trigger))return 0.f;
    return std::clamp(trigger/gunIndexFireTrigger,0.f,1.f);
}
inline float toolIndexDrawWeight(float trigger,bool touched){
    const float t=std::isfinite(trigger)?std::clamp(trigger,0.f,1.f):0.f;
    return std::max(t,touched?.6f:0.f);
}
inline bool triggerIndexTool(HandTool tool){
    return tool==HandTool::Lighter||tool==HandTool::LighterLit||tool==HandTool::MolotovLighter||tool==HandTool::Flare;
}
}
