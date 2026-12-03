// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include <cstdint>
namespace bvr {
// Value-only, engine-thread-owned central-head publication. No native objects.
struct AudioHead {
    Matrix world{};
    uint64_t epoch=0,worldId=0,generation=0,stamp=0;
    void clear(){epoch=worldId=generation=stamp=0;}
    bool publish(const Matrix& pose,uint64_t e,uint64_t w,uint64_t g,uint64_t now){
        if(!e||!w||!g||!now||!rigidMatrix(pose)){clear();return false;}
        world=pose;epoch=e;worldId=w;generation=g;stamp=now;return true;
    }
    bool current(uint64_t e,uint64_t w,uint64_t now)const{
        return epoch&&epoch==e&&worldId==w&&now>=stamp&&now-stamp<=100;
    }
    Vec3 position()const{return {world.m[3],world.m[7],world.m[11]};}
    Vec3 back()const{return {world.m[2],world.m[6],world.m[10]};}
    Vec3 up()const{return {world.m[1],world.m[5],world.m[9]};}
    void adapter(float (&out)[12])const{
        out[0]=world.m[3];out[1]=world.m[7];out[2]=world.m[11];
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)out[3+3*r+c]=world.m[4*r+c];
    }
};
struct AudioFrames {
    AudioHead pending,submitted,listener;
    bool active=false;
    void clear(){pending.clear();submitted.clear();listener.clear();active=false;}
    void begin(){pending.clear();}
    bool commit(bool success,uint64_t epoch,uint64_t world,uint64_t generation,uint64_t now){
        if(!success||pending.generation!=generation||!pending.current(epoch,world,now)){clear();return false;}
        submitted=pending;pending.clear();active=true;return true;
    }
    bool accept(bool allowed,uint64_t epoch,uint64_t world,uint64_t now){
        if(!allowed||!active||!submitted.current(epoch,world,now)){listener.clear();return false;}
        listener=submitted;return true;
    }
    bool listenerCurrent(uint64_t epoch,uint64_t world,uint64_t now)const{
        return active&&listener.current(epoch,world,now);
    }
};
}
