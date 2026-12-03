// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include "camera_lease.h"
#include <cmath>
#include <cstdint>
namespace bvr {
// SOMA S26AG (surface_guard_ag.inc + surface_guard_core_ag.inc, SOMA VR
// 1.1.1): a FREE hand (no grip, no hold, warmed, not dormant) keeps up to four
// remembered planes from its CURRENT contacts with ownerless zero-mass world
// bodies. Planes are admitted only after four contact-free steps, refreshed
// while seen, and aged out after four unseen steps. When a solver result puts
// the hand hull below a plane, the position is pushed back along the planes
// (four passes, at most 10 cm), the rotation is bisected between the
// pre-solver and solved orientation (12 trials), the into-plane velocity is
// removed and the angular velocity scaled. Pure values: no engine pointers
// are dereferenced; `body` is an identity only.
struct SurfaceGuardHull {
    static constexpr unsigned capacity=80;
    Vec3 point[capacity]{};float radius[capacity]{};unsigned count=0;
    void add(Vec3 p,float r){if(count<capacity&&finite(p)&&std::isfinite(r)&&r>=0){point[count]=p;radius[count]=r;++count;}}
    void addBox(const Matrix& frame,Vec3 size) {
        for(unsigned mask=0;mask<8;++mask){
            const Vec3 local{size.x*((mask&1)?.5f:-.5f),size.y*((mask&2)?.5f:-.5f),size.z*((mask&4)?.5f:-.5f)};
            add(transform(frame,local),0);
        }
    }
    // Capsule along the frame's X axis (Newton/HPL capsule convention).
    void addCapsule(const Matrix& frame,float r,float height) {
        float half=height*.5f-r;if(half<0)half=0;
        add(transform(frame,{half,0,0}),r);add(transform(frame,{-half,0,0}),r);
    }
};
class SurfaceGuard {
public:
    struct Plane {Vec3 n{};float floor=0;const void* body=nullptr;unsigned age=0;bool seen=false;};
    static constexpr unsigned maxPlanes=4;
    void reset(){count=0;clear=0;admitted=false;}
    void setHull(const SurfaceGuardHull& value){hull=value;reset();}
    bool ready()const{return hull.count>0;}
    unsigned planes()const{return count;}
    bool isAdmitted()const{return admitted;}
    void beginContacts(){for(unsigned i=0;i<count;++i)plane[i].seen=false;}
    // `pre` = the hand's pre-solver pose (decides the plane's outward side).
    void contactPlane(const void* body,Vec3 point,Vec3 normal,const Matrix& pre) {
        if(!admitted||!hull.count||!finite(point)||!finite(normal))return;
        const float length=std::sqrt(dot(normal,normal));if(!(length>1e-6f))return;
        Vec3 n{normal.x/length,normal.y/length,normal.z/length};
        for(unsigned i=0;i<count;++i){
            const float d=dot(n,plane[i].n);
            if(plane[i].body==body&&(d>.98f||d<-.98f)){plane[i].seen=true;return;}
        }
        if(count>=maxPlanes)return;
        const Vec3 origin{pre.m[3],pre.m[7],pre.m[11]};
        if(dot(subtract(origin,point),n)<0)n={-n.x,-n.y,-n.z};
        auto& p=plane[count++];p.n=n;p.floor=dot(point,n)+.0005f;p.body=body;p.age=0;p.seen=true;
    }
    void endContacts(bool anyWorldContact) {
        if(anyWorldContact)clear=0;else if(clear<4)++clear;
        if(clear>=4)admitted=true;
        unsigned kept=0;
        for(unsigned i=0;i<count;++i){
            Plane p=plane[i];
            if(p.seen)p.age=0;else ++p.age;
            if(p.age<=4)plane[kept++]=p;
        }
        count=kept;
    }
    float minimum(const Matrix& m,Vec3 n)const {
        float best=1e20f;
        for(unsigned k=0;k<hull.count;++k){
            const float v=dot(transform(m,hull.point[k]),n)-hull.radius[k];
            if(v<best)best=v;
        }
        return best;
    }
    bool admissible(const Matrix& m)const {
        for(unsigned i=0;i<count;++i)if(minimum(m,plane[i].n)<plane[i].floor-.00001f)return false;
        return true;
    }
    // True when the solved pose was corrected: `out`, velocity and omega are
    // the values to apply through the native transform callback.
    bool correct(const Matrix& pre,const Matrix& post,Matrix& out,Vec3& velocity,Vec3& omega)const {
        if(!count||!hull.count||!rigidMatrix(pre)||!rigidMatrix(post)||admissible(post))return false;
        Matrix base=pre;base.m[3]=post.m[3];base.m[7]=post.m[7];base.m[11]=post.m[11];
        for(unsigned pass=0;pass<4;++pass)for(unsigned i=0;i<count;++i){
            const float missing=plane[i].floor-minimum(base,plane[i].n);
            if(missing>0){base.m[3]+=plane[i].n.x*(missing+.00002f);base.m[7]+=plane[i].n.y*(missing+.00002f);base.m[11]+=plane[i].n.z*(missing+.00002f);}
        }
        const Vec3 push{base.m[3]-post.m[3],base.m[7]-post.m[7],base.m[11]-post.m[11]};
        if(dot(push,push)>.01f||!admissible(base))return false;
        Matrix rotated=post;rotated.m[3]=base.m[3];rotated.m[7]=base.m[7];rotated.m[11]=base.m[11];
        float lo=0,hi=1;
        if(admissible(rotated))lo=1;
        else for(unsigned iteration=0;iteration<12;++iteration){
            const float mid=(lo+hi)*.5f;Matrix m;
            if(!lerpRigid(base,rotated,mid,m))return false;
            if(admissible(m))lo=mid;else hi=mid;
        }
        if(!lerpRigid(base,rotated,lo,out))return false;
        omega={omega.x*lo,omega.y*lo,omega.z*lo};
        for(unsigned i=0;i<count;++i){
            const float into=dot(velocity,plane[i].n);
            if(into<0)velocity={velocity.x-plane[i].n.x*into,velocity.y-plane[i].n.y*into,velocity.z-plane[i].n.z*into};
        }
        return true;
    }
    static bool lerpRigid(const Matrix& a,const Matrix& b,float t,Matrix& out) {
        Quat qa,qb;
        if(!quatFrom(a,qa)||!quatFrom(b,qb))return false;
        if(qa.x*qb.x+qa.y*qb.y+qa.z*qb.z+qa.w*qb.w<0){qb.x=-qb.x;qb.y=-qb.y;qb.z=-qb.z;qb.w=-qb.w;}
        Quat q{qa.x+(qb.x-qa.x)*t,qa.y+(qb.y-qa.y)*t,qa.z+(qb.z-qa.z)*t,qa.w+(qb.w-qa.w)*t};
        const float n=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);if(!(n>1e-6f))return false;
        q={q.x/n,q.y/n,q.z/n,q.w/n};
        const Vec3 p{a.m[3]+(b.m[3]-a.m[3])*t,a.m[7]+(b.m[7]-a.m[7])*t,a.m[11]+(b.m[11]-a.m[11])*t};
        return poseMatrix(q,p,out);
    }
private:
    static bool quatFrom(const Matrix& m,Quat& q) {
        const float tr=m.m[0]+m.m[5]+m.m[10];
        if(tr>0){const float s=std::sqrt(tr+1.f)*2;q={(m.m[9]-m.m[6])/s,(m.m[2]-m.m[8])/s,(m.m[4]-m.m[1])/s,.25f*s};}
        else if(m.m[0]>m.m[5]&&m.m[0]>m.m[10]){const float s=std::sqrt(1+m.m[0]-m.m[5]-m.m[10])*2;q={.25f*s,(m.m[1]+m.m[4])/s,(m.m[2]+m.m[8])/s,(m.m[9]-m.m[6])/s};}
        else if(m.m[5]>m.m[10]){const float s=std::sqrt(1+m.m[5]-m.m[0]-m.m[10])*2;q={(m.m[1]+m.m[4])/s,.25f*s,(m.m[6]+m.m[9])/s,(m.m[2]-m.m[8])/s};}
        else{const float s=std::sqrt(1+m.m[10]-m.m[0]-m.m[5])*2;q={(m.m[2]+m.m[8])/s,(m.m[6]+m.m[9])/s,.25f*s,(m.m[4]-m.m[1])/s};}
        return std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z)&&std::isfinite(q.w);
    }
    SurfaceGuardHull hull{};
    Plane plane[maxPlanes]{};
    unsigned count=0,clear=0;bool admitted=false;
};
}
