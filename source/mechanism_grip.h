// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include "hand_pose_transfer.h"
#include "custom_hand_poses.generated.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace bvr {
// Custom authored grips (user request 2026-11-13: natural authored hand poses
// for door/drawer/locker handles, levers, latch tabs, ring pulls, knobs, the
// medkit cork, the cloth and the dog tag; Bunker has no native animation for
// them). Poses were authored in Blender from Henri's closest native grip and
// refitted to the measured geometry (assets/custom-hand-poses.json).
//
// Placement is VISUAL ONLY: the displayed hand root is moved onto the handle
// (or held item) in the authored relation; the physical hand, its anchor, the
// mechanism drive and every native callback are unchanged.
enum MechanismGripFlags : unsigned {
    MechGripXSignFree=1,   // the grip may face either way along the axis (thumb up or down)
    MechGripXNegative=2,   // fixed: the hand's little-finger side toward -axis (index toward +axis)
    MechGripYSignFree=4,   // the palm may be on either side (a latch tab's two faces)
    MechGripKnob=8,        // palm toward the knob along +Y; free twist about Y
    MechGripItem=16,       // a held item: frame fixed; ends and faces symmetric (four variants)
    MechGripFree=32,       // published by a script that owns the grip itself (detonator plunger): no anchor check
    MechGripSeat=64,       // item only: once per hold the ITEM is brought into the authored grip (the hand does not go to it)
    // R36 (user on 1404: on a door handle "my hands should be horizontal, with my thumb facing
    // up"): bar only; the little-finger end of the grip (+X) toward world down (HPL +Y is up),
    // whatever the controller's roll. Used with the door-bar poses (bar across the knuckles).
    MechGripThumbUp=128,
    // R88o (user on the arena drawbridge wheels: "the fingers don't cleanly wrap around the rim"): a pose fitted
    // round a wheel's rim band (rim_bar) placed where the hand is. Handle frame: Y = the wheel axis, origin on it
    // at the band's axial centre; lo == hi = the band's centreline radius. Grip frame: X along the rim tangent,
    // Y radially outward (the palm on the band's outer face), as fitted; X may face either way.
    MechGripRim=256,
    // R88t (user on 1898: "Sometimes, when picking up dogtags, the dogtag is upside-down instead of rightside-up"):
    // item only, with both sign-free bits: the end and the face flip only TOGETHER (as authored, or 180 deg about
    // the frame's Z), so a plate's text-up axis (Z) keeps its sign in the hand whichever face is up. A script that
    // needs the other pair in a mirrored hand passes the X axis negated (readable_patches.py, left hand).
    MechGripSignCoupled=512,
    // R88u (dog tags): item + seat only: the once-per-hold seat picks the variant from the player's view (the face
    // seen keeps facing the eye, text-up = frame +Z toward the view's up; native_hands.cpp seat). Display placement
    // keeps the sign-free bits so it follows the seated variant.
    MechGripViewChoice=1024
};

// Right-hand authored pose `index` for `side` (left: the engine's rig transfer;
// the socket keeps palm +Y and little finger +X on either hand).
inline bool customHandPose(unsigned index,unsigned side,Matrix (&fingers)[19],Matrix& socket){
    if(index>=customHandPoseCount||side>1)return false;
    const auto& data=customHandPoseTable[index];
    Matrix right[19],source;
    for(unsigned j=0;j<19;++j)std::memcpy(right[j].m,data.fingers[j],sizeof(right[j].m));
    std::memcpy(source.m,data.socket,sizeof(source.m));
    if(!rigidifyNearRigid(source))return false;
    for(auto& j:right)if(!rigidifyNearRigid(j))return false;
    if(!transferHandPose(1,side,right,fingers))return false;
    // The loose mask's rear fabric seam has a different profile on each side.
    if(index==customPose_gas_mask_hold && side==0){
        for(unsigned joint=0;joint<3;++joint)
            std::memcpy(fingers[joint].m,gasMaskLeftThumb[joint],sizeof(fingers[joint].m));
    }
    // The rocker is symmetric across its width. Reflecting along its lever
    // instead moves the left palm into the plate behind the switch.
    if(index==customPose_prison_switch_pinch||index==customPose_button_index_press||
       index==customPose_door_lock_curled_press||index==customPose_gas_mask_hold||
       index==customPose_medkit_corner)return transferLateralItemFrame(1,side,source,socket);
    return transferWeaponItemFrame(1,side,source,socket);
}

