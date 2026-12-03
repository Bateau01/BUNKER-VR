// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "entity_identity.h"
#include <cmath>
#include <limits>
namespace bvr {
// A short synchronous authorization boundary around a native script callback.
// Opening permission is never authority to heal, debit or detach another item.
class HealthLidPermission {
    uint64_t serial_=0,active_=0,epoch_=0,generation_=0,left_=0,right_=0,stamp_=0;
    EntityIdentity owner_{};
    float progress_=0;
public:
    void cancel(){active_=0;}
    uint64_t issue(uint64_t epoch,uint64_t generation,EntityIdentity owner,
                   uint64_t left,uint64_t right,uint64_t now,float progress) {
        cancel();
        if(!epoch||!generation||!left||!right||!std::isfinite(progress)||progress<0||progress>=1||
           serial_==std::numeric_limits<uint64_t>::max())return 0;
        epoch_=epoch;generation_=generation;owner_=owner;left_=left;right_=right;
        stamp_=now;progress_=progress;active_=++serial_;return active_;
    }
    bool consume(uint64_t token,uint64_t epoch,uint64_t generation,EntityIdentity owner,
                 uint64_t left,uint64_t right,uint64_t now,float progress,bool permitted) {
        const bool accepted=active_&&token==active_&&permitted&&epoch==epoch_&&
            generation==generation_&&owner==owner_&&left==left_&&right==right_&&
            now>=stamp_&&now-stamp_<=100&&std::isfinite(progress)&&progress==progress_;
        cancel();return accepted;
    }
};
}
