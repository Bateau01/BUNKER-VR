// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// R37 row 21 (unit U7): Half-Life: Alyx caption placement and follow
// behaviour for the VR subtitle panel. Pure math, no engine access.
//
// Source of the behaviour: audit/claude-soma111-full/research/r37-alyx-subtitles.md
// (Alyx client.dll FUN_1806be810 state machine, FUN_1806be350 basis and pitch
// damping, FUN_1806b6370 move trigger, FUN_1806b6070 stability, convar
// defaults). Alyx inch constants are expressed as fractions of the subtitle
// distance d (Alyx forward offset 30 units = d), so the angular behaviour holds
// for every distance setting.
//
// Spaces: Bunker world, metres, Y up, right-handed, HPL row-major Matrix with
// column-vector multiplication (axes are columns, translation 3/7/11). Head
// forward = -column 2. Panel pose: anchor = the point where the centre of the
// first text row is drawn; forward = from the viewer toward the panel; the
// panel surface faces -forward (lease column 2 = -forward, as GuiComfort).
// Time: seconds on a steady clock (the eye frame's clock in gui_hooks).
// Deviation from Alyx (documented): the 20-sample stability window is a
// 0.22 s time window, so 72/90/120 Hz headsets behave the same.
#include "camera_lease.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace bvr {
namespace subtitle_alyx {
constexpr float forward=30.f;                  // cc_vr_forward_offset (units)
constexpr float drop=6.5f/forward;             // cc_vr_vertical_offset -6.5 -> 12.2 deg below gaze
constexpr float epsilon=2.5f/forward;          // cc_vr_epsilon
constexpr float segmentHalf=1.5f*epsilon;      // 1.5 * epsilon along the panel right axis
constexpr float stability=1.f/forward;         // cc_stability_threshold 1.0 unit
constexpr double stableSeconds=.22;            // 20 samples at 90 Hz (time based here)
constexpr double glideSeconds=.3;              // cc_vr_caption_catchup_interval
constexpr float pitchDeadUp=.05f,pitchDeadDown=.15f; // FUN_1806be350 smoothstep thresholds
// cc_vr_width panel side 12/20/28 units at the 30-unit anchor.
inline float widthFactor(unsigned width){return width==0?12.f/forward:width==2?28.f/forward:20.f/forward;}
// Angular em height from Bunker's native subtitle size (Default 24 -> 2.08 deg,
// the Alyx medium/medium em at the 30-unit anchor).
inline float emRadians(float nativeSize){return 2.08f*nativeSize/24.f*3.14159265358979f/180.f;}
}

// Subtitle follow setting values, persisted as BunkerVR SubtitleFollow.
enum : unsigned {SubtitleFollowAlyx=0,SubtitleFollowSnap=1,SubtitleFollowHeadLocked=2};

struct SubtitlePanelPose {Vec3 anchor{},right{1,0,0},up{0,1,0},forward{0,0,-1};};

