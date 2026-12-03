// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "camera_lease.h"
#include <cstdint>

namespace bvr {
template<class T> T nativeRead(const void* object,size_t offset) {
    T value{};std::memcpy(&value,static_cast<const unsigned char*>(object)+offset,sizeof(value));return value;
}
template<class T> void nativeWrite(void* object,size_t offset,const T& value) {
    std::memcpy(static_cast<unsigned char*>(object)+offset,&value,sizeof(value));
}
// Scalar time only. Never snapshot the post composite's owned framebuffer
// pointers (+370/+378 in Bunker, unlike SOMA's +370/+374 scalar clock fields).
class RenderTime {
public:
    RenderTime(void* renderer,void* post,float* ambientTime=nullptr):renderer(renderer),post(post),ambientTime(ambientTime) {
        if(renderer) rendererClock=nativeRead<float>(renderer,0x484);
        if(post) {postDelta=nativeRead<float>(post,0x380);postClock=nativeRead<float>(post,0x384);}
        if(ambientTime)ambientClock=*ambientTime;
    }
    void rewind() const {
        if(renderer)nativeWrite(renderer,0x484,rendererClock);
        if(post) {nativeWrite(post,0x380,postDelta);nativeWrite(post,0x384,postClock);}
        if(ambientTime)*ambientTime=ambientClock;
    }
private:
    void* renderer;void* post;float* ambientTime;
    float rendererClock=0,postDelta=0,postClock=0,ambientClock=0;
};
// Both native projection setters cache the matrix address, not its contents.
// Mutating the camera's stable matrix storage requires invalidation, never
// restoring the stale pointer after new cached matrix contents were generated.
inline void invalidateProjection(void* renderer,void* post) {
    if(renderer)nativeWrite(renderer,0x30,static_cast<void*>(nullptr));
    if(post)nativeWrite(post,0x30,static_cast<void*>(nullptr));
}
struct EyeHistory {
    uint64_t epoch=0,frame=0,inputEpoch=0;
    void* viewport=nullptr;
    Matrix views[2]{};
    bool valid[2]{};
    void begin(uint64_t generation,uint64_t nextFrame,void* currentViewport,uint64_t inputGeneration=0) {
        if(epoch!=generation||viewport!=currentViewport||frame+1!=nextFrame||inputEpoch!=inputGeneration) {
            valid[0]=valid[1]=false;
        }
        epoch=generation;frame=nextFrame;viewport=currentViewport;inputEpoch=inputGeneration;
    }
    Matrix previous(unsigned eye,const Matrix& current) const {return valid[eye]?views[eye]:current;}
    void finish(unsigned eye,const Matrix& current) {views[eye]=current;valid[eye]=true;}
    void reset() {*this=EyeHistory{};}
};
}
