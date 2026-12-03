// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <initializer_list>
namespace bvr {
enum class FrameBindingLevel {Core,Extra,Touch};
struct FrameBindingResult {
    bool accepted=false,touch=false,extra=false;
    const char* shoulder=nullptr;
};
// Steamworks documents bumper; Valve's Unity profile documents shoulder.
// Prefer complete bindings on either spelling before losing touch or buttons.
// A rejected suggestion does not establish any capabilities.
template<class Suggest> FrameBindingResult negotiateFrameBindings(Suggest&& suggest) {
    for(auto level:{FrameBindingLevel::Touch,FrameBindingLevel::Extra})
        for(const char* spelling:{"bumper","shoulder"})
            if(suggest(spelling,level))return {true,level==FrameBindingLevel::Touch,true,spelling};
    // All indispensable controls and both menu buttons survive an unsupported
    // shoulder path. No shoulder or contact-release proof is claimed here.
    if(suggest(nullptr,FrameBindingLevel::Core))return {true,false,false,nullptr};
    return {};
}
}
