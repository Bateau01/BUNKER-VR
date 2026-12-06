// SPDX-License-Identifier: GPL-3.0-or-later
#include "bunker_render_addresses.h"
#include "gui_hooks.h"
#include "digital_bindings.h"
#include "gui_surface.h"
#include "subtitle_follow.h"
#include "bag_panel.h"
#include "script_bridge.h"
#include "native_hands.h"
#include "eye_geometry.h"
#include <MinHook.h>
#include <atomic>
#include <cstring>
#include <cwchar>
#include <limits>

namespace bvr {
namespace {
uintptr_t base=0;const bool* diagnostic=nullptr;LogFunction log=nullptr;
float subtitleDistance=1.65f;
using DrawSet=void (*)(void*,void*);
using CopyBack=void (*)(void*,void*);
using DrawSubtitles=void (*)(void*);
DrawSet originalDrawSet=nullptr;CopyBack originalCopyBack=nullptr;DrawSubtitles originalSubtitles=nullptr;
DrawSubtitles originalDrawObjects=nullptr;
void* subtitleSet=nullptr;void* guiOwner=nullptr;void* attachedViewport=nullptr;
void* eyeScene=nullptr;void* eyeViewport=nullptr;void* eyeFrustum=nullptr;
bool drawingLate=false,lateComplete=false,visible=false;uint64_t fingerprint=0,lastFrame=0;
GuiComfort comfort;unsigned lateDraws=0;
void (*beforeHud)(void*)=nullptr;void* beforeHudContext=nullptr;
bool textProbe=false;unsigned probeSamples=0;
// R37 row 21 (U7): Alyx subtitle presentation (subtitle_follow.h). Snap keeps
// the pre-R37 path byte for byte (GuiComfort, x0.72/x1.35 layout, native
// wrap, look and box).
unsigned subtitleFollowMode=SubtitleFollowAlyx,subtitleWidthMode=1;
SubtitleFollow follow;std::atomic<uint64_t> snapTurns{0};
DrawSubtitles originalWrap=nullptr; // FUN_1402ebd70(voice): wraps the voice text into rows
unsigned wrapKey=0;                 // 0 native wrap, 1+width = Alyx wrap applied to the voices
bool alyxWrap=false;
float alyxFont=0,alyxEm=0;          // virtual font and em (radians) of the last Alyx draw
struct DrawnSubtitle {Matrix lease=identity();Vec3 head{},gaze{};float width=0;unsigned state=0;uint64_t tick=0;} drawnSubtitle;
Vec3 eyeGaze{};
unsigned subtitleReports=0,followReports=0,wrapReports=0;unsigned lastFollowState=0;
uint64_t alyxContent=0;unsigned alyxContentChanges=0,alyxRows=0; // fixture statistics (content = native fingerprint)
bool alyxActive(){return subtitleFollowMode!=SubtitleFollowSnap;}
double clockSeconds() {
    LARGE_INTEGER now{},frequency{};QueryPerformanceCounter(&now);QueryPerformanceFrequency(&frequency);
    return frequency.QuadPart?static_cast<double>(now.QuadPart)/static_cast<double>(frequency.QuadPart):0;
}
struct Name {char text[16]="BVR_Subtitles";uint64_t length=13,capacity=15;};
bool eligible() {
    auto state=scriptLifecycle();
    // Batch G2: a bag-held inventory keeps the eye pass (its GUI is on the bag).
    // R88i (audit): since R88 a camera cinematic is rendered in stereo (Comfort and Full 3D, the death and
    // wiring clips): that scene keeps the VR GUI pass (subtitles on their panel, the late HUD, the per-eye
    // fade) instead of falling back to head-locked 2D in each eye. The same rule as bvr_menu_retains_origin.
    return diagnostic&&*diagnostic&&state&&bvr_world_ready(state)&&!state->pause&&
        (!state->cinematic||bvr_scene_allows_stereo(state))&&(!state->inventory||state->bag_open);
}
// Interaction lessons and the ammo inspection stay hidden during any cinematic (unchanged).
bool hintEligible() {
    auto state=scriptLifecycle();
    return eligible()&&state&&!state->cinematic;
}
bool readable(const void* pointer,size_t size) {
    if(!pointer||!size)return false;
    uintptr_t at=reinterpret_cast<uintptr_t>(pointer),end=at+size;if(end<at)return false;
    while(at<end) {
        MEMORY_BASIC_INFORMATION info{};
        if(!VirtualQuery(reinterpret_cast<void*>(at),&info,sizeof(info))||info.State!=MEM_COMMIT||
           (info.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;
        uintptr_t next=reinterpret_cast<uintptr_t>(info.BaseAddress)+info.RegionSize;
        if(next<=at)return false;at=next;
    }
    return true;
}
void* hud() {
    void* root=nativeRead<void*>(reinterpret_cast<void*>(base),bvr::renderRva::gameRoot);
    return root?nativeRead<void*>(root,0x50):nullptr;
}
// Lookup through cGui ownership; never treat readable memory as lifetime.
void* namedSet(void* gui,void* gameHud,const char* text) {
    Name name{};std::memset(name.text,0,sizeof(name.text));
    name.length=std::strlen(text);if(name.length>15)return nullptr;
    std::memcpy(name.text,text,name.length);
    using GetSet=void* (*)(void*,const Name*);
    void* found=reinterpret_cast<GetSet>(base+bvr::renderRva::findGuiSet)(gui,&name);
    if(!found) {
        using CreateSet=void* (*)(void*,const Name*,void*);
        found=reinterpret_cast<CreateSet>(base+bvr::renderRva::createGuiSet)(gui,&name,nativeRead<void*>(gameHud,0x18));
        if(found)log("Native %s GuiSet created; cGui owns lifetime: %p",text,found);
    }
    if(found) {
        // Preserve authored virtual units and draw priority, not native owners.
        std::memcpy(static_cast<unsigned char*>(found)+0xf8,static_cast<unsigned char*>(gameHud)+0xf8,28);
        int priority=nativeRead<int>(gameHud,0x184);
        nativeWrite(found,0x184,priority==std::numeric_limits<int>::max()?priority:priority+1);
    }
    return found;
}
// Batch B2 (SOMA R94 VR_Hints): a separate upper-view hint surface with its
// own comfort anchor. The hint script draws text into it only while the DLL
// reports it attached; otherwise the native 2D hint draw is used.
void* hintSet=nullptr;void* hintViewport=nullptr;GuiComfort hintComfort;
void* bagSet=nullptr;void* bagViewport=nullptr;
// Bag laser beam and crafting progress ring (decisions B-10/B-11): mod-owned
// sets placed in the eye pass only, never drawn elsewhere.
void* laserSet=nullptr;void* laserViewport=nullptr;void* craftSet=nullptr;void* craftViewport=nullptr;
Vec3 eyeHeadPosition{};bool eyeHeadValid=false;
uint64_t hintVisibleTick=0,hintGeneration=0;bool hintWasVisible=false;
float bagAspect=bagPanelAspect;

namespace ih=interaction_hint;
struct HintOverlayPart {
    EntityIdentity mesh{};
    char bone[32]{};
    bool active=false,skinned=false;
};
struct HintSlot {
    ih::Lesson lesson;
    ih::Facing facing;
    InteractionHintTarget target{};
    char secondBone[32]{};
    Vec3 secondLocal{},lastSecondary{};
    HintOverlayPart parts[2]{};
    ih::Id id=ih::Id::Count;
    uint64_t epoch=0,step=0;
    double published=0;
    Vec3 lastTarget{},lastAnchor{};
    bool mirrored=false,haveLast=false,haveSecondary=false;
};
constexpr unsigned hintLessonCount=static_cast<unsigned>(ih::Id::Count);
HintSlot hints[3][hintLessonCount];
ih::Counts hintCounts[hintLessonCount]{};
struct HintFrame {
    ih::Panel panel{};
    ih::Leader lines[2]{};
    Vec3 target{};
    ih::Visual visual{};
    HintSlot* source=nullptr;
    bool active=false;
};
HintFrame hintFrames[3];
Matrix controllerPose[2]{};
ControllerButtonPicture drawnButtons[2]{};
bool controllerTracked[2]{};
struct AmmoInspection {
    EntityIdentity mesh{};
    ih::Facing facing{};
    uint64_t epoch=0,step=0;
    double published=0;
    unsigned side=0;
    bool shotgun=false;
    int loaded=-1,reserve=-1;
    wchar_t label[32]{};
};
AmmoInspection inspection;
uint64_t inspectionDrawEpoch=0;
unsigned inspectionDraws[2]{};
unsigned inspectionStages[2]{};
bool inspectionCurrent(const BvrLifecycle& life,double now) {
    return inspection.epoch && inspection.epoch==life.epoch && life.step>=inspection.step &&
        life.step-inspection.step<=1 && now>=inspection.published && now-inspection.published<=.12;
}
bool haveHints=false;
void* interactionTextSet=nullptr;
void* interactionLineSet=nullptr;
void* interactionHintDrawSet=nullptr;
void* interactionFont=nullptr;
void* interactionWhite=nullptr;
uint64_t interactionHintFrame=0;
void clearHints() {
    if(!haveHints)return;
    haveHints=false;
    for(auto& lane:hints)for(auto& slot:lane)slot={};
    for(auto& counts:hintCounts)counts={};
    for(auto& frame:hintFrames)frame={};
    interactionHintFrame=0;
}
bool hintSourceCurrent(const HintSlot& slot,const BvrLifecycle* life,double now) {
    return slot.id!=ih::Id::Count&&slot.epoch==life->epoch&&slot.published>0&&now>=slot.published&&
        now-slot.published<=.12&&life->step>=slot.step&&life->step-slot.step<=1;
}
struct ControllerContext {
    uint64_t epoch=0,storageTick=0,movementTick=0,drawTick=0;
    ih::Id movement=ih::Id::Count,drawn=ih::Id::Count;
} controllerContext;
bool sameMovementPrompt(ih::Id id){
    // The user-started holster placement prompt is never yielded to a story hint.
    if(id==ih::Id::HolsterPlace)return true;
    return ih::movementLesson(id)&&controllerContext.movement==id&&
        GetTickCount64()-controllerContext.movementTick<180;
}
// Both eyes share geometry from the same rendered head and drawn hands.
void updateInteractionHintFrames(uint64_t epoch,uint64_t frame,const Matrix& head,const ih::LeaderEye (&eyes)[2]) {
    if(interactionHintFrame==frame)return;
    interactionHintFrame=frame;
    auto* life=scriptLifecycle();
    for(auto& visual:hintFrames)visual={};
    if((!haveHints&&!inspection.epoch)||!life||!hintEligible()||life->epoch!=epoch)return;
    const double now=clockSeconds();
    const Vec3 facing{head.m[2],head.m[6],head.m[10]};
    for(unsigned side=0;side<std::size(hints);++side) {
        auto& view=hintFrames[side];
        // R88i (audit: the revolver load/close lessons were never drawn: the open cylinder's ammo inspection took
        // this lane first): a lesson actually showing on this side (not yet learned) wins; the counter returns
        // once it has retired or hidden.
        bool lessonShowing=false;
        for(const auto& hint:hints[side])
            if(hint.epoch==epoch&&now-hint.published<=.35&&hint.lesson.sample(now).panel>0){lessonShowing=true;break;}
        // R88o (release qualification 1881, tr-pumpsoundleft: with native hints no longer hiding the lessons, a
        // shotgun lesson on this hand hid the counter of a deliberate chamber check): the shotgun's counter is the
        // answer to an explicit half pull and wins; the revolver's (shown while the cylinder is open) yields (R88i).
        if(side==inspection.side && (inspection.shotgun || !lessonShowing) && inspectionCurrent(*life,now)) {
            auto& stages=inspectionStages[inspection.shotgun?1:0];
            stages|=2;
            // Centre of m_Shotgun_Shell_01 in shotgun_check_ammo_idle, in the
            // fixed receiver bone's coordinates. This anchor exists even when empty.
            constexpr Vec3 chamberCentre{1.707883f,3.770500f,0.f};
            if(readNativeHintBonePoint(epoch,inspection.mesh,inspection.shotgun?"j_trench_shotgun":"j_cylinder",
                                      inspection.shotgun?chamberCentre:Vec3{},view.target)) {
                stages|=4;
                view.active=inspection.shotgun
                    ? ih::panelAt(inspection.facing,ih::plus(view.target,{0,.045f,0}),eyeHeadPosition,facing,.8f,view.panel)
                    : ih::panel(inspection.facing,view.target,eyeHeadPosition,facing,true,1.f,view.panel);
                if(view.active) {
                    stages|=8;
                    view.visual={1.f,1.f,0.f,1.f};
                    ih::leader(view.panel.bottom,view.target,eyeHeadPosition,view.lines[0],eyes);
                    continue;
                }
            }
        }
        float distance=0;
        Vec3 anchor{};
        for(auto& hint:hints[side]) {
            if(hint.epoch!=epoch||now-hint.published>.35||hint.lesson.sample(now).panel<=0)continue;
            Matrix matrix;
            Vec3 currentAnchor;
            const auto* def=ih::definition(hint.id);
            if(!def)continue;
            if(ih::controllerLesson(hint.id)){
                if(side>1||!controllerTracked[side]||!hintSourceCurrent(hint,life,now))continue;
                hint.lastTarget=transform(controllerPose[side],hint.target.local);
                hint.lastAnchor={controllerPose[side].m[3],controllerPose[side].m[7],controllerPose[side].m[11]};
                hint.haveLast=true;
            } else if(hintSourceCurrent(hint,life,now)&&readNativeHintTargetFrame(epoch,hint.target.mesh,hint.target.bone,matrix)&&
               (side==2||readNativeDrawnHandPoint(epoch,side,-1,currentAnchor))) {
                hint.lastTarget=transform(matrix,hint.target.local);
                hint.lastAnchor=side==2?hint.lastTarget:currentAnchor;
                hint.haveLast=true;
                Matrix secondary;
                hint.haveSecondary=hint.secondBone[0]&&readNativeHintTargetFrame(epoch,hint.target.mesh,hint.secondBone,secondary);
                if(hint.haveSecondary)hint.lastSecondary=transform(secondary,hint.secondLocal);
            } else {
                // Finish the brief fade on value copies, even if the item was
                // removed before the next eye. Never follow a retired mesh.
                hint.lesson.update(def->rules,{false,false,false,false},hintCounts[static_cast<unsigned>(hint.id)],0.,now);
            }
            if(!hint.haveLast)continue;
            const auto visual=hint.lesson.sample(now);
            if(visual.panel<=0)continue;
            const Vec3 delta=ih::minus(hint.lastTarget,side<2?hint.lastAnchor:eyeHeadPosition);
            const auto d=ih::dot(delta,delta);
            if(!ih::prefers(hint.id,d,view.source?view.source->id:ih::Id::Count,distance))continue;
            view.target=hint.lastTarget;
            view.visual=visual;
            view.source=&hint;
            anchor=hint.lastAnchor;
            distance=d;
        }
        if(!view.source)continue;
        if(view.source->id==ih::Id::GeneratorFunnel||view.source->id==ih::Id::FuelBottleCork)
            view.active=ih::panelAt(view.source->facing,ih::plus(anchor,{0,.15f,0}),eyeHeadPosition,
                                    facing,view.visual.scale*(view.source->id==ih::Id::GeneratorFunnel?1.65f:1.f),
                                    view.panel,true);
        else
            view.active=ih::panel(view.source->facing,anchor,eyeHeadPosition,facing,side<2,view.visual.scale,view.panel);
        if(view.active&&view.visual.line>0) {
            ih::leader(view.panel.bottom,view.target,eyeHeadPosition,view.lines[0],eyes);
            if(view.source->haveSecondary)
                ih::leader(view.panel.bottom,view.source->lastSecondary,eyeHeadPosition,view.lines[1],eyes);
        }
        // R88t troubleshooting (user on 1898: the trench world lessons - ammo, brick, rags, grenade door - were
        // offered and counted as displayed, yet nothing was seen in the headset): where a world lesson is anchored
        // on this render, against the eye. Bounded: 4 records per lesson per epoch, at least 1 s apart.
        if(side==2&&log) {
            static uint64_t anchorEpoch=0;static unsigned anchorRecords[128]{};static double anchorLast[128]{};
            if(anchorEpoch!=epoch){anchorEpoch=epoch;for(auto& c:anchorRecords)c=0;for(auto& t:anchorLast)t=-10.;}
            const unsigned key=static_cast<unsigned>(view.source->id)&127;
            if(anchorRecords[key]<4&&now-anchorLast[key]>=1.) {
                ++anchorRecords[key];anchorLast[key]=now;
                const Vec3 to=ih::minus(view.target,eyeHeadPosition);
                log("Interaction hint world anchor: id=%u active=%d panel=%.2f pulse=%.2f target=(%.3f,%.3f,%.3f) eye=(%.3f,%.3f,%.3f) dist=%.2f facingDot=%.2f bone=%s",
                    key,int(view.active),view.visual.panel,view.visual.pulse,view.target.x,view.target.y,view.target.z,
                    eyeHeadPosition.x,eyeHeadPosition.y,eyeHeadPosition.z,std::sqrt(ih::dot(to,to)),
                    ih::dot(to,facing)/std::fmax(1e-4f,std::sqrt(ih::dot(to,to))),
                    [&]{const char* b=view.source->target.bone;return b&&b[0]?b:"-";}());
            }
        }
    }
}

struct VisibleHintOverlay {
    uint64_t epoch=0;
    EntityIdentity mesh{};
};
VisibleHintOverlay visibleHintOverlays[6];
unsigned visibleHintOverlayCount=0;
void hideInteractionHintOverlays() {
    for(unsigned i=0;i<visibleHintOverlayCount;++i) {
        const auto& overlay=visibleHintOverlays[i];
        hideNativeHintOverlay(overlay.epoch,overlay.mesh);
    }
    visibleHintOverlayCount=0;
}
void prepareInteractionHintOverlays(uint64_t epoch,unsigned eye,const ih::LeaderEye& optics) {
    const auto* life=scriptLifecycle();
    if(!life||!hintEligible()||life->epoch!=epoch)return;
    for(unsigned i=0;i<std::size(hints);++i) {
        const auto& view=hintFrames[i];
        if(!view.source||!view.active||view.visual.pulse<=0)continue;
        const auto& slot=*view.source;
        // R88o (user 2026-11-29: "the native hint system (the text one) is overriding the Alyx-style visual
        // hints"; decision: the Alyx hint wins): a native story hint no longer hides interaction hints. A
        // native hint teaching the same action yields instead (vr_hints.hps BunkerVRNativeHintCovered).
        if(ih::controllerLesson(slot.id)){
            if(i>1||!controllerTracked[i]||slot.target.mesh.isInvalid()||!slot.parts[0].active)continue;
            // The casing fades in once with the lesson. Only the mapped control
            // cycles in brightness. Both eyes use the same frame sample.
            const auto colors=ih::controllerColors(view.visual);
            const bool bodyDraw=placeNativeHintOverlay(epoch,slot.target.mesh,controllerPose[i],colors.body);
            if(bodyDraw)
                visibleHintOverlays[visibleHintOverlayCount++]={epoch,slot.target.mesh};
            const bool buttonDraw=placeNativeHintOverlay(epoch,slot.parts[0].mesh,controllerPose[i],colors.button);
            if(buttonDraw)
                visibleHintOverlays[visibleHintOverlayCount++]={epoch,slot.parts[0].mesh};
            static const bool capture=[]{
                wchar_t mode[4]{};
                return GetEnvironmentVariableW(L"K3_CONTROLLER_LESSON_EYES",mode,4)==1&&mode[0]==L'1';
            }();
            static unsigned captured[2]{};
            if(capture&&eye<2&&captured[eye]<180&&log){
                ++captured[eye];
                auto point=transform(optics.view,view.target);
                auto grip=transform(optics.view,{controllerPose[i].m[3],controllerPose[i].m[7],controllerPose[i].m[11]});
                auto local=slot.target.local;
                log("Controller tutorial: frame=%llu eye=%u side=%u component=%u meshes=%d/%d bodyAlpha=%.3f buttonAlpha=%.3f eyePoint=(%.4f,%.4f,%.4f) gripEye=(%.4f,%.4f,%.4f) buttonLocal=(%.5f,%.5f,%.5f)",
                    static_cast<unsigned long long>(interactionHintFrame),eye,i,slot.target.button&255,
                    int(bodyDraw),int(buttonDraw),colors.body[3],colors.button[3],point.x,point.y,point.z,
                    grip.x,grip.y,grip.z,local.x,local.y,local.z);
            }
            continue;
        }
        const float color[]{1.f,.55f,0.f,view.visual.pulse};
        for(const auto& part:slot.parts) {
            if(!part.active)continue;
            Matrix pose{};
            bool framed=false;
            const bool shown=part.skinned?placeNativeHintSkin(epoch,slot.target.mesh,part.mesh,color):
                (framed=readNativeHintTargetFrame(epoch,slot.target.mesh,part.bone,pose))&&placeNativeHintOverlay(epoch,part.mesh,pose,color);
            // R88t troubleshooting (trench world lessons never seen): whether the pulsing shell was placed, and where.
            if(i==2&&eye==0&&log) {
                static uint64_t shellEpoch=0;static unsigned shellRecords[128]{};
                if(shellEpoch!=epoch){shellEpoch=epoch;for(auto& c:shellRecords)c=0;}
                const unsigned key=static_cast<unsigned>(slot.id)&127;
                if(shellRecords[key]<3) {
                    ++shellRecords[key];
                    log("Interaction hint shell: id=%u skinned=%d framed=%d shown=%d origin=(%.3f,%.3f,%.3f) axisLen=(%.3f,%.3f,%.3f) pulse=%.2f",
                        key,int(part.skinned),int(framed),int(shown),pose.m[3],pose.m[7],pose.m[11],
                        std::sqrt(pose.m[0]*pose.m[0]+pose.m[4]*pose.m[4]+pose.m[8]*pose.m[8]),
                        std::sqrt(pose.m[1]*pose.m[1]+pose.m[5]*pose.m[5]+pose.m[9]*pose.m[9]),
                        std::sqrt(pose.m[2]*pose.m[2]+pose.m[6]*pose.m[6]+pose.m[10]*pose.m[10]),color[3]);
                }
            }
            if(slot.id==ih::Id::FlarePull) {
                static unsigned samples=0;
                static const bool privateTest=[] {
                    wchar_t background[4]{};
                    return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",background,4)==1&&background[0]==L'1';
                }();
                if(samples<8&&log&&privateTest) {
                    ++samples;
                    log("Flare hint overlay: frame=%llu side=%u ready=%d origin=(%.4f,%.4f,%.4f) pulse=%.3f",
                        static_cast<unsigned long long>(interactionHintFrame),i,int(shown),pose.m[3],pose.m[7],pose.m[11],color[3]);
                }
            }
            if(shown)
                visibleHintOverlays[visibleHintOverlayCount++]={epoch,part.mesh};
        }
    }
}
void* ensureSet() {
    void* gui=nativeRead<void*>(reinterpret_cast<void*>(base),bvr::renderRva::guiRoot);void* gameHud=hud();
    if(!gui||!gameHud)return nullptr;
    void* found=namedSet(gui,gameHud,"BVR_Subtitles");
    if(found&&alyxActive()) {
        // R37 U7: a fixed 1024x768 surface with offset 0 (as BVR_Hints), so the
        // angular text size never depends on the desktop window (diag B.3-6).
        // Snap keeps the GameHud copy above (pre-R37 behaviour).
        nativeWrite(found,0xfc,subtitle_layout::virtualWidth);nativeWrite(found,0x100,subtitle_layout::virtualHeight);
        nativeWrite(found,0x104,0.f);nativeWrite(found,0x108,0.f);
    }
    if(found!=subtitleSet||gui!=guiOwner) {subtitleSet=found;guiOwner=gui;attachedViewport=nullptr;comfort.reset();follow.reset();
        hintSet=nullptr;hintViewport=nullptr;hintComfort.reset();bagSet=nullptr;bagViewport=nullptr;
        laserSet=laserViewport=craftSet=craftViewport=nullptr;
        interactionTextSet=interactionLineSet=nullptr;}
    void* hints=namedSet(gui,gameHud,"BVR_Hints");
    if(hints) {
        // SOMA R94: a fixed virtual 1024x768 hint surface with offset 0, not the
        // desktop HUD units (16:9/21:9 put the hint off-centre and shrank it;
        // diag-settings-subtitles B.3). Zoom and Z range stay from the HUD
        // (cGuiSet::SetVirtualSize layout, FUN_1403435f0: +fc/+100 size,
        // +104/+108 offset).
        nativeWrite(hints,0xfc,1024.f);nativeWrite(hints,0x100,768.f);
        nativeWrite(hints,0x104,0.f);nativeWrite(hints,0x108,0.f);
    }
    if(hints!=hintSet){hintSet=hints;hintViewport=nullptr;hintComfort.reset();}
    // Batch G5: the mod-owned, non-pausing bag inventory surface. Its own fixed
    // virtual units (bag_panel.h); the game HUD set is never placed on the bag.
    void* bag=namedSet(gui,gameHud,"BVR_Bag");
    if(bag) {
        nativeWrite(bag,0xfc,bagPanelVirtualWidth);nativeWrite(bag,0x100,bagPanelVirtualHeight);
        nativeWrite(bag,0x104,0.f);nativeWrite(bag,0x108,0.f);
    }
    if(bag!=bagSet){bagSet=bag;bagViewport=nullptr;}
    void* laser=namedSet(gui,gameHud,"BVR_Laser");
    if(laser){nativeWrite(laser,0xfc,1000.f);nativeWrite(laser,0x100,10.f);nativeWrite(laser,0x104,0.f);nativeWrite(laser,0x108,0.f);}
    if(laser!=laserSet){laserSet=laser;laserViewport=nullptr;}
    void* craft=namedSet(gui,gameHud,"BVR_Craft");
    if(craft){nativeWrite(craft,0xfc,200.f);nativeWrite(craft,0x100,200.f);nativeWrite(craft,0x104,0.f);nativeWrite(craft,0x108,0.f);}
    if(craft!=craftSet){craftSet=craft;craftViewport=nullptr;}
    return found;
}
bool attachSet(void* viewport,void* set) {
    // AddGuiSet does not deduplicate; a viewport may persist across map epochs.
    auto sentinel=nativeRead<void*>(viewport,0xe0);auto count=nativeRead<uint64_t>(viewport,0xe8);
    if(!sentinel||count>4096)return false;
    void* node=nativeRead<void*>(sentinel,0);bool found=false;
    for(uint64_t i=0;i<count&&node!=sentinel;++i) {
        if(!readable(node,24))return false;
        if(nativeRead<void*>(node,16)==set){found=true;break;}node=nativeRead<void*>(node,0);
    }
    if(!found)reinterpret_cast<void (*)(void*,void*)>(base+bvr::renderRva::attachGuiSet)(viewport,set);
    return true;
}
bool hashWide(const void* string,uint64_t& hash) {
    if(!readable(string,32))return false;
    auto length=nativeRead<uint64_t>(string,16),capacity=nativeRead<uint64_t>(string,24);
    if(length>65536||length>capacity)return false;
    const auto* text=capacity>7?nativeRead<const uint16_t*>(string,0):static_cast<const uint16_t*>(string);
    if(length&&!readable(text,static_cast<size_t>(length)*2))return false;
    hash^=length;hash*=1099511628211ULL;
    for(uint64_t i=0;i<length;++i){hash^=text[i];hash*=1099511628211ULL;}
    return true;
}
bool subtitleFingerprint(void* handler,uint64_t& result) {
    auto begin=nativeRead<uintptr_t>(handler,0x300),end=nativeRead<uintptr_t>(handler,0x308);
    if(end<begin||(end-begin)%0x60||(end-begin)/0x60>256)return false;
    if(end!=begin&&!readable(reinterpret_cast<void*>(begin),end-begin))return false;
    uint64_t hash=1469598103934665603ULL;
    for(auto at=begin;at<end;at+=0x60) {
        auto entry=reinterpret_cast<void*>(at);
        auto a=nativeRead<uintptr_t>(entry,0),b=nativeRead<uintptr_t>(entry,8);
        if(b<a||(b-a)%32||(b-a)/32>256)return false;
        if(!hashWide(reinterpret_cast<void*>(at+0x18),hash))return false;
        for(;a<b;a+=32)if(!hashWide(reinterpret_cast<void*>(a),hash))return false;
    }
    result=hash;return true;
}
// R37 U7. Native voice text wrap FUN_1402ebd70(voice) [V Ghidra]: called at
// voice start (FUN_1402f6530), on the subtitle settings reload
// (FUN_1402f3d90, all voices) and FUN_1402f9080. It rebuilds voice+0x170 rows
// with FUN_1403a8430(font +0x248, MaxTextWidth +0x140, size +0x148) of the
// handler voice+0x10. In the Alyx regime the width is the panel width in em,
// for this call only; flat/desktop states keep the native rows.
void wrapVoice(void* voice) {
    void* handler=voice&&readable(voice,0x18)?nativeRead<void*>(voice,0x10):nullptr;
    if(!alyxWrap||!handler||!readable(static_cast<unsigned char*>(handler)+0x140,12)){originalWrap(voice);return;}
    const float width=nativeRead<float>(handler,0x140),size=nativeRead<float>(handler,0x148);
    if(!(size>0&&size<200)||!std::isfinite(width)){originalWrap(voice);return;}
    nativeWrite(handler,0x140,subtitle_layout::wrapWidth(subtitle_alyx::emRadians(size),subtitle_alyx::widthFactor(subtitleWidthMode),size));
    originalWrap(voice);
    nativeWrite(handler,0x140,width);
}
// Re-wrap every voice, as the native settings reload does (voice pointer list
// at handler+0x288..0x290, FUN_1402f3d90 loop at 0x1402f45f3), when the wrap
// regime changes (stereo Alyx panel on/off, width setting). Each voice must
// point back to this handler (+0x10) or nothing is re-wrapped.
void syncWrap(void* handler,bool alyx) {
    const unsigned key=alyx?1+subtitleWidthMode:0;
    if(key==wrapKey)return;
    wrapKey=key;alyxWrap=alyx;
    const auto begin=nativeRead<uintptr_t>(handler,0x288),end=nativeRead<uintptr_t>(handler,0x290);
    unsigned count=0;bool rejected=end<begin||(end-begin)%8||(end-begin)/8>256||
        (end!=begin&&!readable(reinterpret_cast<void*>(begin),end-begin));
    for(auto at=begin;!rejected&&at<end;at+=8) {
        void* voice=*reinterpret_cast<void**>(at);
        if(voice&&(!readable(voice,0x1c8)||nativeRead<void*>(voice,0x10)!=handler))rejected=true;
    }
    for(auto at=begin;!rejected&&at<end;at+=8)if(void* voice=*reinterpret_cast<void**>(at)){wrapVoice(voice);++count;}
    if(log&&wrapReports<24){++wrapReports;log("Subtitle wrap regime: alyx=%d width=%u rewrapped=%u rejected=%d",alyx,subtitleWidthMode,count,rejected);}
}
// R37 U7 Alyx presentation of the native VoiceHandler draw (FUN_1402e5a50,
// Ghidra-verified layout): per entry (0x60: +0 rows begin/end, +0x18 name,
// +0x38 colour rgba, +0x48 revealed characters, +0x4d no-name, +0x4e shown
// when the HUD filter is set) the native draw lays rows upward from TextY
// (+0x144) with step font*1.1, centred at lux root CenterSize.x (+0x58)/2,
// shows only the last two started rows, prefixes "Name:  " into row 0, and
// draws the box only when SubtitleBGAlpha (+0x150) > 0. Each call here
// presents one entry and a two-row window of it, so every started row shows,
// stacked downward from the anchor (newest at the bottom, as Alyx). Eight
// black copies queued first form the heavy shadow (render objects keep the
// set's insertion sequence, FUN_14033f830 +0xe0), then the text in Alyx grey.
void queueSubtitleTextProbe(void* handler,void* set,float fontSize) {
    if(!textProbe||!lastFrame||probeSamples>=300)return;
    // Private font path check. Normal launches never supply this option.
    struct WideText {const wchar_t* pointer;uint64_t unused=0,length=23,capacity=23;};
    WideText text{L"VR subtitle diagnostic"};text.length=std::wcslen(text.pointer);text.capacity=text.length;
    float pos[]{nativeRead<float>(set,0xfc)*.5f,nativeRead<float>(set,0x100)*.82f,.9f};
    float size[]{fontSize,fontSize},color[]{1,1,1,1};
    void* font=nativeRead<void*>(handler,0x248);
    using DrawFont=void (*)(void*,const WideText*,void*,const float*,const float*,const float*,int,int);
    if(font&&fontSize>0&&fontSize<200) {
        reinterpret_cast<DrawFont>(base+bvr::renderRva::drawFont)(set,&text,font,pos,size,color,2,2);
        if(probeSamples++<2)log("Native subtitle text probe queued: virtual=%gx%g font=%g",nativeRead<float>(set,0xfc),nativeRead<float>(set,0x100),fontSize);
    }
}
// Every handler, entry and root field written here is restored before return;
// the entries are destroyed by the caller right after (FUN_1402f4660).
void alyxSubtitles(void* handler,void* set,void* root) {
    const auto before=nativeRead<uintptr_t>(set,0xb8);
    // Text identity before any mutation (rows and names; reveal excluded):
    // counts new lines for the "no re-anchor on a new line" checks.
    uint64_t content=0;
    if(subtitleFingerprint(handler,content)&&content!=alyxContent){alyxContent=content;++alyxContentChanges;}
    const float size=nativeRead<float>(handler,0x148);
    const auto entriesBegin=nativeRead<uintptr_t>(handler,0x300),entriesEnd=nativeRead<uintptr_t>(handler,0x308);
    const bool layout=size>0&&size<200&&entriesEnd>entriesBegin&&(entriesEnd-entriesBegin)%0x60==0&&
        (entriesEnd-entriesBegin)/0x60<=64&&readable(reinterpret_cast<void*>(entriesBegin),entriesEnd-entriesBegin);
    auto previous=nativeRead<void*>(root,0x50);
    nativeWrite(root,0x50,set);
    if(!layout) {
        // No entries (the native returns at once) or an unexpected layout.
        originalSubtitles(handler);
        visible=nativeRead<uintptr_t>(set,0xb8)!=before;
        queueSubtitleTextProbe(handler,set,subtitle_layout::fontVirtual(subtitle_alyx::emRadians(size),subtitle_alyx::widthFactor(subtitleWidthMode)));
        nativeWrite(root,0x50,previous);
        return;
    }
    const float factor=subtitle_alyx::widthFactor(subtitleWidthMode),em=subtitle_alyx::emRadians(size);
    const float font=subtitle_layout::fontVirtual(em,factor),row=font*subtitle_layout::rowPitch;
    const float savedY=nativeRead<float>(handler,0x144),savedShadow=nativeRead<float>(handler,0x14c);
    const float savedBox=nativeRead<float>(handler,0x150),savedOffset=nativeRead<float>(handler,0x2e0);
    const float savedCentre=nativeRead<float>(root,0x58);
    const auto savedDirection=nativeRead<unsigned char>(handler,0x121);
    bool filter=false;
    if(void* ui=nativeRead<void*>(root,0xe0);ui&&readable(static_cast<unsigned char*>(ui)+0x41e,1))filter=nativeRead<char>(ui,0x41e)!=0;
    // Alyx: no box; the halo replaces the 1-unit native drop shadow.
    nativeWrite(handler,0x148,font);nativeWrite(handler,0x14c,0.f);nativeWrite(handler,0x150,0.f);
    float top=subtitle_layout::anchorY-.5f*font;unsigned calls=0,rows=0,entries=0;int prefixSeen=0;
    for(auto at=entriesBegin;at<entriesEnd;at+=0x60) {
        auto* entry=reinterpret_cast<unsigned char*>(at);
        if(filter&&!nativeRead<unsigned char>(entry,0x4e))continue;
        const auto rowsBegin=nativeRead<uintptr_t>(entry,0),rowsEnd=nativeRead<uintptr_t>(entry,8);
        if(rowsEnd<=rowsBegin||(rowsEnd-rowsBegin)%32||(rowsEnd-rowsBegin)/32>64||
           !readable(reinterpret_cast<void*>(rowsBegin),rowsEnd-rowsBegin))continue;
        const unsigned count=static_cast<unsigned>((rowsEnd-rowsBegin)/32);
        int lengths[64]{};
        auto readLengths=[&]{for(unsigned j=0;j<count;++j){const auto n=nativeRead<uint64_t>(reinterpret_cast<void*>(rowsBegin+32*j),16);lengths[j]=n>65536?65536:static_cast<int>(n);}};
        readLengths();
        const int reveal=nativeRead<int>(entry,0x48),firstLength=lengths[0];
        const auto noName=nativeRead<unsigned char>(entry,0x4d);
        float colour[4];std::memcpy(colour,entry+0x38,sizeof(colour));
        int prefix=0;bool first=true;++entries;
        // R88l (audit): one row per window since R37 2b (perWindow 1), so the bound is the 64 accepted rows
        // (k<32 was the two-row-window bound and dropped rows 33-64 of a long entry).
        for(unsigned k=0;k<64;++k) {
            auto window=subtitle_layout::window(lengths,count,reveal,prefix,k,1);
            if(window.first>=count||(!first&&!window.draw))break;
            nativeWrite(entry,0,rowsBegin+32*window.first);nativeWrite(entry,8,rowsBegin+32*(window.first+window.count));
            nativeWrite(handler,0x300,at);nativeWrite(handler,0x308,at+0x60);
            const float y=top+(window.reserveTwo?2.f:1.f)*row;
            for(unsigned pass=0;pass<9;++pass) {
                const bool halo=pass<8;float dx=0,dy=0;
                if(halo)subtitle_layout::haloOffset(pass,font,dx,dy);
                // After the native call that applied the name prefix, later
                // calls draw the prefixed row 0 as it is (no second prefix).
                if(!first){nativeWrite(entry,0x4d,static_cast<unsigned char>(1));nativeWrite(entry,0x48,window.reveal);}
                const float s=halo?0.f:subtitle_layout::textScale;
                const float shade[4]{colour[0]*s,colour[1]*s,colour[2]*s,colour[3]};
                std::memcpy(entry+0x38,shade,sizeof(shade));
                nativeWrite(handler,0x121,static_cast<unsigned char>(halo||k?0:savedDirection));
                nativeWrite(handler,0x144,y+dy);nativeWrite(root,0x58,subtitle_layout::virtualWidth+2*dx);
                nativeWrite(handler,0x2e0,0.f);
                originalSubtitles(handler);++calls;
                if(first) {
                    first=false;readLengths();
                    const int grown=lengths[0]-firstLength;
                    if(grown>0&&grown<=128){prefix=grown;prefixSeen=grown;}
                    window=subtitle_layout::window(lengths,count,reveal,prefix,k,1);
                }
            }
            const auto shown=subtitle_layout::window(lengths,count,reveal,prefix,k,1);
            top+=static_cast<float>(shown.started)*row;rows+=shown.started;
        }
        nativeWrite(entry,0,rowsBegin);nativeWrite(entry,8,rowsEnd);
        nativeWrite(entry,0x48,reveal);nativeWrite(entry,0x4d,noName);std::memcpy(entry+0x38,colour,sizeof(colour));
    }
    nativeWrite(handler,0x300,entriesBegin);nativeWrite(handler,0x308,entriesEnd);
    nativeWrite(handler,0x144,savedY);nativeWrite(handler,0x148,size);nativeWrite(handler,0x14c,savedShadow);
    nativeWrite(handler,0x150,savedBox);nativeWrite(handler,0x121,savedDirection);
    nativeWrite(handler,0x2e0,0.f); // the native draw ends with +0x2e0 = 0
    nativeWrite(root,0x58,savedCentre);nativeWrite(root,0x50,previous);
    const bool wasVisible=visible;
    visible=nativeRead<uintptr_t>(set,0xb8)!=before;
    queueSubtitleTextProbe(handler,set,font);
    alyxFont=font;alyxEm=em;alyxRows=rows;
    if(visible&&!wasVisible&&log&&subtitleReports<8) {
        ++subtitleReports;
        log("Alyx subtitle onset: entries=%u rows=%u calls=%u size=%g em=%.2fdeg font=%.1f width=%u nativeY=%g offset=%g "
            "centre=%g hud=%gx%g set=%gx%g+%g,%g zoom=%g box=%g shadow=%g filter=%d prefix=%d d=%.2f",
            entries,rows,calls,size,em*57.29578f,font,subtitleWidthMode,savedY,savedOffset,savedCentre,
            nativeRead<float>(root,0x60),nativeRead<float>(root,0x64),nativeRead<float>(set,0xfc),nativeRead<float>(set,0x100),
            nativeRead<float>(set,0x104),nativeRead<float>(set,0x108),nativeRead<float>(set,0xf8),savedBox,savedShadow,filter,prefixSeen,subtitleDistance);
    }
}
void subtitles(void* handler) {
    const bool ok=eligible();
    void* set=ok?ensureSet():nullptr;
    syncWrap(handler,set&&attachedViewport&&alyxActive());
    if(!ok){visible=false;originalSubtitles(handler);return;}
    if(!set||!attachedViewport){visible=false;originalSubtitles(handler);return;}
    void* root=nativeRead<void*>(reinterpret_cast<void*>(base),bvr::renderRva::gameRoot);
    if(!root){originalSubtitles(handler);return;}
    if(alyxActive()){alyxSubtitles(handler,set,root);return;}
    uint64_t content=0;bool known=subtitleFingerprint(handler,content);
    auto previous=nativeRead<void*>(root,0x50);
    auto before=nativeRead<uintptr_t>(set,0xb8);
    nativeWrite(root,0x50,set);
    const float authoredY=nativeRead<float>(handler,0x144),authoredFont=nativeRead<float>(handler,0x148);
    const bool layout=std::isfinite(authoredY)&&authoredFont>0&&authoredFont<200;
    if(layout) {
        // SOMA FH custom-surface layout. Keep the game's selected font size
        // as the source, and restore it before any other native consumer.
        nativeWrite(handler,0x144,authoredY*.72f);
        nativeWrite(handler,0x148,authoredFont*1.35f);
    }
    originalSubtitles(handler);
    visible=nativeRead<uintptr_t>(set,0xb8)!=before;
    queueSubtitleTextProbe(handler,set,nativeRead<float>(handler,0x148));
    if(layout) {nativeWrite(handler,0x144,authoredY);nativeWrite(handler,0x148,authoredFont);}
    nativeWrite(root,0x50,previous);
    // Revealed character count and alpha are intentionally excluded.
    if(known)fingerprint=content;
}
// Late HUD crop clamp (eye_geometry.h hudVisibleBand/hudCropShifts). The stereo renderer
// publishes both eyes' crops after guiBeginEye; guiEndEye clears them. Engine render thread.
// Native record layout, FUN_140341fc0 (cGuiSet render, Ghidra): set +0xb0..+0xb8 is a vector
// of 0xd0-byte draw records; record +0 gfx element (its +0x20 points at a 4-vertex template,
// stride 0x40, position x/y at +0/+4), +8/+0xc/+0x10 position, +0x14/+0x18 size (vertex =
// template*size+position), +0x28 clip rectangle pointer (x,y,w,h; scissor only when w>0),
// +0x38 rotated flag. FUN_140341a60 writes the 2D ortho (+0x135 == 0) row-major at +0x188,
// so ndcY = m[5]*y + m[7] (+0x19c, +0x1a4). Rendering sorts the records in place and reuses
// record 0 as scratch, so moved records are restored by content after the native draw.
bool hudBandSet=false;int hudCrops[2][4]{};
constexpr unsigned hudClampLimit=4096,hudMovedLimit=256;
HudSpan hudSpans[hudClampLimit];float hudShifts[hudClampLimit];
struct HudMoved {void* gfx;float x,z,w,h,moved,original;};
HudMoved hudMoved[hudMovedLimit];unsigned hudMovedCount=0,hudClampReports=0;
bool modOwnedSet(void* set) {
    return set==subtitleSet||set==hintSet||set==bagSet||set==laserSet||set==craftSet||
           set==interactionTextSet||set==interactionLineSet;
}
// R88ad ultrawide (user decision 2026-12-05, "option 2"): the late eye HUD replay maps the stock HUD's full virtual
// width onto the eye, so a desktop wider than 16:9 drew native 3D text narrower than at 16:9 (introtext eye captures,
// 1920x1080 vs 2560x1080: the same line ~30% narrower at the same height). Wider than 16:9, every stock HUD record is
// scaled vertically about the HUD's NDC centre by (16/9)/aspect: letters keep their 16:9 shape (about 25% smaller at
// 21:9) and the whole screen stays visible. Full-screen layers (fades, black screens: taller than half the virtual
// height) keep their placement. 16:9 and narrower are unchanged. Restored by content after the native draw, as the
// crop clamp (records are sorted in place); scissor rectangles are scaled with their records and restored.
struct HudScaled {void* gfx;float x,z,w,y,h,originalY,originalH;};
constexpr unsigned hudScaledLimit=4096,hudClipLimit=64;
HudScaled hudScaled[hudScaledLimit];unsigned hudScaledCount=0,hudScaleReports=0;
struct HudClipSaved {float* clip;float y,h;};HudClipSaved hudClips[hudClipLimit];unsigned hudClipCount=0;
// The HUD's virtual aspect is the game window's client aspect (1933: test windows on a 1440p monitor had 1920x997 =
// 1.926 and 2.714 clients; the measured narrowing between them, 0.71, is their virtual-aspect ratio), so (16/9)/aspect
// restores the 16:9 letter shape at any width.
float lateHudUltrawideScale(void* set) {
    const float vw=nativeRead<float>(set,0xfc),vh=nativeRead<float>(set,0x100);
    if(!std::isfinite(vw)||!std::isfinite(vh)||vh<1.f||vw<1.f)return 1.f;
    const float aspect=vw/vh;
    if(!(aspect>16.f/9.f*1.01f)||aspect>8.f)return 1.f;
    return (16.f/9.f)/aspect;
}
unsigned scaleLateHud(void* set,float s) {
    hudScaledCount=0;hudClipCount=0;
    if(!(s>0.f&&s<1.f))return 0;
    const auto begin=nativeRead<uintptr_t>(set,0xb0),end=nativeRead<uintptr_t>(set,0xb8);
    if(end<=begin||(end-begin)%0xd0)return 0;
    const auto count=static_cast<unsigned>(std::min<uintptr_t>((end-begin)/0xd0,hudScaledLimit+1));
    if(count>hudScaledLimit){if(hudScaleReports<12&&log){++hudScaleReports;log("Late HUD ultrawide scale skipped: set=%p records>%u",set,hudScaledLimit);}return 0;}
    const float m5=nativeRead<float>(set,0x19c),m7=nativeRead<float>(set,0x1a4),vh=nativeRead<float>(set,0x100);
    if(!std::isfinite(m5)||!std::isfinite(m7)||std::fabs(m5)<1e-9f)return 0;
    const float centre=-m7/m5;   // virtual y at the eye's vertical centre
    for(unsigned i=0;i<count;++i) {
        auto* record=reinterpret_cast<void*>(begin+uintptr_t(i)*0xd0);
        void* gfx=nativeRead<void*>(record,0);
        const float y=nativeRead<float>(record,0xc),h=nativeRead<float>(record,0x18);
        if(!gfx||!std::isfinite(y)||!std::isfinite(h)||std::fabs(h)>.5f*vh)continue;   // full-screen layers keep their place
        const float ny=centre+(y-centre)*s,nh=h*s;
        hudScaled[hudScaledCount++]={gfx,nativeRead<float>(record,8),nativeRead<float>(record,0x10),nativeRead<float>(record,0x14),ny,nh,y,h};
        nativeWrite(record,0xc,ny);nativeWrite(record,0x18,nh);
        if(auto* clip=nativeRead<float*>(record,0x28);clip&&clip[2]>0) {
            bool seen=false;for(unsigned c=0;c<hudClipCount;++c)if(hudClips[c].clip==clip){seen=true;break;}
            if(!seen&&hudClipCount<hudClipLimit){hudClips[hudClipCount++]={clip,clip[1],clip[3]};
                clip[1]=centre+(clip[1]-centre)*s;clip[3]*=s;}
        }
    }
    if(hudScaleReports<12&&log&&hudScaledCount){++hudScaleReports;
        log("Late HUD ultrawide scale: set=%p records=%u scaled=%u clips=%u scale=%.3f centre=%.1f",set,count,hudScaledCount,hudClipCount,s,centre);}
    return hudScaledCount;
}
void restoreScaledHud(void* set) {
    const auto begin=nativeRead<uintptr_t>(set,0xb0),end=nativeRead<uintptr_t>(set,0xb8);
    if(hudScaledCount&&end>begin&&(end-begin)%0xd0==0&&(end-begin)/0xd0<=hudScaledLimit)
        for(auto at=begin;at<end;at+=0xd0) {
            auto* record=reinterpret_cast<void*>(at);
            const float y=nativeRead<float>(record,0xc),h=nativeRead<float>(record,0x18);void* gfx=nativeRead<void*>(record,0);
            for(unsigned j=0;j<hudScaledCount;++j) {
                const auto& m=hudScaled[j];
                if(y==m.y&&h==m.h&&gfx==m.gfx&&nativeRead<float>(record,8)==m.x&&nativeRead<float>(record,0x10)==m.z&&nativeRead<float>(record,0x14)==m.w)
                    {nativeWrite(record,0xc,m.originalY);nativeWrite(record,0x18,m.originalH);break;}
            }
        }
    for(unsigned c=0;c<hudClipCount;++c){hudClips[c].clip[1]=hudClips[c].y;hudClips[c].clip[3]=hudClips[c].h;}
    hudScaledCount=0;hudClipCount=0;
}
unsigned clampLateHud(void* set) {
    hudMovedCount=0;
    // Verified on both images (Ghidra, 2026-11-28): Steam FUN_140341fc0/FUN_140341a60 and Epic
    // FUN_14033d910/FUN_14033d3b0 (GOG ships the Epic executable) have the same record vector, 0xd0
    // record stride and fields, 0x40 template stride, clip pointer, +0x135 2D branch and ortho at +0x188.
    if(!hudBandSet)return 0;
    GLint current[4]{};glGetIntegerv(GL_VIEWPORT,current);
    const int viewport[4]{current[0],current[1],current[2],current[3]};
    HudBand band;if(!hudVisibleBand(hudCrops,viewport,band))return 0;
    if(band.high>=1.f&&band.low<=-1.f)return 0;   // nothing of the HUD target is cropped
    const auto begin=nativeRead<uintptr_t>(set,0xb0),end=nativeRead<uintptr_t>(set,0xb8);
    if(end<=begin||(end-begin)%0xd0)return 0;
    const auto count=static_cast<unsigned>(std::min<uintptr_t>((end-begin)/0xd0,hudClampLimit+1));
    if(count>hudClampLimit){if(hudClampReports<12&&log){++hudClampReports;log("Late HUD crop clamp skipped: set=%p records>%u",set,hudClampLimit);}return 0;}
    const float m0=nativeRead<float>(set,0x188),m3=nativeRead<float>(set,0x194);
    const float m5=nativeRead<float>(set,0x19c),m7=nativeRead<float>(set,0x1a4);
    if(!std::isfinite(m5)||!std::isfinite(m7)||std::fabs(m5)<1e-9f)return 0;
    auto ndc=[&](float y){return m5*y+m7;};
    for(unsigned i=0;i<count;++i) {
        auto* record=reinterpret_cast<void*>(begin+uintptr_t(i)*0xd0);
        HudSpan span{};
        // The native draw dereferences the same gfx, template and clip pointers right after.
        void* gfx=nativeRead<void*>(record,0);
        auto* vertices=gfx?nativeRead<unsigned char*>(gfx,0x20):nullptr;
        if(vertices&&!nativeRead<unsigned char>(record,0x38)) {
            const float x=nativeRead<float>(record,8),w=nativeRead<float>(record,0x14);
            const float y=nativeRead<float>(record,0xc),h=nativeRead<float>(record,0x18);
            float low=std::numeric_limits<float>::infinity(),high=-low,left=low,right=-low;
            for(unsigned k=0;k<4;++k){
                const float u=nativeRead<float>(vertices,k*0x40),v=nativeRead<float>(vertices,k*0x40+4);
                low=std::min(low,v);high=std::max(high,v);left=std::min(left,u);right=std::max(right,u);
            }
            const float a=ndc(low*h+y),b=ndc(high*h+y),c=m0*(left*w+x)+m3,d=m0*(right*w+x)+m3;
            span={std::min(a,b),std::max(a,b),std::isfinite(a)&&std::isfinite(b),std::min(c,d),std::max(c,d)};
            if(auto* clip=nativeRead<const float*>(record,0x28);clip&&clip[2]>0) {
                // A scissored record moves only when its scissor covers the visible band.
                const float c0=ndc(clip[1]),c1=ndc(clip[1]+clip[3]);
                span.movable=span.movable&&std::min(c0,c1)<=band.low+hud_clamp::epsilon&&std::max(c0,c1)>=band.high-hud_clamp::epsilon;
            }
        }
        hudSpans[i]=span;
    }
    const unsigned moved=hudCropShifts(hudSpans,count,band,hudShifts);
    if(!moved||moved>hudMovedLimit)return 0;   // never move part of a group
    float shift=0;
    for(unsigned i=0;i<count;++i) {
        if(hudShifts[i]==0)continue;
        auto* record=reinterpret_cast<void*>(begin+uintptr_t(i)*0xd0);
        const float y=nativeRead<float>(record,0xc),next=y+hudShifts[i]/m5;
        hudMoved[hudMovedCount++]={nativeRead<void*>(record,0),nativeRead<float>(record,8),nativeRead<float>(record,0x10),
                                   nativeRead<float>(record,0x14),nativeRead<float>(record,0x18),next,y};
        nativeWrite(record,0xc,next);shift=hudShifts[i];
    }
    if(hudClampReports<12&&log){++hudClampReports;
        log("Late HUD crop clamp: set=%p records=%u moved=%u band=[%.3f,%.3f] lastShiftNdc=%.3f viewport=%d,%d %dx%d",
            set,count,moved,band.low,band.high,shift,viewport[0],viewport[1],viewport[2],viewport[3]);}
    return moved;
}
void restoreLateHud(void* set) {
    const auto begin=nativeRead<uintptr_t>(set,0xb0),end=nativeRead<uintptr_t>(set,0xb8);
    if(!hudMovedCount||end<=begin||(end-begin)%0xd0||(end-begin)/0xd0>hudClampLimit){hudMovedCount=0;return;}
    for(auto at=begin;at<end;at+=0xd0) {
        auto* record=reinterpret_cast<void*>(at);
        const float y=nativeRead<float>(record,0xc);
        for(unsigned j=0;j<hudMovedCount;++j) {
            const auto& m=hudMoved[j];
            if(y==m.moved&&nativeRead<void*>(record,0)==m.gfx&&nativeRead<float>(record,8)==m.x&&
               nativeRead<float>(record,0x10)==m.z&&nativeRead<float>(record,0x14)==m.w&&nativeRead<float>(record,0x18)==m.h)
                {nativeWrite(record,0xc,m.original);break;}
        }
    }
    hudMovedCount=0;
}
void drawObjects(void* set) {
    if(drawingLate&&set&&!nativeRead<unsigned char>(set,0x135)&&!modOwnedSet(set)) {
        // A stock 2D HUD set in the late eye replay: on a desktop wider than 16:9 its records keep their 16:9
        // letter shape (R88ad), then labels cut by the eye crop move inside it.
        const unsigned scaled=scaleLateHud(set,lateHudUltrawideScale(set));
        const unsigned moved=hudBandSet?clampLateHud(set):0;
        if(scaled||moved||hudBandSet) {
            originalDrawObjects(set);
            if(moved)restoreLateHud(set);
            if(scaled)restoreScaledHud(set);
            return;
        }
    }
    if(drawingLate&&eyeFrustum&&(set==subtitleSet||(set==hintSet&&set)||(set==bagSet&&set)||(set==laserSet&&set)||(set==craftSet&&set)||(set==interactionHintDrawSet&&set))&&nativeRead<unsigned char>(set,0x135)) {
        // 2026-11-10 (headset report: no inventory on the bag; bagrender eye
        // images 1129-1131): the depth-tested bag panel was hidden even 4 cm in
        // front of the flap, so the depth bound in this late pass does not match
        // the eye projection. Like the subtitle and hint surfaces, the bag panel
        // draws without the depth test (it is held in front of the player).
        // SOMA FH: subtitles remain readable over nearby geometry. Scope the
        // bypass to this isolated set's actual batch, after GuiSet::Render
        // enables depth, and restore via the native state cache immediately.
        void* graphics=nativeRead<void*>(set,0x48);
        void* low=nativeRead<void*>(graphics,0x30);
        auto table=nativeRead<uintptr_t*>(low,0);
        using Toggle=void (*)(void*,bool);
        auto depthTest=reinterpret_cast<Toggle>(table[0x2b8/8]);
        const GLboolean depth=glIsEnabled(GL_DEPTH_TEST);
        depthTest(low,false);originalDrawObjects(set);depthTest(low,depth!=GL_FALSE);
        return;
    }
    originalDrawObjects(set);
}
void drawSet(void* set,void* context) {
    const bool hints=set&&set==hintSet&&hintViewport;
    // Batch G5 (supersedes G2's HUD-set lease, 1078 defect #10): only the
    // mod-owned BVR_Bag set is placed on the bag-front panel, while the bag is
    // held with a fresh pose. The game HUD keeps its normal path.
    Matrix bagPose;unsigned bagSide=2;BagPanelFrame bagFrame{};bool bag=false;
    const auto* life=scriptLifecycle();
    if(drawingLate&&eyeFrustum&&set&&set==bagSet&&bagViewport&&life&&life->bag_open&&scriptBagPose(bagPose,bagSide))
        bag=bagPanelFrame(bagPose,bagAspect,bagFrame);
    // R88t (user on 1898: the bag inventory UI flickered; ~1 eye render in 3 drew an empty BVR_Bag): count the bag
    // eye renders and those whose set has no draw records (the set's record vector, begin +0xb0 / end +0xb8; read
    // only, never written), reported once per bag opening when the bag closes.
    {
        // The record bytes per render (min/max) also show whether a render ever carries a doubled draw list.
        static unsigned bagRenders=0,bagEmpty=0;static uintptr_t bagMinBytes=0,bagMaxBytes=0;
        if(set&&set==bagSet&&bag){
            const uintptr_t begin=nativeRead<uintptr_t>(set,0xb0),end=nativeRead<uintptr_t>(set,0xb8);
            const uintptr_t bytes=end>=begin?end-begin:0;
            if(!bagRenders||bytes<bagMinBytes)bagMinBytes=bytes;
            if(bytes>bagMaxBytes)bagMaxBytes=bytes;
            ++bagRenders;
            if(!bytes)++bagEmpty;
        } else if(set&&set==bagSet&&bagRenders&&!(life&&life->bag_open)){
            if(log)log("BunkerVR bag render audit: renders=%u empty=%u minBytes=%llu maxBytes=%llu",bagRenders,bagEmpty,
                       static_cast<unsigned long long>(bagMinBytes),static_cast<unsigned long long>(bagMaxBytes));
            bagRenders=bagEmpty=0;bagMinBytes=bagMaxBytes=0;
        }
    }
    // Never draw the bag set anywhere else (no head-locked 2D fallback).
    if(set&&set==bagSet&&!bag)return;
    // Bag laser beam / crafting ring: world-placed strips, eye pass only.
    if(set&&(set==laserSet||set==craftSet)){
        // R86: the craft set also carries the save-lamp world ring while the
        // bag is closed (scriptWorldRing is only fresh then); the laser and
        // the bag's crafting ring still require the open bag.
        if(!drawingLate||!eyeFrustum||!eyeHeadValid||!life)return;
        if(!life->bag_open&&set!=craftSet)return;
        Matrix placement=identity();float width=0;
        auto norm=[](Vec3 v){const float l=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);return l>1e-6f?Vec3{v.x/l,v.y/l,v.z/l}:Vec3{0,0,0};};
        auto cross3=[](Vec3 a,Vec3 b){return Vec3{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};};
        Vec3 r{},u{},n{},origin{};
        if(set==laserSet&&laserViewport){
            Vec3 from,to;if(!scriptBagLaser(from,to))return;
            to=scriptBagDrawnPoint(to);
            const Vec3 d{to.x-from.x,to.y-from.y,to.z-from.z};width=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
            if(!(width>.01f&&width<3.f))return;
            r=norm(d);const Vec3 c{eyeHeadPosition.x-from.x,eyeHeadPosition.y-from.y,eyeHeadPosition.z-from.z};
            const float along=c.x*r.x+c.y*r.y+c.z*r.z;
            n=norm({c.x-r.x*along,c.y-r.y*along,c.z-r.z*along});u=cross3(n,r);
            const float half=.5f*width*10.f/1000.f; // set virtual 1000x10
            origin={from.x+u.x*half,from.y+u.y*half,from.z+u.z*half};
        } else if(set==craftSet&&craftViewport){
            Vec3 anchor;float progress=0;
            // The bag's crafting ring follows the drawn bag; the R86 world ring
            // (save lamp) is a fixed world point, drawn larger at arm's length.
            Vec3 surface{};bool puddle=false;
            if(scriptBagCraftRing(anchor,progress)){anchor=scriptBagDrawnPoint(anchor);width=.06f;}
            else if(scriptWorldRing(anchor,progress))width=.10f;
            // R86 ground-pour landing preview: the same late set, laid flat in
            // the struck surface (after post effects, so it keeps its orange).
            // Ring and puddle never coexist.
            else if(scriptPourPreview(anchor,surface))puddle=true;
            else return;
            if(puddle){
                n=norm(surface);if(n.x==0&&n.y==0&&n.z==0)return;
                const Vec3 view{anchor.x-eyeHeadPosition.x,anchor.y-eyeHeadPosition.y,anchor.z-eyeHeadPosition.z};
                const float along=view.x*n.x+view.y*n.y+view.z*n.z;
                u=norm({view.x-n.x*along,view.y-n.y*along,view.z-n.z*along});
                if(u.x==0&&u.y==0&&u.z==0){u=norm(cross3(n,{1,0,0}));if(u.x==0&&u.y==0&&u.z==0)return;}
                r=norm(cross3(u,n));
                width=1.f;const float half=.5f*width;
                origin={anchor.x-r.x*half+u.x*half,anchor.y-r.y*half+u.y*half,anchor.z-r.z*half+u.z*half};
                static unsigned pourReports=0;
                if(pourReports<6&&log){++pourReports;log("Pour preview eye draw: anchor=(%.3f,%.3f,%.3f) normal=(%.3f,%.3f,%.3f)",
                    anchor.x,anchor.y,anchor.z,n.x,n.y,n.z);}
            } else {
                n=norm({eyeHeadPosition.x-anchor.x,eyeHeadPosition.y-anchor.y,eyeHeadPosition.z-anchor.z});
                r=norm(cross3({0,1,0},n));if(r.x==0&&r.y==0&&r.z==0)return;u=cross3(n,r);
                const float half=.5f*width;   // the ring's centre stays on the anchor
                origin={anchor.x-r.x*half+u.x*half,anchor.y-r.y*half+u.y*half,anchor.z-r.z*half+u.z*half};
            }
        } else return;
        const float rr[]{r.x,r.y,r.z},uu[]{u.x,u.y,u.z},nn[]{n.x,n.y,n.z},oo[]{origin.x,origin.y,origin.z};
        for(unsigned a=0;a<3;++a){placement.m[a*4]=rr[a];placement.m[a*4+1]=uu[a];placement.m[a*4+2]=nn[a];placement.m[a*4+3]=oo[a];}
        GuiSurfaceLease lease;
        if(lease.acquire(set,placement,width)){
            const GLboolean depth=glIsEnabled(GL_DEPTH_TEST),cull=glIsEnabled(GL_CULL_FACE);
            GLboolean write=GL_FALSE;glGetBooleanv(GL_DEPTH_WRITEMASK,&write);
            originalDrawSet(set,eyeFrustum);
            void* graphics=nativeRead<void*>(set,0x48);void* low=nativeRead<void*>(graphics,0x30);
            auto table=nativeRead<uintptr_t*>(low,0);using Toggle=void (*)(void*,bool);
            reinterpret_cast<Toggle>(table[0x2b8/8])(low,depth!=GL_FALSE);
            reinterpret_cast<Toggle>(table[0x2a0/8])(low,write!=GL_FALSE);
            reinterpret_cast<Toggle>(table[0x2a8/8])(low,cull!=GL_FALSE);
        }
        return;
    }
    if(drawingLate&&eyeFrustum&&(set==subtitleSet||hints||bag)) {
        GuiSurfaceLease lease;
        // The hint surface sits higher than the subtitle band (upper view).
        // Hints: SOMA R94 fixed 1.8 x 1.35 m surface, top-left at (-0.9, +0.75)
        // at the subtitle distance (~21 deg header), decision S-6.
        // R37 U7: the subtitle distance default is now Alyx's 0.75 m; the hint
        // surface keeps its 1.65 m angular geometry at any distance (scale 1
        // exactly at 1.65 m, so its pre-R37 matrices are unchanged there).
        const float hintScale=subtitleDistance/1.65f;
        // Alyx modes: panel width = cc_vr_width fraction of d, anchored by the
        // follow state machine; Snap keeps the pre-R37 1.5 m comfort matrix.
        const bool alyx=!bag&&!hints&&alyxActive();
        // R88ad ultrawide: Snap draws the GameHud-sized surface (desktop aspect) across 1.5 m, so a 21:9 desktop shrank
        // its text to 74%. Wider than 16:9, the surface widens with the aspect; the text keeps its 16:9 angular size.
        float snapWidth=1.5f;
        if(!alyx&&!bag&&!hints){const float vw=nativeRead<float>(set,0xfc),vh=nativeRead<float>(set,0x100);
            if(std::isfinite(vw)&&std::isfinite(vh)&&vh>1.f&&vw/vh>16.f/9.f&&vw/vh<8.f)snapWidth=1.5f*(vw/vh)/(16.f/9.f);}
        const float subtitleWidth=alyx?subtitle_alyx::widthFactor(subtitleWidthMode)*subtitleDistance:snapWidth;
        const Matrix placement=bag?bagPanelLease(bagFrame):hints?hintComfort.matrix(1.8f*hintScale,subtitleDistance,.75f*hintScale):
            alyx?follow.lease(subtitleWidth,subtitle_layout::virtualWidth,subtitle_layout::anchorY):comfort.matrix(snapWidth,subtitleDistance,.9f);
        const bool leased=lease.acquire(set,placement,bag?bagFrame.width:hints?1.8f*hintScale:subtitleWidth);
        if(leased&&!bag&&!hints&&visible) {
            drawnSubtitle.lease=placement;drawnSubtitle.width=subtitleWidth;drawnSubtitle.tick=GetTickCount64();
            drawnSubtitle.state=alyx?follow.state():9;drawnSubtitle.head=eyeHeadPosition;drawnSubtitle.gaze=eyeGaze;
        }
        if(bag){static unsigned bagReports=0;
            if(bagReports<8&&log){++bagReports;log("Bag panel eye draw: leased=%d centre=(%.3f,%.3f,%.3f) normal=(%.3f,%.3f,%.3f) width=%.3f",
                leased,bagFrame.centre.x,bagFrame.centre.y,bagFrame.centre.z,bagFrame.normal.x,bagFrame.normal.y,bagFrame.normal.z,bagFrame.width);}}
        if(leased) {
            const GLboolean depth=glIsEnabled(GL_DEPTH_TEST),cull=glIsEnabled(GL_CULL_FACE);
            GLboolean write=GL_FALSE;glGetBooleanv(GL_DEPTH_WRITEMASK,&write);
            originalDrawSet(set,eyeFrustum);
            // Native 3D GUI leaves depth testing enabled, even for an empty
            // queue. This pass runs after post effects: restore through the
            // engine setters so its state cache agrees with OpenGL before
            // the screen copy and final gamma fullscreen draw.
            void* graphics=nativeRead<void*>(set,0x48);
            void* low=nativeRead<void*>(graphics,0x30);
            auto table=nativeRead<uintptr_t*>(low,0);
            using Toggle=void (*)(void*,bool);
            reinterpret_cast<Toggle>(table[0x2b8/8])(low,depth!=GL_FALSE);
            reinterpret_cast<Toggle>(table[0x2a0/8])(low,write!=GL_FALSE);
            reinterpret_cast<Toggle>(table[0x2a8/8])(low,cull!=GL_FALSE);
            return;
        }
    }
    originalDrawSet(set,context);
}

struct HintWideString {
    union {wchar_t text[8];const wchar_t* external;} storage{};
    uint64_t length=0,capacity=7;
    HintWideString(std::wstring_view row,wchar_t* scratch):length(row.size()) {
        if(length<=7){std::copy(row.begin(),row.end(),storage.text);return;}
        std::copy(row.begin(),row.end(),scratch);
        scratch[length]=0;
        storage.external=scratch;
        capacity=length;
    }
};
static_assert(sizeof(HintWideString)==32);
bool drawInteractionSurface(void* set,const Matrix& placement,float width,float virtualHeight) {
    const float oldHeight=nativeRead<float>(set,0x100);
    nativeWrite(set,0x100,virtualHeight);
    GuiSurfaceLease lease;
    const bool acquired=lease.acquire(set,placement,width);
    if(acquired) {
        const GLboolean depth=glIsEnabled(GL_DEPTH_TEST),cull=glIsEnabled(GL_CULL_FACE);
        GLboolean write=GL_FALSE;
        glGetBooleanv(GL_DEPTH_WRITEMASK,&write);
        interactionHintDrawSet=set;
        originalDrawSet(set,eyeFrustum);
        interactionHintDrawSet=nullptr;
        auto* graphics=nativeRead<void*>(set,0x48);
        auto* low=nativeRead<void*>(graphics,0x30);
        const auto* table=nativeRead<uintptr_t*>(low,0);
        using Toggle=void (*)(void*,bool);
        reinterpret_cast<Toggle>(table[0x2b8/8])(low,depth!=GL_FALSE);
        reinterpret_cast<Toggle>(table[0x2a0/8])(low,write!=GL_FALSE);
        reinterpret_cast<Toggle>(table[0x2a8/8])(low,cull!=GL_FALSE);
    }
    // These sets belong exclusively to this immediate pass. The native
    // cGuiSet queue is a vector of POD draw records (1403442a0). The draw
    // neither owns the HPS resources nor clears the records. Retire only our
    // just-enqueued records, including when the native lease cannot be set.
    nativeWrite(set,0xb8,nativeRead<uintptr_t>(set,0xb0));
    nativeWrite(set,0x100,oldHeight);
    return acquired;
}
void queueHintRect(void* set,float x,float y,float w,float h,const float (&color)[4]) {
    using DrawGfx=void(*)(void*,const float*,const float*,const float*,void*);
    const float position[]{x,y,1.f},extent[]{w,h};
    reinterpret_cast<DrawGfx>(base+bvr::renderRva::drawGraphic)(interactionWhite,position,extent,color,set);
}
bool drawHintText(void* set,const HintFrame& view,std::wstring_view rows,unsigned slot) {
    const float em=(slot<2?.024f:.028f)*1024.f/.30f;
    const float startY=12, pitch=em*1.18f;
    const float size[]{em,em},white[]{1,1,1,view.visual.panel},shadow[]{0,0,0,view.visual.panel*.60f};
    using DrawFont=void(*)(void*,const HintWideString*,void*,const float*,const float*,const float*,int,int);
    const auto draw=reinterpret_cast<DrawFont>(base+bvr::renderRva::drawFont);
    for(unsigned n=0;n<2&&!rows.empty();++n) {
        const auto lineEnd=rows.find(L'\n');
        const auto row=rows.substr(0,lineEnd);
        if(row.size()>64)break;
        wchar_t buffer[65]{};
        const HintWideString text(row,buffer);
        const float y=startY+n*pitch+(n==0&&lineEnd==std::wstring_view::npos?pitch*.55f:0.f);
        for(unsigned i=0;i<8;++i) {
            float dx,dy;subtitle_layout::haloOffset(i,em,dx,dy);
            const float p[]{512.f+dx,y+dy,.7f};
            draw(set,&text,interactionFont,p,size,shadow,2,2);
        }
        const float p[]{512.f,y,1.f};
        draw(set,&text,interactionFont,p,size,white,2,2);
        if(lineEnd==std::wstring_view::npos)break;
        rows.remove_prefix(lineEnd+1);
    }
    if(nativeRead<uintptr_t>(set,0xb8)==nativeRead<uintptr_t>(set,0xb0))return false;
    return drawInteractionSurface(set,view.panel.placement,view.panel.width,256.f);
}
void drawInteractionHints() {
    if(!eyeFrustum||!interactionFont||!interactionWhite||!guiOwner)return;
    auto* gameHud=hud();
    if(!gameHud)return;
    for(unsigned i=0;i<std::size(hintFrames);++i) {
        const auto& picture=hintFrames[i];
        if(!picture.active)continue;
        auto* slot=picture.source;
        if(!slot)inspectionStages[inspection.shotgun?1:0]|=16;
        auto* rule=slot?ih::definition(slot->id):nullptr;
        if(slot&&!rule)continue;
        if(!interactionTextSet)interactionTextSet=namedSet(guiOwner,gameHud,"BVR_IHint");
        if(!interactionLineSet)interactionLineSet=namedSet(guiOwner,gameHud,"BVR_IHintLine");
        if(!interactionTextSet||!interactionLineSet)return;
        for(auto* set:{interactionTextSet,interactionLineSet}) {
            nativeWrite(set,0xfc,1024.f);nativeWrite(set,0x104,0.f);nativeWrite(set,0x108,0.f);
        }
        for(const auto& line:picture.lines) {
            if(!(line.length>0))continue;
            const float height=1024.f*line.height/line.length;
            const float color[]{1.f,240.f/255.f,220.f/255.f,picture.visual.line*.85f};
            queueHintRect(interactionLineSet,0,0,1024,height,color);
            drawInteractionSurface(interactionLineSet,line.placement,line.length,height);
        }
        if(picture.lines[0].length>0&&rule&&rule->dot) {
            ih::Facing facing;
            Vec3 right;
            if(facing.basis(picture.target,eyeHeadPosition,{0,0,1},right)) {
                const auto origin=ih::plus(ih::minus(picture.target,ih::times(right,.005f)),{0,.005f,0});
                const auto matrix=ih::surface(right,{0,1,0},facing.normal,origin);
                const float dot[]{1,215.f/255.f,104.f/255.f,picture.visual.line};
                for(unsigned strip=0;strip<12;++strip) {
                    const float x=(static_cast<float>(strip)+.5f)/6.f-1.f;
                    const float radius=512.f*std::sqrt(1-x*x);
                    queueHintRect(interactionLineSet,strip*1024.f/12.f,512.f-radius,1024.f/12.f,2.f*radius,dot);
                }
                drawInteractionSurface(interactionLineSet,matrix,.010f,1024.f);
            }
        }
        auto rows=rule?ih::message(*rule,slot->mirrored):std::wstring_view(inspection.label);
        wchar_t fallback[96]{};
        static constexpr const wchar_t* names[]={L"",L"stick",L"A",L"B",L"X",L"Y",L"menu",L"D-pad up",
            L"D-pad down",L"D-pad left",L"D-pad right",L"bumper",L"view",L"trigger",L"grip",
            L"trackpad",L"cross",L"circle",L"square",L"triangle"};
        static_assert(std::size(names)==static_cast<unsigned>(HintButton::Count));
        if(slot&&slot->id==ih::Id::HolsterPlace){
            // Both rows name the routed buttons; out of the hip region the
            // pulse stops (engaged) and the prompt says where to go.
            const unsigned save=slot->target.button&255,cancel=slot->target.secondButton&255;
            if(slot->target.untracked)rows=L"Controller not tracked.\nHold it in view";
            else if(slot->target.alternate)rows=L"Lower your hand\nto your hip";
            else if(save&&save<std::size(names)){
                if(cancel&&cancel<std::size(names))
                    std::swprintf(fallback,std::size(fallback),L"Press %ls %ls to save here\n%ls %ls to cancel",
                        (slot->target.button>>8)?L"right":L"left",names[save],
                        (slot->target.secondButton>>8)?L"Right":L"Left",names[cancel]);
                else std::swprintf(fallback,std::size(fallback),L"Press %ls %ls\nto save here",
                        (slot->target.button>>8)?L"right":L"left",names[save]);
                rows=fallback;
            }
        }
        else if(slot&&ih::controllerLesson(slot->id)&&slot->target.mesh.isInvalid()){
            const unsigned part=slot->target.button&255;
            if(!part||part>=std::size(names))continue;
            const wchar_t* action=L"";
            switch(slot->id){
            case ih::Id::JournalButton:action=L"to open your journal";break;
            case ih::Id::ResetButton:action=L"to reset your hands";break;
            case ih::Id::StorageButton:action=L"to open the item box";break;
            case ih::Id::CrouchButton:action=L"to crouch, or crouch down";break;
            case ih::Id::JumpButton:action=L"to jump";break;
            case ih::Id::RunButton:action=L"while moving to sprint";break;
            case ih::Id::RunToggleButton:action=L"to start or stop sprinting";break;
            case ih::Id::CenterButton:action=L"to re-center your view";break;
            default:continue;
            }
            std::swprintf(fallback,std::size(fallback),L"%ls %ls %ls\n%ls",slot->id==ih::Id::ResetButton?L"Hold":L"Press",
                i==0?L"left":L"right",names[part],action);
            rows=fallback;
        }
        if(drawHintText(interactionTextSet,picture,rows,i)){
            if(slot&&ih::movementLesson(slot->id)){
                controllerContext.drawTick=GetTickCount64();controllerContext.drawn=slot->id;
            }
            if(i<2&&slot&&ih::controllerLesson(slot->id)&&slot->parts[0].active&&controllerTracked[i]&&
               slot->target.triangles&&slot->target.triangles->key==slot->target.geometryKey&&
               !slot->target.triangles->positions.empty()&&picture.visual.pulse>0)
                drawnButtons[i]={slot->target.triangles,controllerPose[i],picture.visual.pulse,picture.visual.panel};
            if(slot)slot->lesson.noteDrawn(hintCounts[static_cast<unsigned>(slot->id)],clockSeconds(),interactionHintFrame);
            else if(inspectionDrawEpoch==inspection.epoch)++inspectionDraws[inspection.shotgun?1:0];
        }
    }
}

void copyBack(void* scene,void* viewport) {
    if(scene==eyeScene&&viewport==eyeViewport&&!drawingLate) {
        GLint framebuffer=0,rectangle[4]{};glGetIntegerv(0x8ca6,&framebuffer);glGetIntegerv(GL_VIEWPORT,rectangle);
        void* graphics=nativeRead<void*>(scene,0x30);void* low=nativeRead<void*>(graphics,0x30);
        void* back=nativeRead<void*>(low,0x740);
        if(!back||static_cast<GLuint>(framebuffer)!=nativeRead<GLuint>(back,0x90)) {
            if(lateDraws++<4)log("Late HUD target rejected: bound=%d expected=%u",framebuffer,back?nativeRead<GLuint>(back,0x90):0);
            originalCopyBack(scene,viewport);return;
        }
        drawingLate=true;
        if(beforeHud){auto callback=beforeHud;beforeHud=nullptr;callback(beforeHudContext);}
        // Keep native queues, materials, priorities and blending. This runs on
        // the engine backbuffer after post effects, before its screen copy.
        reinterpret_cast<CopyBack>(base+bvr::renderRva::sceneGui)(scene,viewport);
        drawInteractionHints();
        drawingLate=false;
        lateComplete=true;
        if(lateDraws++<4)log("Late native HUD replay: viewport=%p subtitles=%p visible=%d framebuffer=%d rect=%d,%d %dx%d",viewport,subtitleSet,visible,framebuffer,rectangle[0],rectangle[1],rectangle[2],rectangle[3]);
    }
    originalCopyBack(scene,viewport);
}
}
bool prepareGuiHooks(uintptr_t imageBase,const bool* enabled,LogFunction logger) {
    base=imageBase;diagnostic=enabled;log=logger;
    wchar_t probe[4]{};textProbe=GetEnvironmentVariableW(L"BUNKER_VR_SUBTITLE_PROBE",probe,4)==1&&probe[0]==L'1';
    struct Hook {uintptr_t offset;void* detour;void** original;};
    Hook hooks[]{{bvr::renderRva::drawGuiSet,reinterpret_cast<void*>(drawSet),reinterpret_cast<void**>(&originalDrawSet)},
                 {bvr::renderRva::drawGuiObjects,reinterpret_cast<void*>(drawObjects),reinterpret_cast<void**>(&originalDrawObjects)},
                 {bvr::renderRva::copyBack,reinterpret_cast<void*>(copyBack),reinterpret_cast<void**>(&originalCopyBack)},
                 {bvr::renderRva::drawSubtitles,reinterpret_cast<void*>(subtitles),reinterpret_cast<void**>(&originalSubtitles)},
                 // R37 U7: voice text wrap (FUN_1402ebd70), pass-through unless
                 // the Alyx stereo regime is active.
                 {bvr::renderRva::wrapVoice,reinterpret_cast<void*>(wrapVoice),reinterpret_cast<void**>(&originalWrap)}};
    for(auto& h:hooks) {
        void* target=reinterpret_cast<void*>(base+h.offset);
        if(MH_CreateHook(target,h.detour,h.original)!=MH_OK||MH_QueueEnableHook(target)!=MH_OK)return false;
    }
    return true;
}
void guiPrepareViewport(void* viewport) {
    if(!eligible()||!viewport)return;
    auto set=ensureSet();if(!set)return;
    if(!attachSet(viewport,set))return;
    attachedViewport=viewport;
    hintViewport=hintSet&&attachSet(viewport,hintSet)?viewport:nullptr;
    bagViewport=bagSet&&attachSet(viewport,bagSet)?viewport:nullptr;
    laserViewport=laserSet&&attachSet(viewport,laserSet)?viewport:nullptr;
    craftViewport=craftSet&&attachSet(viewport,craftSet)?viewport:nullptr;
}
float guiBagAspect(){return bagAspect;}

// Engine thread (script OnGui). Ready while the eye viewport owns the bag
// surface; the bag UI script draws into BVR_Bag only then.
bool guiBagPanel(){return eligible()&&bagSet&&bagViewport&&bagViewport==attachedViewport;}
bool guiHintPanel(bool visible) {
    // Engine thread (script OnDraw). Ready only while the eye viewport owns
    // the hint surface; the script otherwise keeps the native 2D draw.
    const bool ready=eligible()&&hintSet&&hintViewport&&hintViewport==attachedViewport;
    if(ready&&visible)hintVisibleTick=GetTickCount64();
    return ready;
}
bool guiBeginEye(void* scene,void* viewport,void* frustum,const Matrix& head,uint64_t epoch,uint64_t frame,
                 const ih::LeaderEye (&hintEyes)[2],unsigned eye) {
    drawnButtons[0]={};drawnButtons[1]={};
    guiEndEye();
    if(!eligible()||!scene||!viewport)return false;
    // Keep late 2D HUD replay available when the spatial anchor is invalid
    // (for example, looking exactly vertically). Failed spatial setup must
    // not turn the stereo mask's suppressed native HUD into missing text.
    eyeScene=scene;eyeViewport=viewport;eyeFrustum=nullptr;
    eyeHeadPosition={head.m[3],head.m[7],head.m[11]};eyeHeadValid=finite(eyeHeadPosition);
    // R37 debug pass 1 (r37g subfollow/subsnap: "Alyx subtitle onset" logged, but no follow state
    // and no drawn panel): why the eye placement does not run (bounded, visible subtitles only).
    {static unsigned eyeReports=0;
     if(log&&visible&&eyeReports<12){++eyeReports;
         float axis[3];for(unsigned c=0;c<3;++c)axis[c]=std::sqrt(head.m[c]*head.m[c]+head.m[4+c]*head.m[4+c]+head.m[8+c]*head.m[8+c]);
         log("Subtitle eye begin: frustum=%d newFrame=%d alyx=%d rigid=%d axes=(%.4f,%.4f,%.4f) head=(%.3f,%.3f,%.3f) distance=%.2f",
             frustum!=nullptr,frame!=lastFrame,alyxActive(),rigidMatrix(head),axis[0],axis[1],axis[2],head.m[3],head.m[7],head.m[11],scriptSubtitleDistance());}}
    if(!frustum)return true;
    updateInteractionHintFrames(epoch,frame,head,hintEyes);
    prepareInteractionHintOverlays(epoch,eye,hintEyes[eye]);
    if(frame!=lastFrame) {
        const bool hintVisible=hintVisibleTick&&GetTickCount64()-hintVisibleTick<250;
        // A newly shown hint re-anchors in front of the view (no content hash).
        hintComfort.update(head,epoch,hintVisible&&!hintWasVisible?++hintGeneration:hintGeneration,hintVisible);
        hintWasVisible=hintVisible;
        if(alyxActive()) {
            // R37 U7: Alyx follow, one pose per rendered frame for both eyes.
            subtitleDistance=scriptSubtitleDistance();
            if(!follow.update(head,clockSeconds(),subtitleDistance,visible,epoch,
                snapTurns.load(std::memory_order_acquire),subtitleFollowMode==SubtitleFollowHeadLocked))return true;
            const unsigned state=follow.state();
            if(state!=lastFollowState&&log&&followReports<40) {
                ++followReports;const auto& p=follow.pose();
                log("Subtitle follow: state %u->%u glides=%u rests=%u snapResets=%u anchor=(%.3f,%.3f,%.3f) head=(%.3f,%.3f,%.3f)",
                    lastFollowState,state,follow.glides(),follow.rests(),follow.snapResets(),p.anchor.x,p.anchor.y,p.anchor.z,head.m[3],head.m[7],head.m[11]);
            }
            lastFollowState=state;
        } else {
            if(!comfort.update(head,epoch,fingerprint,visible))return true;
            subtitleDistance=scriptSubtitleDistance(); // One distance for both eyes.
        }
        eyeGaze={-head.m[2],-head.m[6],-head.m[10]};
        lastFrame=frame;
    }
    eyeFrustum=frustum;
    return true;
}
void guiBeforeHud(void (*callback)(void*),void* context){beforeHud=callback;beforeHudContext=context;}
void guiHudCropBand(const int (&crops)[2][4]){
    if(!drawingLate&&eyeScene){std::memcpy(hudCrops,crops,sizeof(hudCrops));hudBandSet=true;}
}
bool guiEndEye(){hudBandSet=false;hideInteractionHintOverlays();bool complete=lateComplete;beforeHud=nullptr;beforeHudContext=nullptr;eyeScene=eyeViewport=eyeFrustum=nullptr;drawingLate=lateComplete=false;return complete;}
void guiControllerHintPose(unsigned side,const Matrix* worldGrip){
    if(side>1)return;
    controllerTracked[side]=worldGrip&&rigidMatrix(*worldGrip);
    if(controllerTracked[side])controllerPose[side]=*worldGrip;
}
ControllerButtonPicture guiDrawnControllerButton(unsigned side){return side<2?drawnButtons[side]:ControllerButtonPicture{};}
bool guiControllerPrompt(uint64_t epoch,unsigned kind){
    auto* life=scriptLifecycle();
    if(!life||!epoch||epoch!=life->epoch)return false;
    if(controllerContext.epoch!=epoch){controllerContext={};controllerContext.epoch=epoch;}
    controllerContext.movement=kind==1?ih::Id::CrouchButton:kind==2?ih::Id::JumpButton:
        kind==3?ih::Id::RunButton:kind==4?ih::Id::RunToggleButton:ih::Id::Count;
    controllerContext.movementTick=GetTickCount64();
    return kind&&controllerContext.drawn==controllerContext.movement&&
        controllerContext.movementTick-controllerContext.drawTick<120;
}
void guiStorageOpportunity(uint64_t epoch,bool available){
    if(controllerContext.epoch!=epoch){controllerContext={};controllerContext.epoch=epoch;}
    controllerContext.storageTick=available?GetTickCount64():0;
}
unsigned guiControllerOpportunity(uint64_t epoch){
    if(!epoch||epoch!=controllerContext.epoch)return unsigned(ih::Id::Count);
    if(sameMovementPrompt(controllerContext.movement))return unsigned(controllerContext.movement);
    return unsigned(controllerContext.storageTick&&GetTickCount64()-controllerContext.storageTick<180?
        ih::Id::StorageButton:ih::Id::Count);
}
void guiDepart() {
    controllerContext={};
    guiEndEye();hintSet=hintViewport=nullptr;hintComfort.reset();hintVisibleTick=0;hintWasVisible=false;bagSet=bagViewport=nullptr;laserSet=laserViewport=craftSet=craftViewport=nullptr;eyeHeadValid=false;
    subtitleSet=guiOwner=attachedViewport=nullptr;visible=false;fingerprint=lastFrame=0;comfort.reset();
    // R37 U7: no world-space rest pose survives a world change.
    follow.reset();lastFollowState=0;subtitleReports=0;followReports=0;drawnSubtitle=DrawnSubtitle{};
    inspection={};inspectionDrawEpoch=0;inspectionDraws[0]=inspectionDraws[1]=0;
    clearHints();
    interactionTextSet=interactionLineSet=interactionHintDrawSet=interactionFont=interactionWhite=nullptr;
}
// R88s: when each lesson's panel was last seen on screen (guiInteractionHintShown's native-hint cover window).
static uint64_t hintRecentEpoch=0;
static double hintRecentUntil[static_cast<unsigned>(ih::Id::Count)]{};
static void noteHintRecent(uint64_t epoch,ih::Id id,double now){
    if(hintRecentEpoch!=epoch){hintRecentEpoch=epoch;std::fill(std::begin(hintRecentUntil),std::end(hintRecentUntil),0.);}
    hintRecentUntil[static_cast<unsigned>(id)]=now+1.5;
}
bool guiPublishInteractionHint(uint64_t epoch,unsigned slot,ih::Id id,const InteractionHintTarget& target,
    bool available,bool engaged,bool success,bool mirrored,float stepTime,unsigned& displays,unsigned& successes) {
    auto* life=scriptLifecycle();
    auto* rule=ih::definition(id);
    if(!life||!hintEligible()||epoch!=life->epoch||slot>=std::size(hints)||!rule||
       (target.mesh.isInvalid()&&!ih::controllerLesson(id))||!finite(target.local)||
       !std::isfinite(stepTime)||stepTime<=0.f||stepTime>.10f) {
        // R88h (trenchhints 1841b: the trench cues never counted a display or a success): which gate refused.
        // R88i (1843: all 24 lines were spent before the stereo pass started): log when the refusal reason
        // changes, else at most every 2 s, 48 lines in all.
        static unsigned refusals=0,lastReason=~0u;static uint64_t lastLog=0;
        const unsigned reason=(life?1u:0u)|(diagnostic&&*diagnostic?2u:0u)|(life&&bvr_world_ready(life)?4u:0u)|
            (life&&life->pause?8u:0u)|(life&&life->cinematic?16u:0u)|(life&&life->inventory?32u:0u)|
            (life&&epoch==life->epoch?64u:0u)|(!target.mesh.isInvalid()?128u:0u)|(finite(target.local)?256u:0u)|
            (static_cast<unsigned>(id)<<9)|(slot<<16);
        const uint64_t nowLog=GetTickCount64();
        if(log&&refusals<48&&(reason!=lastReason||nowLog-lastLog>=2000)){++refusals;lastReason=reason;lastLog=nowLog;
            log("Interaction hint refused: id=%u slot=%u life=%d diagnostic=%d ready=%d pause=%d cinematic=%d inventory=%d bag=%d epoch=%d mesh=%d local=%d step=%g",
                static_cast<unsigned>(id),slot,life!=nullptr,diagnostic&&*diagnostic,life&&bvr_world_ready(life),life?int(life->pause):-1,
                life?int(life->cinematic):-1,life?int(life->inventory):-1,life?int(life->bag_open):-1,life&&epoch==life->epoch,
                !target.mesh.isInvalid(),finite(target.local),stepTime);}
        return false;
    }
    const double now=clockSeconds();
    haveHints=true;
    auto& counts=hintCounts[static_cast<unsigned>(id)];
    counts.displays=std::max(counts.displays,displays);
    counts.successes=std::max(counts.successes,successes);
    auto& h=hints[slot][static_cast<unsigned>(id)];
    if(h.id==id&&h.epoch==epoch&&h.lesson.sample(now).panel>0)noteHintRecent(epoch,id,now);   // R88s cover window
    if(h.id!=id||h.epoch!=epoch||(h.target.mesh!=target.mesh&&!ih::controllerLesson(id))||
       h.target.button!=target.button||now-h.published>.20) {
        h={};
        h.id=id;h.epoch=epoch;
    } else if(h.step==life->step&&!success) {
        displays=counts.displays;successes=counts.successes;
        return true;
    }
    if(ih::controllerLesson(id)&&h.target.mesh!=target.mesh)h.parts[0]={};
    h.target=target;h.step=life->step;h.published=now;h.mirrored=mirrored;
    h.secondBone[0]=0;
    // R88o: no suppression by a native story hint (the Alyx hint wins; see prepareInteractionHintOverlays).
    h.lesson.update(rule->rules,{available,engaged,false,success},counts,stepTime,now);
    displays=counts.displays;successes=counts.successes;
    return true;
}
void guiClearInteractionHints(uint64_t epoch) {
    auto* life=scriptLifecycle();
    if(life&&life->epoch==epoch)clearHints();
}
bool guiInteractionHintResourcesNeeded() {
    auto* life=scriptLifecycle();
    if(!life||!hintEligible())return false;
    const double now=clockSeconds();
    if(inspectionCurrent(*life,now))return true;
    if(!haveHints)return false;
    for(const auto& lane:hints)for(const auto& hint:lane)
        if(hintSourceCurrent(hint,life,now)&&hint.lesson.sample(now).panel>0)return true;
    return false;
}
void guiAmmoInspection(uint64_t epoch,unsigned side,const EntityIdentity& mesh,bool shotgun,int loaded,int reserve) {
    auto* life=scriptLifecycle();
    if(!life||life->epoch!=epoch||!hintEligible()||side>=2||mesh.isInvalid())return;
    if(loaded<0||reserve<0) {
        if(inspection.mesh==mesh)inspection={};
        return;
    }
    if(inspection.epoch!=epoch||inspection.mesh!=mesh||inspection.side!=side)inspection={};
    inspection.epoch=epoch;inspection.mesh=mesh;inspection.side=side;inspection.shotgun=shotgun;
    inspectionStages[shotgun?1:0]|=1;
    inspection.step=life->step;inspection.published=clockSeconds();
    if(inspection.loaded!=loaded||inspection.reserve!=reserve){
        inspection.loaded=loaded;inspection.reserve=reserve;
        std::swprintf(inspection.label,std::size(inspection.label),L"%d/%d",loaded,reserve);
    }
}
unsigned guiAmmoInspectionDraws(uint64_t epoch,bool shotgun){
    if(inspectionDrawEpoch!=epoch){inspectionDrawEpoch=epoch;inspectionDraws[0]=inspectionDraws[1]=0;inspectionStages[0]=inspectionStages[1]=0;}
    if(log)log("Private inspection display: shotgun=%d stages=%u draws=%u font=%d white=%d",shotgun,
        inspectionStages[shotgun?1:0],inspectionDraws[shotgun?1:0],interactionFont!=nullptr,interactionWhite!=nullptr);
    return inspectionDraws[shotgun?1:0];
}
void guiBorrowInteractionHintResources(void* font,void* white) {
    interactionFont=font;
    interactionWhite=white;
}

// R88o: an interaction hint `id` is on screen in any slot (its panel faded in at all).
bool guiInteractionHintShown(uint64_t epoch,ih::Id id) {
    const auto* life=scriptLifecycle();
    if(!life||epoch!=life->epoch||!hintEligible()||!ih::definition(id)||!haveHints)return false;
    const auto now=clockSeconds();
    // R88s: a lesson that is still offered keeps covering its native hint for 1.5 s after its panel went away
    // (a world lesson re-anchored from the rag to the carried rag fades in again; the native craftable hint
    // started by the same grab must not show in that gap). The window is opened where the panel is seen
    // (here and at every publish), not only when a native hint asks.
    const double until=hintRecentEpoch==epoch?hintRecentUntil[static_cast<unsigned>(id)]:0.;
    for(const auto& lane:hints){
        const auto& hint=lane[static_cast<unsigned>(id)];
        if(hint.id!=id||!hintSourceCurrent(hint,life,now))continue;
        if(hint.lesson.sample(now).panel>0){noteHintRecent(epoch,id,now);return true;}
        if(now<until)return true;
    }
    return false;
}
bool guiInteractionHintPulse(uint64_t epoch,unsigned slot,ih::Id id) {
    const auto* life=scriptLifecycle();
    if(slot>=std::size(hints)||!life||epoch!=life->epoch||!hintEligible()||!ih::definition(id))return false;
    const auto now=clockSeconds();
    auto& hint=hints[slot][static_cast<unsigned>(id)];
    const auto* rule=ih::definition(hint.id);
    return rule&&rule->pulse&&hintSourceCurrent(hint,life,now)&&hint.lesson.sample(now).pulse>0;
}
void guiInteractionHintSecondAnchor(uint64_t epoch,unsigned slot,ih::Id id,const char* bone,size_t size,Vec3 local) {
    const auto* life=scriptLifecycle();
    if(slot>=std::size(hints)||id!=ih::Id::CuttersGrip||!life||life->epoch!=epoch||!bone||!size||!finite(local))return;
    auto& hint=hints[slot][static_cast<unsigned>(id)];
    if(size>=sizeof(hint.secondBone)||!hintSourceCurrent(hint,life,clockSeconds())||hint.step!=life->step)return;
    std::memcpy(hint.secondBone,bone,size);
    hint.secondBone[size]=0;
    hint.secondLocal=local;
}
void guiInteractionHintPartMesh(uint64_t epoch,unsigned slot,ih::Id id,unsigned part,const EntityIdentity& mesh,const char* bone,size_t size,bool skinned) {
    if(!guiInteractionHintPulse(epoch,slot,id)||mesh.isInvalid()||!bone)return;
    auto& state=hints[slot][static_cast<unsigned>(id)];
    if(mesh==state.target.mesh)return;
    auto& parts=state.parts;
    if(part>=std::size(parts)||size>=sizeof(parts[part].bone))return;
    const auto& other=parts[1-part];
    if(other.active&&other.mesh==mesh)return;
    auto& geometry=parts[part];
    geometry={};
    geometry.mesh=mesh;
    std::memcpy(geometry.bone,bone,size);
    geometry.active=true;
    geometry.skinned=skinned;
}

bool guiConfigureSubtitles(unsigned followMode,unsigned width) {
    if(followMode>2||width>2)return false;
    if(followMode!=subtitleFollowMode||width!=subtitleWidthMode){
        subtitleFollowMode=followMode;subtitleWidthMode=width;follow.reset();comfort.reset();lastFollowState=0;
        if(log)log("Subtitle presentation configured: follow=%u width=%u",followMode,width);
    }
    return true;
}
unsigned guiSubtitleFollow(){return subtitleFollowMode;}
unsigned guiSubtitleWidth(){return subtitleWidthMode;}
void guiSubtitleSnapTurn(){snapTurns.fetch_add(1,std::memory_order_acq_rel);}
bool guiSubtitlePanelPose(Vec3* anchor,Vec3* normal,Vec3* right,Vec3* head,Vec3* gaze,Vec3* info,Vec3* stats) {
    const auto& d=drawnSubtitle;
    if(!d.tick||GetTickCount64()-d.tick>250||!(d.width>0))return false;
    const Matrix& m=d.lease;
    const Vec3 r{m.m[0],m.m[4],m.m[8]},u{m.m[1],m.m[5],m.m[9]},n{m.m[2],m.m[6],m.m[10]},o{m.m[3],m.m[7],m.m[11]};
    // The anchor in surface units: (virtualWidth/2, anchorY) in Alyx modes;
    // Snap reports the surface centre line at its top edge.
    const bool alyx=d.state!=9;const float s=d.width/subtitle_layout::virtualWidth,x=.5f*d.width,y=alyx?s*subtitle_layout::anchorY:0.f;
    if(anchor)*anchor={o.x+r.x*x-u.x*y,o.y+r.y*x-u.y*y,o.z+r.z*x-u.z*y};
    if(normal)*normal=n;if(right)*right=r;if(head)*head=d.head;if(gaze)*gaze=d.gaze;
    // em degrees from the drawn font and surface scale at the panel distance.
    float emDegrees=0;
    if(alyx&&alyxFont>0){const float dx=o.x+r.x*x-u.x*y-d.head.x,dy=o.y+r.y*x-u.y*y-d.head.y,dz=o.z+r.z*x-u.z*y-d.head.z;
        const float dist=std::sqrt(dx*dx+dy*dy+dz*dz);if(dist>0)emDegrees=std::atan(alyxFont*s/dist)*57.29578f;}
    const float widthDegrees=subtitleDistance>0?2*std::atan(.5f*d.width/subtitleDistance)*57.29578f:0;
    if(info)*info={static_cast<float>(d.state),emDegrees,widthDegrees};
    if(stats)*stats={static_cast<float>(follow.glides()),static_cast<float>(alyxContentChanges),static_cast<float>(alyxRows)};
    return true;
}
}