inline Vec3 matrixAxis(const Matrix& m,unsigned c){return {m.m[c],m.m[4+c],m.m[8+c]};}
inline Vec3 matrixOrigin(const Matrix& m){return {m.m[3],m.m[7],m.m[11]};}
inline Matrix matrixFromAxes(Vec3 x,Vec3 y,Vec3 z,Vec3 o){
    Matrix r=identity();
    const float c[3][3]{{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}};
    for(unsigned i=0;i<3;++i)for(unsigned k=0;k<3;++k)r.m[i*4+k]=c[i][k];
    r.m[3]=o.x;r.m[7]=o.y;r.m[11]=o.z;return r;
}
inline Vec3 scaled(Vec3 v,float s){return {v.x*s,v.y*s,v.z*s};}
inline Vec3 added(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}

// Rotation part of a rigid matrix as a unit quaternion (x, y, z, w).
inline Quat matrixQuat(const Matrix& m){
    Quat q;const float tr=m.m[0]+m.m[5]+m.m[10];
    if(tr>0){const float s=std::sqrt(tr+1.f)*2;q={(m.m[9]-m.m[6])/s,(m.m[2]-m.m[8])/s,(m.m[4]-m.m[1])/s,.25f*s};}
    else if(m.m[0]>m.m[5]&&m.m[0]>m.m[10]){const float s=std::sqrt(1+m.m[0]-m.m[5]-m.m[10])*2;q={.25f*s,(m.m[1]+m.m[4])/s,(m.m[2]+m.m[8])/s,(m.m[9]-m.m[6])/s};}
    else if(m.m[5]>m.m[10]){const float s=std::sqrt(1+m.m[5]-m.m[0]-m.m[10])*2;q={(m.m[1]+m.m[4])/s,.25f*s,(m.m[6]+m.m[9])/s,(m.m[2]-m.m[8])/s};}
    else{const float s=std::sqrt(1+m.m[10]-m.m[0]-m.m[5])*2;q={(m.m[2]+m.m[8])/s,(m.m[6]+m.m[9])/s,.25f*s,(m.m[4]-m.m[1])/s};}
    return q;
}
// Rigid blend a -> b (t 0..1): normalized quaternion lerp, linear translation.
inline bool blendRigid(const Matrix& a,const Matrix& b,float t,Matrix& out){
    if(!std::isfinite(t))return false;
    t=std::clamp(t,0.f,1.f);
    Quat p=matrixQuat(a),q=matrixQuat(b);
    if(p.x*q.x+p.y*q.y+p.z*q.z+p.w*q.w<0){q.x=-q.x;q.y=-q.y;q.z=-q.z;q.w=-q.w;}
    Quat r{p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,p.z+(q.z-p.z)*t,p.w+(q.w-p.w)*t};
    const float n=std::sqrt(r.x*r.x+r.y*r.y+r.z*r.z+r.w*r.w);
    if(!(n>1e-6f))return false;
    r={r.x/n,r.y/n,r.z/n,r.w/n};
    const Vec3 at{a.m[3]+(b.m[3]-a.m[3])*t,a.m[7]+(b.m[7]-a.m[7])*t,a.m[11]+(b.m[11]-a.m[11])*t};
    return poseMatrix(r,at,out);
}
// Joint-by-joint blend of two 19-joint hand poses.
inline bool blendHandPoses(const Matrix (&a)[19],const Matrix (&b)[19],float t,Matrix (&out)[19]){
    Matrix pending[19];
    for(unsigned i=0;i<19;++i)if(!blendRigid(a[i],b[i],t,pending[i]))return false;
    std::memcpy(out,pending,sizeof(pending));return true;
}
// A cartridge is round: turn the authored push relation (cartridge -> hand)
// about the cartridge axis X so the hand keeps the roll of the relation it
// already had (the carry pinch), instead of twisting round the round.
inline bool rollAlignAboutX(const Matrix& carry,const Matrix& push,Matrix& out){
    if(!rigidMatrix(carry)||!rigidMatrix(push))return false;
    Vec3 c=matrixAxis(carry,0),p=matrixAxis(push,0);
    c.x=0;p.x=0;
    if(!unit(c)||!unit(p))c=matrixAxis(carry,1),p=matrixAxis(push,1),c.x=0,p.x=0;
    if(!unit(c)||!unit(p)){out=push;return true;}
    const float angle=std::atan2(cross(p,c).x,dot(p,c));
    Matrix turn=identity();
    turn.m[5]=std::cos(angle);turn.m[6]=-std::sin(angle);turn.m[9]=std::sin(angle);turn.m[10]=std::cos(angle);
    out=multiply(turn,push);
    return rigidifyNearRigid(out);
}
// R88o: the authored push relation (cartridge -> hand) turned about the cartridge axis X so the hand's
// origin (the wrist, off the axis) lies on the side `side` names (cartridge frame; its X part is ignored).
// Independent of the hand's current roll: the side comes from the gun.
inline bool lockRollAboutX(const Matrix& push,Vec3 side,Matrix& out){
    if(!rigidMatrix(push))return false;
    const float oy=push.m[7],oz=push.m[11];side.x=0;
    if(!(oy*oy+oz*oz>1e-6f)||!unit(side))return false;
    const float angle=std::atan2(oy*side.z-oz*side.y,oy*side.y+oz*side.z);
    Matrix turn=identity();
    turn.m[5]=std::cos(angle);turn.m[6]=-std::sin(angle);turn.m[9]=std::sin(angle);turn.m[10]=std::cos(angle);
    out=multiply(turn,push);
    return rigidifyNearRigid(out);
}