namespace subtitle_math {
inline Vec3 add(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 scale(Vec3 a,float s){return {a.x*s,a.y*s,a.z*s};}
inline float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(Vec3 a){return std::sqrt(dot(a,a));}
inline bool normalize(Vec3& a){const float l=length(a);if(!(l>1e-6f)||!std::isfinite(l))return false;a=scale(a,1/l);return true;}
inline Vec3 lerp(Vec3 a,Vec3 b,float t){return add(a,scale(sub(b,a),t));}
}

class SubtitleFollow {
public:
    enum State : unsigned {Reset=0,Attached=1,Rest=2,Glide=3};
    // Alyx FUN_1806be350 pitch damping of the panel forward's vertical part.
    static float pitchComponent(float s) {
        s=std::clamp(s,-1.f,1.f);
        const float t=s>0?subtitle_alyx::pitchDeadUp:subtitle_alyx::pitchDeadDown;
        const float x=std::clamp((std::fabs(s)-t)/(1-t),0.f,1.f);
        const float smooth=x*x*(3-2*x);
        return s<0?-smooth:smooth;
    }
    // Ideal pose: anchor from the full head axes (pitch and roll, as Alyx);
    // panel basis from world up (no roll), yaw from the gaze, damped pitch.
    static bool ideal(const Matrix& head,float distance,SubtitlePanelPose& out) {
        using namespace subtitle_math;
        if(!rigidMatrix(head)||!(distance>0)||!std::isfinite(distance))return false;
        const Vec3 position{head.m[3],head.m[7],head.m[11]};
        const Vec3 gaze{-head.m[2],-head.m[6],-head.m[10]},headUp{head.m[1],head.m[5],head.m[9]};
        const float s=std::clamp(gaze.y,-1.f,1.f);
        Vec3 horizontal{gaze.x,0,gaze.z};
        if(length(horizontal)<.01f)horizontal=s<0?Vec3{headUp.x,0,headUp.z}:Vec3{-headUp.x,0,-headUp.z};
        if(!normalize(horizontal))return false;
        const float p=pitchComponent(s),c=std::sqrt(std::max(0.f,1-p*p));
        out.forward={horizontal.x*c,p,horizontal.z*c};
        out.right={-horizontal.z,0,horizontal.x};
        out.up=cross(out.right,out.forward);
        out.anchor=add(position,add(scale(gaze,distance),scale(headUp,-subtitle_alyx::drop*distance)));
        return finite(out.anchor);
    }
    // Distance from a point to the Alyx rest segment (centre +- half * right).
    static float segmentDistance(Vec3 point,const SubtitlePanelPose& rest,float half) {
        using namespace subtitle_math;
        const Vec3 offset=sub(point,rest.anchor);
        const float along=std::clamp(dot(offset,rest.right),-half,half);
        return length(sub(offset,scale(rest.right,along)));
    }
    static SubtitlePanelPose blend(const SubtitlePanelPose& a,const SubtitlePanelPose& b,float t) {
        using namespace subtitle_math;
        SubtitlePanelPose r;r.anchor=lerp(a.anchor,b.anchor,t);
        Vec3 f=lerp(a.forward,b.forward,t),x=lerp(a.right,b.right,t);
        if(!normalize(f))f=b.forward;
        x=sub(x,scale(f,dot(x,f)));if(!normalize(x))x=b.right;
        r.forward=f;r.right=x;r.up=cross(x,f);return r;
    }
    // One call per rendered frame (both eyes then use pose()). headLocked keeps
    // the panel attached permanently (setting "Head-locked").
    bool update(const Matrix& head,double now,float distance,bool visible,uint64_t epoch,uint64_t snapTurns,bool headLocked) {
        SubtitlePanelPose target;
        if(!std::isfinite(now)||!ideal(head,distance,target))return false;
        if(!valid||epoch!=epoch_||snapTurns!=snap_||distance!=distance_||headLocked!=headLocked_) {
            const bool counted=valid&&snapTurns!=snap_;
            restart();if(counted)++snapResets_;
            epoch_=epoch;snap_=snapTurns;distance_=distance;headLocked_=headLocked;valid=true;
        }
        if(!visible){state_=Reset;pose_=target;samples=0;return true;}
        switch(state_) {
        case Reset:
            pose_=target;state_=Attached;samples=0;attachedSince=now;break;
        case Attached:
            pose_=target;break;
        case Rest:
            pose_=rest_;
            if(headLocked){pose_=target;state_=Attached;samples=0;attachedSince=now;break;}
            if(segmentDistance(target.anchor,rest_,subtitle_alyx::segmentHalf*distance)>=subtitle_alyx::epsilon*distance) {
                from_=rest_;glideStart=now;state_=Glide;++glides_;
            }
            break;
        case Glide: {
            const double t=(now-glideStart)/subtitle_alyx::glideSeconds;
            if(t>=1-1e-6||t<0){pose_=target;state_=Attached;}
            else pose_=blend(from_,target,static_cast<float>(t));
            break;
        }
        }
        if(state_==Attached||state_==Glide)push(now,pose_.anchor);
        if(state_==Attached&&!headLocked&&stable(now,subtitle_alyx::stability*distance)) {
            rest_=pose_;state_=Rest;++rests_;
        }
        return true;
    }
    const SubtitlePanelPose& pose()const{return pose_;}
    State state()const{return state_;}
    unsigned glides()const{return glides_;}
    unsigned rests()const{return rests_;}
    unsigned snapResets()const{return snapResets_;}
    // Lease matrix for a surface of virtualWidth units spanning width metres,
    // with the anchor at (virtualWidth/2, anchorVirtualY). Virtual y grows
    // down (the 3D GuiSet path negates Y).
    Matrix lease(float width,float virtualWidth,float anchorVirtualY) const {
        using namespace subtitle_math;
        const float s=width/virtualWidth;
        const Vec3 origin=add(pose_.anchor,add(scale(pose_.right,-.5f*width),scale(pose_.up,s*anchorVirtualY)));
        Matrix m=identity();
        const float r[]{pose_.right.x,pose_.right.y,pose_.right.z},u[]{pose_.up.x,pose_.up.y,pose_.up.z};
        const float f[]{pose_.forward.x,pose_.forward.y,pose_.forward.z},o[]{origin.x,origin.y,origin.z};
        for(unsigned a=0;a<3;++a){m.m[a*4]=r[a];m.m[a*4+1]=u[a];m.m[a*4+2]=-f[a];m.m[a*4+3]=o[a];}
        return m;
    }
    void reset(){*this=SubtitleFollow{};}
private:
    void restart(){state_=Reset;samples=0;}
    // Keep the samples of the last stableSeconds plus the newest older one
    // (it proves the window is covered).
    void push(double now,Vec3 p) {
        unsigned keep=0;
        for(unsigned i=samples;i-->0;)if(history[i].t<=now-subtitle_alyx::stableSeconds){keep=i;break;}
        if(samples==capacity&&!keep)keep=1;
        if(keep){for(unsigned j=keep;j<samples;++j)history[j-keep]=history[j];samples-=keep;}
        history[samples++]={now,p};
    }
    // Stable when the samples covering the last stableSeconds all lie within
    // the threshold of the current position (Alyx: all 20 samples).
    bool stable(double now,float threshold) const {
        if(!samples||now-attachedSince<subtitle_alyx::stableSeconds)return false;
        const Vec3 current=history[samples-1].p;
        for(unsigned i=samples;i-->0;) {
            if(subtitle_math::length(subtitle_math::sub(history[i].p,current))>=threshold)return false;
            if(history[i].t<=now-subtitle_alyx::stableSeconds)return true;
        }
        return false;
    }
    struct Sample {double t=0;Vec3 p{};};
    static constexpr unsigned capacity=512;
    Sample history[capacity]{};unsigned samples=0;
    SubtitlePanelPose pose_{},rest_{},from_{};
    State state_=Reset;bool valid=false,headLocked_=false;
    uint64_t epoch_=0,snap_=0;float distance_=0;
    double attachedSince=0,glideStart=0;
    unsigned glides_=0,rests_=0,snapResets_=0;
};

// Text layout on the fixed virtual subtitle surface.
namespace subtitle_layout {
constexpr float virtualWidth=1024.f,virtualHeight=768.f,anchorY=128.f;
constexpr float rowPitch=1.1f;                  // FUN_1402e5a50 row step = font * 1.1
// Alyx light grey rgb(229,229,229): native colours are scaled to this value
// (Henri's native white becomes exactly 229 grey; other speakers keep the
// native tint at the same luminance, as Alyx keeps per-speaker colours).
constexpr float textScale=229.f/255.f;
inline float fontVirtual(float emRadians,float widthFactor){return virtualWidth*std::tan(emRadians)/widthFactor;}
// Native MaxTextWidth for the wrap (FUN_1402ebd70 wraps at +0x140 with font
// +0x148): rows then measure at most the panel width at fontVirtual.
inline float wrapWidth(float emRadians,float widthFactor,float nativeFont){return nativeFont*widthFactor/std::tan(emRadians);}
// Heavy shadow approximation (Alyx: 2 px offset, 8 px blur, strength 30 at a
// 70 px font = ~0.14 em down-right, ~0.08 em up-left): eight black copies on a ring of 0.10 em
// around (0.03, 0.03) em (R37 2b captures: the 0.07 em ring reached only 0.04 em up-left).
inline void haloOffset(unsigned index,float font,float& dx,float& dy) {
    const float a=static_cast<float>(index%8)*3.14159265358979f/4.f;
    dx=font*(.03f+.10f*std::cos(a));dy=font*(.03f+.10f*std::sin(a));
}
// The native draw shows at most two rows of an entry (the last two started
// rows). A window presents rows [2k, 2k+count) so every started row is drawn.
struct Window {bool draw=false;unsigned first=0,count=0,started=0;int reveal=-1;bool reserveTwo=false;};
// lengths: current row lengths (row 0 includes a name prefix of `prefix`
// characters once the native draw has applied it); reveal: the entry's native
// revealed character count (<0 or beyond the text = everything).
// perWindow 1 (R37 2b, eye captures r37k: the native aligns the rows of ONE call on that call's widest
// row, so two-row windows of one entry started at different left edges, a 6 px jag in capture 73):
// every row is its own call, each centred on its own width as Alyx centres its caption lines.
inline Window window(const int* lengths,unsigned rows,int reveal,int prefix,unsigned k,unsigned perWindow=2) {
    perWindow=perWindow<1?1u:(perWindow>2?2u:perWindow);
    Window w;w.first=perWindow*k;if(w.first>=rows)return w;
    w.count=std::min(perWindow,rows-w.first);w.reserveTwo=w.count>1;
    long long total=0,before=0;for(unsigned j=0;j<rows;++j)total+=lengths[j];
    const bool full=reveal<0||reveal>total-prefix;
    for(unsigned j=0;j<w.first;++j)before+=lengths[j];
    const long long effective=static_cast<long long>(reveal)+prefix;
    w.reveal=full?-1:static_cast<int>(effective-before);
    long long chars=before;
    for(unsigned j=w.first;j<w.first+w.count;++j){if(full||effective-chars>=1)++w.started;chars+=lengths[j];}
    w.draw=w.started>0;return w;
}
}
}
