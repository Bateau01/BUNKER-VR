// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// Value-only mailbox. Both users are checked against the engine/input owner.
// States 0..4 match FingerReference; 5 unavailable, 6 pending request.
class FingerResetMenu {
public:
    void publish(unsigned state,unsigned seconds,bool capable,uint64_t now,uint64_t generation) {
        ready=capable;stamp=now;epoch=generation;count=seconds;
        if(!pending)status=rejected?4:(capable||state==4?state:5);
    }
    bool request(bool cancel,uint64_t now) {
        if(cancel){rejected=false;pending=2;requested=now;requestedEpoch=epoch;return true;}
        if(pending||!ready||now<stamp||now-stamp>100||status==1||status==2)return false;
        rejected=false;pending=1;requested=now;requestedEpoch=epoch;status=6;return true;
    }
    unsigned take(uint64_t now,uint64_t generation,bool capable) {
        unsigned result=pending;pending=0;
        if(result==1 && (!capable||generation!=requestedEpoch||now<requested||now-requested>100)) {
            rejected=true;status=4;return 0;
        }
        return result;
    }
    void unavailable(){pending=0;ready=rejected=false;count=0;status=5;stamp=epoch=0;}
    unsigned state()const{return status;}
    unsigned countdown()const{return count;}
private:
    bool ready=false,rejected=false;unsigned status=5,count=0,pending=0;
    uint64_t stamp=0,epoch=0,requested=0,requestedEpoch=0;
};
}