// Rotation angle (radians) between the rotation parts of two rigid matrices.
inline float rotationDistance(const Matrix& a,const Matrix& b){
    float trace=0;
    for(unsigned c=0;c<3;++c)trace+=dot(matrixAxis(a,c),matrixAxis(b,c));
    return std::acos(std::clamp((trace-1.f)*.5f,-1.f,1.f));
}

// A held item's grip frame among its symmetric variants (as authored, or turned
// 180 deg about X, Y or Z where the flags allow): the one closest in rotation
// to the hand's grip frame `grip`.
inline bool itemGripVariant(const Matrix& handle,const Matrix& grip,unsigned flags,Matrix& out){
    if(!rigidMatrix(handle)||!rigidMatrix(grip))return false;
    const Vec3 hx=matrixAxis(handle,0),hy=matrixAxis(handle,1),ho=matrixOrigin(handle);
    float best=10;Matrix choice{};
    for(unsigned v=0;v<4;++v){
        const float sx=(v==1||v==3)?-1.f:1.f,sy=(v==2||v==3)?-1.f:1.f;
        if((sx<0&&!(flags&MechGripXSignFree))||(sy<0&&!(flags&MechGripYSignFree)))continue;
        if((flags&MechGripSignCoupled)&&sx!=sy)continue;   // R88t: end and face flip together only
        const Vec3 x=scaled(hx,sx),y=scaled(hy,sy);
        const Matrix f=matrixFromAxes(x,y,cross(x,y),ho);
        const float d=rotationDistance(f,grip);
        if(d<best){best=d;choice=f;}
    }
    if(best>9)return false;
    out=choice;return true;
}
// R28 (user: "Dog tag pose grabbing air"): the world transform that carries a
// held item from where it is into the authored grip of the hand at `tracked`
// (the item moves to the hand; the hand's display then needs no shift).
inline bool itemSeatCorrection(const Matrix& handle,const Matrix& tracked,const Matrix& socket,unsigned flags,Matrix& correction){
    if(!rigidMatrix(tracked)||!rigidMatrix(socket))return false;
    Matrix grip=multiply(tracked,socket),variant;
    if(!rigidifyNearRigid(grip)||!itemGripVariant(handle,grip,flags,variant))return false;
    correction=multiply(grip,inverseRigid(variant));
    return rigidifyNearRigid(correction);
}

