// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "xr_runtime.h"
#include "vr_math.h"
#include "entity_identity.h"
#include "interaction_hints.h"
#include "controller_button_mesh.h"
namespace bvr {
bool prepareGuiHooks(uintptr_t imageBase,const bool* diagnostic,LogFunction logger);
void guiPrepareViewport(void* viewport);
void guiControllerHintPose(unsigned side,const Matrix* worldGrip);
ControllerButtonPicture guiDrawnControllerButton(unsigned side);
bool guiControllerPrompt(uint64_t epoch,unsigned kind);
unsigned guiControllerOpportunity(uint64_t epoch);
void guiStorageOpportunity(uint64_t epoch,bool available);
bool guiBeginEye(void* scene,void* viewport,void* frustum,const Matrix& head,uint64_t epoch,uint64_t frame,
                 const interaction_hint::LeaderEye (&hintEyes)[2],unsigned eye);
bool guiEndEye();
// After a successful guiBeginEye: both eyes' crop rectangles (EyeGeometry::crop in the render
// target), so late-replayed 2D HUD records cut by the crop move into the band visible in both
// eyes (eye_geometry.h hudCropShifts). Cleared by guiEndEye.
void guiHudCropBand(const int (&crops)[2][4]);
void guiBeforeHud(void (*callback)(void*),void* context);
void guiDepart();
// Hint surface readiness for the script draw; visible marks a drawn hint.
bool guiHintPanel(bool visible);

struct InteractionHintTarget {
    unsigned button=0;
    // Holster placement only: the routed cancel button, and the "lower your
    // hand" state (the hand is outside the saveable hip region).
    unsigned secondButton=0;
    bool alternate=false;
    // R87: the hip hand has no usable pose (alternate is then also set).
    bool untracked=false;
    const ButtonTriangles* triangles=nullptr;
    uint64_t geometryKey=0;
    EntityIdentity mesh{};
    char bone[32]{};
    Vec3 local{};
};
bool guiPublishInteractionHint(uint64_t epoch,unsigned slot,interaction_hint::Id id,const InteractionHintTarget& target,
    bool eligible,bool engaged,bool success,bool mirrored,float stepTime,unsigned& displays,unsigned& successes);
void guiClearInteractionHints(uint64_t epoch);
void guiAmmoInspection(uint64_t epoch,unsigned side,const EntityIdentity& mesh,bool shotgun,int loaded,int reserve);
unsigned guiAmmoInspectionDraws(uint64_t epoch,bool shotgun);
bool guiInteractionHintResourcesNeeded();
void guiBorrowInteractionHintResources(void* font,void* white);
bool guiInteractionHintPulse(uint64_t epoch,unsigned slot,interaction_hint::Id id);
bool guiInteractionHintShown(uint64_t epoch,interaction_hint::Id id);
void guiInteractionHintSecondAnchor(uint64_t epoch,unsigned slot,interaction_hint::Id id,const char* bone,size_t size,Vec3 local);
void guiInteractionHintPartMesh(uint64_t epoch,unsigned slot,interaction_hint::Id id,unsigned part,const EntityIdentity& mesh,const char* bone,size_t size,bool skinned);
bool guiBagPanel();
// Batch G2: HUD aspect last used for the bag-front panel (pointer mapping).
float guiBagAspect();
// R37 row 21 (U7): VR subtitle presentation settings. follow: 0 Alyx lazy
// follow (default), 1 Snap (the pre-R37 SOMA behaviour, unchanged), 2
// Head-locked. width: 0 Narrow, 1 Medium (default), 2 Wide (Alyx cc_vr_width).
// Engine thread (script). Rejects out-of-range values without a change.
bool guiConfigureSubtitles(unsigned follow,unsigned width);
unsigned guiSubtitleFollow();
unsigned guiSubtitleWidth();
// A dispatched snap turn: the Alyx panel resets to the new view (Alyx
// player_quick_turned). Any thread.
void guiSubtitleSnapTurn();
// The subtitle panel as last drawn in the eye pass (from the leased matrix):
// anchor (first-row centre), surface normal (toward the viewer), right axis,
// head position and gaze of that frame, and info = (state, em degrees,
// panel width degrees); state 0 Reset, 1 Attached, 2 Rest, 3 Glide, 9 Snap;
// stats = (glides so far, subtitle text changes so far, rows drawn).
// False when no subtitle panel was drawn in the last 250 ms.
bool guiSubtitlePanelPose(Vec3* anchor,Vec3* normal,Vec3* right,Vec3* head,Vec3* gaze,Vec3* info,Vec3* stats);
}
