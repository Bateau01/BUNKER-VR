// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "render_state.h"
#include <algorithm>

namespace bvr {
// S26FH/FM: atomic yaw/pitch anchors, current-frame head-centre translation,
// no eye-dependent anchor or stale early-frame camera position.
class GuiComfort {
public:
    bool update(const Matrix& head,uint64_t generation,uint64_t content,bool visible) {
        if(!rigidMatrix(head))return false;
        float x=-head.m[2],y=-head.m[6],z=-head.m[10];
        float horizontal=std::sqrt(x*x+z*z);
        if(horizontal<.0001f)return false;
        // SOMA s26n.c 1687-1689: panels never spawn beyond +-35 deg pitch.
        float nextYaw=std::atan2(x,-z),nextPitch=std::clamp(std::atan2(y,horizontal),-.6109f,.6109f);
        constexpr float pi=3.14159265358979323846f;
        float error=std::remainder(nextYaw-yaw,2*pi);
        if(!valid||generation!=epoch||(visible&&(!wasVisible||content!=fingerprint))||
           std::fabs(error)>pi/6||std::fabs(nextPitch-pitch)>pi/9) {
            yaw=nextYaw;pitch=nextPitch;
        }
        valid=true;epoch=generation;fingerprint=content;wasVisible=visible;
        position={head.m[3],head.m[7],head.m[11]};return true;
    }
    Matrix matrix(float width,float distance,float lift) const {
        float fx=std::sin(yaw),fz=-std::cos(yaw),c=std::cos(pitch),s=std::sin(pitch);
        Vec3 right{-fz,0,fx},up{-fx*s,c,-fz*s},forward{fx*c,s,fz*c};
        Matrix m=identity();float r[]{right.x,right.y,right.z},u[]{up.x,up.y,up.z},f[]{forward.x,forward.y,forward.z};
        float p[]{position.x,position.y,position.z};
        for(unsigned a=0;a<3;++a) {
            m.m[a*4]=r[a];m.m[a*4+1]=u[a];m.m[a*4+2]=-f[a];
            m.m[a*4+3]=p[a]+distance*f[a]-.5f*width*r[a]+lift*u[a];
        }
        return m;
    }
    void reset(){*this=GuiComfort{};}
private:
    bool valid=false,wasVisible=false;uint64_t epoch=0,fingerprint=0;
    float yaw=0,pitch=0;Vec3 position{};
};
// Mutate only scalar geometry and cached matrix fields of a borrowed cGuiSet.
// Native material/queue/texture ownership never crosses the lease boundary.
class GuiSurfaceLease {
public:
    GuiSurfaceLease()=default;
    GuiSurfaceLease(const GuiSurfaceLease&)=delete;
    GuiSurfaceLease& operator=(const GuiSurfaceLease&)=delete;
    ~GuiSurfaceLease(){restore();}
    bool acquire(void* set,const Matrix& world,float width) {
        if(object||!set||!rigidMatrix(world)||!std::isfinite(width)||width<=0)return false;
        float w=nativeRead<float>(set,0xfc),h=nativeRead<float>(set,0x100);
        float z0=nativeRead<float>(set,0x10c),z1=nativeRead<float>(set,0x110);
        float zoom=nativeRead<float>(set,0xf8);
        if(!(w>0&&w<32768&&h>0&&h<32768&&std::isfinite(z0)&&std::isfinite(z1)&&z1>z0&&zoom>0&&zoom<100))return false;
        object=static_cast<unsigned char*>(set);
        for(auto& field:fields)std::memcpy(field.saved,object+field.offset,field.count);
        nativeWrite(set,0x134,static_cast<unsigned char>(0)); // cull off, two-sided
        nativeWrite(set,0x135,static_cast<unsigned char>(1));
        nativeWrite(set,0x138,width);nativeWrite(set,0x13c,width*h/w);nativeWrite(set,0x140,1.f);
        nativeWrite(set,0x144,world);return true;
    }
    void restore() {
        if(!object)return;
        for(const auto& field:fields)std::memcpy(object+field.offset,field.saved,field.count);
        object=nullptr;
    }
private:
    struct Field {size_t offset,count;unsigned char saved[64]{};};
    // Rendering updates +114..120 virtual-to-pixel cache and +188 MVP.
    Field fields[5]{{0x114,16},{0x134,2},{0x138,12},{0x144,64},{0x188,64}};
    unsigned char* object=nullptr;
};
}
