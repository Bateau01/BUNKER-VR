// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// Explicit user intent, not a pose or an engine-object lease. Menu time does
// not expire intent; world/input replacement does. Application is one-shot.
class CameraCenter {
public:
    bool request(uint64_t e,uint64_t g,bool available){
        if(!e||!g||!available)return false;
        epoch=e;generation=g;pending=true;status=1;return true;
    }
    bool ready(uint64_t e,uint64_t g,bool gameplay){
        if(pending&&(e!=epoch||g!=generation))cancel();
        return pending&&gameplay;
    }
    bool applied(uint64_t e,uint64_t g){
        if(!ready(e,g,true))return false;
        pending=false;status=2;++completed;return true;
    }
    bool queued()const{return pending;}
    uint64_t count()const{return completed;}
    unsigned state()const{return status;}
    void cancel(){if(pending)status=3;pending=false;epoch=generation=0;}
private:
    uint64_t epoch=0,generation=0,completed=0;bool pending=false;unsigned status=0;
};
}