// The handle frame `handle` (world: X along the part, Y outward toward the
// palm side, origin on the grip centre line), the tracked hand model matrix
// `tracked`, and the pose socket (hand model -> grip frame). Returns the hand
// model matrix that puts the authored grip on the part:
//  bar:  X along the part (sign from the tracked hand unless fixed), roll
//        about X toward the tracked hand within +-roll of outward, the grip
//        slid along the part to the tracked hand within [lo, hi];
//  knob: Y = outward, twist about Y from the tracked hand;
//  item: the frame itself or its end/face mirror closest to the tracked hand.
// `point` (optional): where the hand physically is (its pinned palm), which
// sets the angle round a rim.
inline bool placeMechanismGrip(const Matrix& handle,const Matrix& tracked,const Matrix& socket,
                               float lo,float hi,float roll,unsigned flags,Matrix& display,const Vec3* point=nullptr){
    if(!rigidMatrix(handle)||!rigidMatrix(tracked)||!rigidMatrix(socket)||!std::isfinite(lo)||!std::isfinite(hi)||
       !std::isfinite(roll)||lo>hi)return false;
    const Matrix grip=multiply(tracked,socket);
    const Vec3 hx=matrixAxis(handle,0),hy=matrixAxis(handle,1),ho=matrixOrigin(handle);
    const Vec3 gx=matrixAxis(grip,0),gy=matrixAxis(grip,1),go=matrixOrigin(grip);
    Matrix placed;
    if(flags&MechGripRim){
        // The band at the hand's angle round the axis: a local straight bar along the tangent with the palm
        // radially outward (the fitted relation), then the ordinary bar placement: the authored roll (up to
        // `roll`), the thumb either way along the rim.
        if(!(lo>0.f)||lo!=hi)return false;
        Vec3 radial{};
        if(point&&finite(*point)){radial=subtract(*point,ho);radial=subtract(radial,scaled(hy,dot(radial,hy)));}
        if(!(dot(radial,radial)>.03f*.03f)){radial=subtract(go,ho);radial=subtract(radial,scaled(hy,dot(radial,hy)));}
        if(!unit(radial))radial=hx;
        // The two thumb directions along the rim put the hand on opposite faces of the wheel: the one whose
        // drawn hand is nearer the tracked hand is used (the face the player reaches from).
        const unsigned barFlags=flags&~(MechGripRim|MechGripKnob|MechGripThumbUp|MechGripXNegative|MechGripYSignFree|MechGripXSignFree);
        const Vec3 origin=added(ho,scaled(radial,lo)),hand=matrixOrigin(tracked);
        bool found=false;float best=0;
        for(float s:{1.f,-1.f}){
            const Vec3 tangent=scaled(cross(radial,hy),s);
            const Matrix bar=matrixFromAxes(tangent,radial,cross(tangent,radial),origin);
            Matrix candidate;
            if(!rigidMatrix(bar)||!placeMechanismGrip(bar,tracked,socket,0.f,0.f,roll,barFlags,candidate))continue;
            const Vec3 d=subtract(matrixOrigin(candidate),hand);
            if(!found||dot(d,d)<best){found=true;best=dot(d,d);display=candidate;}
        }
        return found;
    } else if(flags&MechGripItem){
        // Four symmetric variants: as authored, rotated 180 deg about X, Y or Z.
        if(!itemGripVariant(handle,grip,flags,placed))return false;
    } else if(flags&MechGripKnob){
        // Y sign free: a valve rim or key knob may be held from either face.
        const Vec3 y=(flags&MechGripYSignFree)&&dot(gy,hy)<0?scaled(hy,-1.f):hy;
        // A rim (valve wheel): the grip goes round the axis to where the hand
        // IS (its palm more than 3 cm off the axis); a small knob takes its
        // twist from the hand's orientation instead.
        Vec3 radial{};
        if(point&&finite(*point)){radial=subtract(*point,ho);radial=subtract(radial,scaled(y,dot(radial,y)));}
        Vec3 x=dot(radial,radial)>.03f*.03f?radial:subtract(gx,scaled(y,dot(gx,y)));
        if(!unit(x)){x=hx;}
        const Vec3 z=cross(x,y);
        placed=matrixFromAxes(x,y,z,ho);
    } else {
        float sx=1.f;
        if(flags&MechGripThumbUp)sx=hx.y>0?-1.f:1.f;
        else if(flags&MechGripXSignFree)sx=dot(gx,hx)<0?-1.f:1.f;
        else if(flags&MechGripXNegative)sx=-1.f;
        const Vec3 x=scaled(hx,sx);
        Vec3 ref=hy;
        if((flags&MechGripYSignFree)&&dot(gy,hy)<0)ref=scaled(hy,-1.f);
        Vec3 g=subtract(gy,scaled(x,dot(gy,x)));
        float angle=0;
        if(unit(g))angle=std::atan2(dot(x,cross(ref,g)),dot(ref,g));
        const float limit=std::clamp(roll,0.f,3.14159265f);
        angle=std::clamp(angle,-limit,limit);
        const Vec3 y=added(scaled(ref,std::cos(angle)),scaled(cross(x,ref),std::sin(angle)));
        const float t=std::clamp(dot(subtract(go,ho),hx),lo,hi);
        placed=matrixFromAxes(x,y,cross(x,y),added(ho,scaled(hx,t)));
    }
    if(!rigidifyNearRigid(placed))return false;
    display=multiply(placed,inverseRigid(socket));
    return rigidMatrix(display);
}
}
