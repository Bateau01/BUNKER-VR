// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
namespace bvr {
enum class ReleaseProfile { Unknown, Frame, Index };
struct ContactAction {bool active=false,touched=false;};
struct ReleaseEvidence {uint32_t known=0,touched=0,released=0;bool verified=false;};
inline ReleaseEvidence controllerRelease(ReleaseProfile profile,bool bindingsAccepted,
        const ContactAction (&touch)[3],bool triggerActive,float trigger,
        bool squeezeActive,float squeeze) {
    ReleaseEvidence result;
    if(profile==ReleaseProfile::Unknown||!bindingsAccepted)return result;
    result.verified=true;
    triggerActive=triggerActive&&std::isfinite(trigger)&&trigger>=0&&trigger<=1;
    squeezeActive=squeezeActive&&std::isfinite(squeeze)&&squeeze>=0&&squeeze<=1;
    for(unsigned group=0;group<3;++group) {
        auto contact=touch[group];
        // S26EE: Index has no squeeze/touch sensor. Only its active analog
        // squeeze value can supply middle/ring/little release evidence.
        if(profile==ReleaseProfile::Index&&group==2)
            contact={squeezeActive,squeezeActive&&squeeze>.02f};
        const uint32_t mask=group==0?1u:group==1?2u:28u;
        if(!contact.active)continue;
        result.known|=mask;
        if(contact.touched)result.touched|=mask;
        const bool analogKnown=group==0||(group==1?triggerActive:squeezeActive);
        const float analog=group==0?0:group==1?trigger:squeeze;
        if(!contact.touched&&analogKnown&&analog<=.02f)result.released|=mask;
    }
    return result;
}
}
