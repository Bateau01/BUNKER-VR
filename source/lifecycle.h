#ifndef BUNKER_VR_LIFECYCLE_H
#define BUNKER_VR_LIFECYCLE_H

#include <stdint.h>

/* Engine-thread-owned state. This module never owns or dereferences HPL/Newton
 * objects. The adapter must deliver semantic events, not infer them from a
 * non-null world pointer. Rendering changes are committed after xrEndFrame.
 * Provenance: SOMA S26DD, S26CB/CD, H57.55BI, H57.56BH/BU.
 * script_bridge.cpp supplies native script lifecycle events; stereo readiness
 * remains false until the renderer completes its graphics-owner transition. */
typedef enum {
    BVR_TITLE, BVR_LOADING, BVR_INTRO, BVR_PLAYING, BVR_DEAD, BVR_CREDITS
} BvrPhase;

typedef enum { BVR_FLAT, BVR_STEREO } BvrPresentation;

/* R88 user setting "Cutscene view" (BunkerVR/CutsceneView). Values are the
 * persisted config integers. */
typedef enum {
    BVR_CUTSCENE_PANEL = 0,   /* 2D flatscreen: the native camera on the head panel */
    BVR_CUTSCENE_COMFORT = 1, /* 3D with comfort (default): translation followed, heading held */
    BVR_CUTSCENE_FULL = 2     /* Full 3D: the native camera's full motion, rotation included */
} BvrCutsceneView;

/* How the tracking origin follows the native camera on a stereo frame. */
typedef enum {
    BVR_VIEW_NATIVE_YAW = 0,    /* gameplay and the FullMotionDeath clip: yaw + translation */
    BVR_VIEW_HOLD_HEADING = 1,  /* translation only, heading held (wiring clip, comfort) */
    BVR_VIEW_FULL_MOTION = 2    /* yaw, pitch, roll and translation of the native camera */
} BvrViewMotion;

typedef struct {
    uint64_t epoch;
    uint64_t world;
    uint64_t logical_id;
} BvrObjectId;

typedef struct {
    uint64_t epoch;
    uint64_t world;
    uint64_t ready_step;
    uint64_t step;
    BvrPhase phase;
    BvrPresentation presentation;
    unsigned entered;
    unsigned ready;
    unsigned handoff;
    unsigned pause;
    unsigned cinematic;
    unsigned death_animation;
    unsigned wiring_animation;
    unsigned inventory;
    unsigned inventory_pauses;
    unsigned input_neutral_required;
    unsigned exhausted;
    /* Authored player states that own the body (Ladder, ClimbLedge, Sit; SOMA
     * H104). VR hands are hidden, parked and release what they hold; head
     * tracking, stereo presentation and stick locomotion are NOT suspended. */
    unsigned scene_hands;
    /* Batch G physical bag: the native sketchbook is open but presented on a
     * hand-held bag. Stereo and the hands stay live; inventory permission,
     * pause and world-interaction rules stay native. */
    unsigned bag_open;
    /* R88: the cinematic is an authored player camera state (cutscene,
     * interactive cutscene/camera animation, animation-controlled camera),
     * not credits. Only valid while cinematic; cleared with it. */
    unsigned camera_cinematic;
    /* R88 BvrCutsceneView preference. A setting, not world state: preserved
     * by bvr_depart. */
    unsigned cutscene_view;
    /* R88b (user 2026-11-27, "only the trench opening plays in 2D"): the current
     * authored scene is shown on the panel in 3D with comfort (Full 3D still shows
     * it in stereo). World state: cleared by bvr_depart. */
    unsigned flat_scene;
} BvrLifecycle;

#ifdef __cplusplus
extern "C" {
#endif
void bvr_lifecycle_init(BvrLifecycle *state);
/* Invalidate before native teardown begins. Returns the new generation token;
 * every subsequent event from an adapter must carry that token. */
uint64_t bvr_depart(BvrLifecycle *state, BvrPhase destination);
int bvr_enter(BvrLifecycle *state, uint64_t epoch, uint64_t world);
int bvr_map_ready(BvrLifecycle *state, uint64_t epoch, uint64_t world, uint64_t step);
int bvr_step(BvrLifecycle *state, uint64_t epoch, uint64_t world, uint64_t step);
int bvr_gameplay_handoff(BvrLifecycle *state, uint64_t epoch);
void bvr_pause(BvrLifecycle *state, int active);
void bvr_cinematic(BvrLifecycle *state, int active);
int bvr_scene_allows_stereo(const BvrLifecycle *state);
/* R88: marks the current cinematic as an authored player camera state. Has no
 * effect unless a cinematic is active; bvr_cinematic(state, 0) clears it. */
void bvr_camera_cinematic(BvrLifecycle *state, int active);
/* Rejects values above BVR_CUTSCENE_FULL and keeps the previous setting. */
int bvr_set_cutscene_view(BvrLifecycle *state, unsigned mode);
/* The tracking-origin motion for a stereo frame of the current scene. */
BvrViewMotion bvr_view_motion(const BvrLifecycle *state);
/* R88b: marks the current authored scene as a flat (panel) scene in 3D with comfort. */
void bvr_flat_scene(BvrLifecycle *state, int active);
/* R88b (user decision "snap to the scene"): a stereo authored camera cinematic
 * (not wiring, not a death clip). The renderer turns the room once at its start
 * so the user's current facing becomes the cutscene camera's facing. */
int bvr_cutscene_snap_eligible(const BvrLifecycle *state);
/* A menu (pause/inventory) over gameplay or a stereo cinematic keeps the
 * tracking reference; a panel cinematic re-anchors when gameplay resumes. */
int bvr_menu_retains_origin(const BvrLifecycle *state);
void bvr_inventory(BvrLifecycle *state, int active, int native_pauses);
void bvr_scene_hands(BvrLifecycle *state, int hidden);
/* Physical/visual hand suspension: pause, inventory, cinematic or scene hands. */
int bvr_hands_suspended(const BvrLifecycle *state);
void bvr_bag_open(BvrLifecycle *state, int open);
/* The open inventory replaces stereo with the menu panel unless a bag holds it. */
int bvr_inventory_blocks_stereo(const BvrLifecycle *state);
/* Called only once the previous XR frame has ended. graphics_ready is the
 * result of the native graphics-owner refresh, never an assumed success. */
BvrPresentation bvr_after_end_frame(BvrLifecycle *state, int graphics_ready);
int bvr_world_ready(const BvrLifecycle *state);
int bvr_simulation_enabled(const BvrLifecycle *state);
int bvr_world_interaction_enabled(const BvrLifecycle *state);
void bvr_observe_neutral(BvrLifecycle *state, int fresh_valid_input, int neutral);
BvrObjectId bvr_object_id(const BvrLifecycle *state, uint64_t logical_id);
int bvr_object_current(const BvrLifecycle *state, BvrObjectId object);

#ifdef __cplusplus
}
#endif

#endif
