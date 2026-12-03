// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "metric_hand_fit.h"
#include "hand_frame.h"
#include "hand_rig.generated.h"
namespace bvr {
struct HandCollisionPose {Matrix palms[5]; Matrix fingers[19];};
// Geometry only. The caller must separately enforce world ownership, stable
// gesture commits, held-body exclusions and contact-clearance preflight.
inline unsigned fingerPoseDependencies(unsigned fitIndex,unsigned mask) {
    const auto& links=metricHandFits[fitIndex].fingers;
    unsigned needed=mask;
    for(unsigned i=0;i<19;++i)if((mask&(1u<<i)) && links[i].next>=0)
        needed|=1u<<unsigned(links[i].next);
    for(int i=18;i>=0;--i)if((needed&(1u<<i)) && links[i].parent>=0)
        needed|=1u<<unsigned(links[i].parent);
    return needed;
}
inline bool handCollisionPose(unsigned fitIndex,const Matrix (&local)[19],HandCollisionPose& out,
                              unsigned mask=0x7ffffu) {
    if(fitIndex>=4)return false;
    const auto& fit=metricHandFits[fitIndex];
    Matrix world[19];HandCollisionPose pending{};
    const unsigned needed=mask==0x7ffffu?mask:fingerPoseDependencies(fitIndex,mask);
    for(unsigned i=0;i<19;++i) if(needed&(1u<<i)) {
        for(float v:local[i].m)if(!std::isfinite(v))return false;
        // Bone-local matrices are rigid even though their translations use
        // centimetres. Reject scaling/shear before composing the native root.
        Matrix check=multiply(local[i],inverseRigid(local[i]));
        for(unsigned k=0;k<16;++k)if(std::fabs(check.m[k]-identity().m[k])>2e-4f)return false;
        const auto& link=fit.fingers[i];
        if(link.parent>=static_cast<int>(i)||link.parent< -1)return false;
        world[i]=multiply(link.parent<0?fit.wrist:world[link.parent],local[i]);
    }
    for(unsigned i=0;i<5;++i)pending.palms[i]=fit.palms[i].matrix;
    for(unsigned i=0;i<19;++i) if(mask&(1u<<i)) {
        const auto& link=fit.fingers[i];
        Vec3 a=transform(world[i],{}),b{};
        if(link.next<0)b=transform(world[i],link.tip);
        else {
            if(link.next>=19)return false;
            b=transform(world[link.next],{});
        }
        Vec3 z=subtract(b,a);
        const float lengthSquared=dot(z,z);
        const float scaleSquared=metricHandFits.scale[fitIndex%2]*metricHandFits.scale[fitIndex%2];
        if(!std::isfinite(lengthSquared)||lengthSquared<.0045f*.0045f*scaleSquared||lengthSquared>.15f*.15f*scaleSquared||!unit(z))return false;
        Vec3 ref{0,1,0};if(std::fabs(dot(ref,z))>.90f)ref={1,0,0};
        Vec3 x=cross(ref,z);if(!unit(x))return false;
        Vec3 y=cross(z,x);if(!unit(y))return false;
        Vec3 centre{(a.x+b.x)*.5f,(a.y+b.y)*.5f,(a.z+b.z)*.5f};
        centre.x+=x.x*link.offset.x+y.x*link.offset.y+z.x*link.offset.z;
        centre.y+=x.y*link.offset.x+y.y*link.offset.y+z.y*link.offset.z;
        centre.z+=x.z*link.offset.x+y.z*link.offset.y+z.z*link.offset.z;
        if(!finite(centre))return false;
        Matrix capsule=identity();
        // Newton capsule X follows the exact link, Y/Z complete the frame.
        capsule.m[0]=z.x;capsule.m[4]=z.y;capsule.m[8]=z.z;
        capsule.m[1]=x.x;capsule.m[5]=x.y;capsule.m[9]=x.z;
        capsule.m[2]=y.x;capsule.m[6]=y.y;capsule.m[10]=y.z;
        capsule.m[3]=centre.x;capsule.m[7]=centre.y;capsule.m[11]=centre.z;
        pending.fingers[i]=capsule;
    }
    out=pending;return true;
}
}
