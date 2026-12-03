// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_frame.h"
#include <cmath>
#include <cstdint>
namespace bvr {
// SOMA VR 1.1.1 S26HD/HG remote grab (accessibility_hd.inc), values only.
// Opt-in. Selection: an aim ray from the controller, a bounded cone shortlist
// of at most eight dynamic bodies (<= 25 kg) scored by angular offset plus a
// small distance term, the previous selection kept with a slight bonus. Pull:
// a velocity-only servo toward the hand (speed 14 x distance, capped 4.5 m/s,
// acceleration capped 30 m/s^2 so 60/120 Hz respond alike), no SetMatrix and
// no collision changes. The host ends a pull on grip release, after 3 s, when
// the path is obstructed or the body/owner changes; the normal grab path (a
// still-held press meeting a contact) catches the item. Remote grab never
// grants interaction permission.
struct RemoteGrabRange {
    // Setting 0 = off, 1..5 = 1.0, 1.5, 2.0, 2.5, 3.0 m (SOMA 1 + 0.5 n).
    static bool enabled(unsigned mode){return mode>=1&&mode<=5;}
    static float metres(unsigned mode){return enabled(mode)?1.f+.5f*float(mode-1):0.f;}
};
class RemoteGrabShortlist {
public:
    static constexpr unsigned capacity=8;
    const void* body[capacity]{};float score[capacity]{};unsigned count=0;
    Vec3 origin{},dir{};float range=0;
    void reset(Vec3 a,Vec3 d,float r){*this=RemoteGrabShortlist{};origin=a;dir=d;range=r;}
    // Broad cone around the ray through the body origin (SOMA s26hg_candidate):
    // ahead by more than 10 cm, within range + 25 cm, lateral within
    // 0.20 m + 0.35 x along. Lower score is better.
    bool offer(const void* candidate,Vec3 position,float mass) {
        if(!candidate||!finite(position)||!std::isfinite(mass)||mass<0||mass>25.f||!(range>0))return false;
        const Vec3 v{position.x-origin.x,position.y-origin.y,position.z-origin.z};
        const float along=dot(v,dir),dist=std::sqrt(dot(v,v));
        if(!(along>.10f&&dist<=range+.25f))return false;
        const float side2=dist*dist-along*along,width=.20f+.35f*along;
        if(!(side2<=width*width))return false;
        const float s=side2/(along*along)+.02f*dist/range;
        unsigned at=count<capacity?count:capacity-1;
        if(count==capacity&&s>=score[capacity-1])return false;
        while(at&&s<score[at-1]){body[at]=body[at-1];score[at]=score[at-1];--at;}
        body[at]=candidate;score[at]=s;if(count<capacity)++count;
        return true;
    }
    // Narrow visibility test on the body's closest point to the ray (SOMA
    // s26hg_visible): at least 18 cm away, within range, ahead, lateral within
    // 2.5 cm + slope x along (0.30 new, 0.40 to keep the current selection).
    static bool visible(Vec3 origin,Vec3 dir,float range,Vec3 point,float slope,float& scoreOut) {
        const Vec3 v{point.x-origin.x,point.y-origin.y,point.z-origin.z};
        const float dist=std::sqrt(dot(v,v)),along=dot(v,dir);
        if(!(dist>=.18f&&dist<=range&&along>0))return false;
        const float side2=dist*dist-along*along,width=.025f+slope*along;
        if(!(side2<=width*width))return false;
        scoreOut=side2/(along*along)+.02f*dist/range;return true;
    }
};
// SOMA s26hg_pull_velocity, per-second units.
inline Vec3 remotePullVelocity(Vec3 velocity,Vec3 goal,Vec3 current,float dt) {
    const Vec3 d{goal.x-current.x,goal.y-current.y,goal.z-current.z};
    const float distance=std::sqrt(dot(d,d));
    float speed=distance*14.f;if(speed>4.5f)speed=4.5f;
    const Vec3 want=distance>.0001f?Vec3{d.x*speed/distance,d.y*speed/distance,d.z*speed/distance}:Vec3{};
    Vec3 delta{want.x-velocity.x,want.y-velocity.y,want.z-velocity.z};
    const float dv=std::sqrt(dot(delta,delta)),cap=30.f*(std::isfinite(dt)&&dt>0?dt:0.f);
    const float k=dv>cap?(dv>0?cap/dv:0.f):1.f;
    return {velocity.x+delta.x*k,velocity.y+delta.y*k,velocity.z+delta.z*k};
}
// One pull per hand. Identity values only; the host revalidates the body.
struct RemotePull {
    const void* body=nullptr;void* wrapper=nullptr;uintptr_t owner=0;uint64_t ticket=0,epoch=0,waitingTicket=0;int64_t press=0;
    float age=0;bool caught=false;
    bool active()const{return body!=nullptr;}
    void clear(){*this=RemotePull{};}
    // SOMA: invalid steps end the pull; 3 s is the limit.
    bool advance(float dt){
        if(!active()||!std::isfinite(dt)||!(dt>0)||dt>=.1f){clear();return false;}
        age+=dt;if(age>3.f){clear();return false;}
        return true;
    }
    // The catch distance (8 cm): the servo stops, the contact path takes over.
    static constexpr float catchGap=.08f;
};
}
