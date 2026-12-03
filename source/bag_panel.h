// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "vr_math.h"
#include <cmath>
namespace bvr {
// Batch G2: the inventory panel on the front of the hand-held VR bag
// (pocket_bag2 display mesh, never a PocketBag pickup). One definition is
// shared by the renderer (GuiSet lease) and the off-hand pointer, so the
// drawn panel and the pointer mapping cannot disagree.
// Bag local axes: X width, Y thickness (+Y flap/front), Z height (+Z top).
struct BagPanelFrame {Vec3 centre,right,up,normal;float width,height;};
inline bool bagPanelFrame(const Matrix& bag,float aspect,BagPanelFrame& out){
    if(!rigidMatrix(bag)||!std::isfinite(aspect)||aspect<.5f||aspect>4.f)return false;
    const Vec3 x{bag.m[0],bag.m[4],bag.m[8]},y{bag.m[1],bag.m[5],bag.m[9]},z{bag.m[2],bag.m[6],bag.m[10]};
    // Batch G5 (1078 headset defect #10): the panel lies on the flap, ~5 mm
    // proud of its +4.87 cm surface, centred on the measured flap band
    // (pocket_bag2.dae: front band x -22..+22.7 cm, z -11.9..+17.3 cm). It
    // shows only the mod-owned BVR_Bag set (fixed 1000x660 virtual units), so
    // the aspect is the panel's own, never the desktop HUD's. Seen from the
    // front, screen-right is -X.
    out.centre=transform(bag,{0.f,.054f,.027f});
    out.right={-x.x,-x.y,-x.z};out.up=z;out.normal=y;
    out.width=.42f;out.height=out.width/aspect;
    return true;
}
constexpr float bagPanelVirtualWidth=1000.f,bagPanelVirtualHeight=660.f;
constexpr float bagPanelAspect=bagPanelVirtualWidth/bagPanelVirtualHeight;
// G4 store into the open bag: a hand inside the panel's rectangle, from 8 cm
// in front of the flap to 6 cm into the bag, counts as the bag mouth.
inline bool bagMouthPoint(const BagPanelFrame& p,const Vec3& point){
    const Vec3 d{point.x-p.centre.x,point.y-p.centre.y,point.z-p.centre.z};
    const auto dot=[](const Vec3& a,const Vec3& b){return a.x*b.x+a.y*b.y+a.z*b.z;};
    const float depth=dot(d,p.normal),x=dot(d,p.right),y=dot(d,p.up);
    return std::isfinite(depth)&&depth<=.08f&&depth>=-.06f&&std::fabs(x)<=.5f*p.width+.02f&&std::fabs(y)<=.5f*p.height+.02f;
}
// GuiSurfaceLease placement: columns right, up, -forward (forward points away
// from the viewer, so -forward is the panel normal); origin at the top-left.
inline Matrix bagPanelLease(const BagPanelFrame& p){
    Matrix m=identity();
    const float r[]{p.right.x,p.right.y,p.right.z},u[]{p.up.x,p.up.y,p.up.z},n[]{p.normal.x,p.normal.y,p.normal.z};
    const float c[]{p.centre.x,p.centre.y,p.centre.z};
    for(unsigned a=0;a<3;++a){
        m.m[a*4]=r[a];m.m[a*4+1]=u[a];m.m[a*4+2]=n[a];
        m.m[a*4+3]=c[a]-.5f*p.width*r[a]+.5f*p.height*u[a];
    }
    return m;
}
// Palm to normalized panel coordinates (0..1, y down). Valid only within
// `reach` of the panel plane and inside its bounds.
inline bool bagPanelPoint(const BagPanelFrame& p,const Vec3& palm,float reach,float& u,float& v,float& depth){
    const Vec3 d{palm.x-p.centre.x,palm.y-p.centre.y,palm.z-p.centre.z};
    const auto dot=[](const Vec3& a,const Vec3& b){return a.x*b.x+a.y*b.y+a.z*b.z;};
    depth=dot(d,p.normal);
    u=dot(d,p.right)/p.width+.5f;v=.5f-dot(d,p.up)/p.height;
    return std::isfinite(u)&&std::isfinite(v)&&std::fabs(depth)<=reach&&u>=0&&u<=1&&v>=0&&v<=1;
}
// R35 (user on 1395: selecting needed "a certain angle"): the panel has no
// collision, so a finger pressed onto it goes through. A touch counts from
// `front` in front of the panel plane to `behind` behind it (was +-1.5 cm).
inline bool bagPanelTouch(const BagPanelFrame& p,const Vec3& point,float front,float behind,float& u,float& v,float& depth){
    const Vec3 d{point.x-p.centre.x,point.y-p.centre.y,point.z-p.centre.z};
    const auto dot=[](const Vec3& a,const Vec3& b){return a.x*b.x+a.y*b.y+a.z*b.z;};
    depth=dot(d,p.normal);
    u=dot(d,p.right)/p.width+.5f;v=.5f-dot(d,p.up)/p.height;
    return std::isfinite(u)&&std::isfinite(v)&&depth<=front&&depth>=-behind&&u>=0&&u<=1&&v>=0&&v<=1;
}
}
