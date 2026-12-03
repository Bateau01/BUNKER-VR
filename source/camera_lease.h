// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cstddef>
#include <cstring>

namespace bvr {
// Bunker executable-specific offsets. The caller must have verified the image
// profile and borrowed the current player camera on its owning engine thread.
// Never copy the whole object: its frustums contain owned storage.
struct CameraAccess {
    using Getter=void* (*)(void*);
    Getter view=nullptr,projection=nullptr,frustum=nullptr,extended=nullptr;
    bool valid() const {return view&&projection&&frustum&&extended;}
};
inline bool rigidMatrix(const Matrix& m) {
    for(float v:m.m) if(!std::isfinite(v)) return false;
    if(std::fabs(m.m[12])+std::fabs(m.m[13])+std::fabs(m.m[14])+std::fabs(m.m[15]-1)>.0001f) return false;
    for(unsigned a=0;a<3;++a) for(unsigned b=a;b<3;++b) {
        float dot=0;for(unsigned k=0;k<3;++k) dot+=m.m[4*a+k]*m.m[4*b+k];
        if(std::fabs(dot-(a==b?1.f:0.f))>.001f) return false;
    }
    const float determinant=m.m[0]*(m.m[5]*m.m[10]-m.m[6]*m.m[9])-
        m.m[1]*(m.m[4]*m.m[10]-m.m[6]*m.m[8])+m.m[2]*(m.m[4]*m.m[9]-m.m[5]*m.m[8]);
    return std::fabs(determinant-1)<.001f;
}
// R24 r24aa/r24ab: frames rebuilt from animated bone chains keep a small shear
// (basis dots up to ~.001). Each passes rigidMatrix, but composing two of them
// does not, which refused pump strokes and support-pose adoption at random.
// Rebuild a NEAR-rigid frame exactly orthonormal (Gram-Schmidt on rows, row 0
// kept, determinant +1). Anything further than `tolerance` from rigid, a
// reflection or a non-affine bottom row is refused, never silently corrected.
inline bool rigidifyNearRigid(Matrix& m,float tolerance=.01f) {
    for(float v:m.m)if(!std::isfinite(v))return false;
    if(std::fabs(m.m[12])+std::fabs(m.m[13])+std::fabs(m.m[14])+std::fabs(m.m[15]-1)>.0001f)return false;
    for(unsigned a=0;a<3;++a)for(unsigned b=a;b<3;++b){
        float d=0;for(unsigned k=0;k<3;++k)d+=m.m[4*a+k]*m.m[4*b+k];
        if(std::fabs(d-(a==b?1.f:0.f))>tolerance)return false;
    }
    float r0[3]{m.m[0],m.m[1],m.m[2]},r1[3]{m.m[4],m.m[5],m.m[6]};
    float l=std::sqrt(r0[0]*r0[0]+r0[1]*r0[1]+r0[2]*r0[2]);for(float& v:r0)v/=l;
    const float p=r1[0]*r0[0]+r1[1]*r0[1]+r1[2]*r0[2];for(unsigned k=0;k<3;++k)r1[k]-=r0[k]*p;
    l=std::sqrt(r1[0]*r1[0]+r1[1]*r1[1]+r1[2]*r1[2]);for(float& v:r1)v/=l;
    const float r2[3]{r0[1]*r1[2]-r0[2]*r1[1],r0[2]*r1[0]-r0[0]*r1[2],r0[0]*r1[1]-r0[1]*r1[0]};
    if(r2[0]*m.m[8]+r2[1]*m.m[9]+r2[2]*m.m[10]<=0)return false;
    for(unsigned k=0;k<3;++k){m.m[k]=r0[k];m.m[4+k]=r1[k];m.m[8+k]=r2[k];}
    m.m[12]=m.m[13]=m.m[14]=0;m.m[15]=1;
    return rigidMatrix(m);
}
class CameraLease {
public:
    CameraLease()=default;
    CameraLease(const CameraLease&)=delete;
    CameraLease& operator=(const CameraLease&)=delete;
    ~CameraLease() {restore();}
    bool acquire(void* camera,CameraAccess callbacks) {
        if(object||!camera||!callbacks.valid()) return false;
        auto bytes=static_cast<unsigned char*>(camera);
        int projectionType=0;std::memcpy(&projectionType,bytes+0x40,sizeof(projectionType));
        if(projectionType!=0) return false;
        callbacks.view(camera);callbacks.projection(camera);
        object=bytes;access=callbacks;
        for(auto& field:fields) std::memcpy(field.saved,object+field.offset,field.count);
        return true;
    }
    Matrix originalView() const {
        Matrix value{};
        if(object) std::memcpy(&value,fields[4].saved,sizeof(value));
        return value;
    }
    bool apply(const Matrix& worldFromEye,float fovY,float aspect) {
        if(!object||!rigidMatrix(worldFromEye)||!std::isfinite(fovY)||fovY<=0||fovY>=3.14159265f||
           !std::isfinite(aspect)||aspect<=0) return false;
        const Matrix view=inverseRigid(worldFromEye);
        const Vec3 position{worldFromEye.m[3],worldFromEye.m[7],worldFromEye.m[11]};
        Matrix rotation=view;rotation.m[3]=rotation.m[7]=rotation.m[11]=0;
        write(0x10,position);write(0x28,fovY);write(0x2c,aspect);
        write(0x64,Vec3{});write(0x70,int{1});
        write(0x78,view);write(0xb8,worldFromEye);write(0x1f8,rotation);
        write(0x6f8,float{0});write(0x6fc,float{0});
        object[0x6f1]=0;object[0x6f2]=1;object[0x6f4]=1;object[0x6f5]=1;
        access.frustum(object);access.extended(object);access.projection(object);
        return true;
    }
    void restore() {
        if(!object) return;
        for(const auto& field:fields) std::memcpy(object+field.offset,field.saved,field.count);
        // Rebuild native derived objects through their own code. Their allocation
        // identity survives both eyes; projection pointer caches need a separate
        // renderer invalidation at each eye boundary.
        object[0x6f4]=1;object[0x6f5]=1;
        access.frustum(object);access.extended(object);access.projection(object);
        object=nullptr;
    }
private:
    template<class T> void write(size_t offset,const T& value) {std::memcpy(object+offset,&value,sizeof(value));}
    struct Field {size_t offset,count;unsigned char saved[64]{};};
    Field fields[12]{{0x10,12},{0x28,8},{0x64,12},{0x70,4},
        {0x78,64},{0xb8,64},{0xf8,64},{0x1f8,64},
        {0x6f1,2},{0x6f4,2},{0x6f8,4},{0x6fc,4}};
    unsigned char* object=nullptr;
    CameraAccess access{};
};
}
