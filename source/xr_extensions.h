// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace bvr {
struct OptionalXrExtensions {bool frame=false,hands=false,motionRange=false,gaze=false,clock=false,waist=false;};
// S26DG/DN: advertising an optional extension does not guarantee that the
// runtime will accept it at instance creation. Preserve required graphics
// support while falling back through the same optional feature boundaries.
template<class Create> bool createWithOptionalExtensions(OptionalXrExtensions& enabled,Create&& create) {
    if(!enabled.hands)enabled.motionRange=false;
    if(create(enabled))return true;
    if(enabled.waist){enabled.waist=false;if(create(enabled))return true;}
    if(enabled.clock){enabled.clock=false;if(create(enabled))return true;}
    if(enabled.motionRange){enabled.motionRange=false;if(create(enabled))return true;}
    if(enabled.frame){enabled.frame=false;if(create(enabled))return true;}
    // A rejected Frame profile must not discard working gaze/hand tracking.
    if(enabled.gaze){enabled.gaze=false;if(create(enabled))return true;}
    if(enabled.hands){enabled.hands=false;if(create(enabled))return true;}
    return false;
}
}
