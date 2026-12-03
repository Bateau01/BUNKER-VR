#include "lifecycle.h"
#include <string.h>

void bvr_lifecycle_init(BvrLifecycle *s) {
    memset(s, 0, sizeof(*s));
    s->epoch = 1;
    s->phase = BVR_TITLE;
    s->presentation = BVR_FLAT;
    s->input_neutral_required = 1;
    s->cutscene_view = BVR_CUTSCENE_COMFORT;
}

uint64_t bvr_depart(BvrLifecycle *s, BvrPhase destination) {
    uint64_t next = s->epoch;
    unsigned exhausted = s->exhausted || next == UINT64_MAX;
    if (!exhausted) ++next;
    /* No destructor, body query, joint release or collision restoration here.
     * Save replacement invalidates identities even if an allocator reuses the
     * same world address and the same entity names in the loaded save. */
    BvrPresentation previous = s->presentation;
    unsigned cutscene_view = s->cutscene_view;
    memset(s, 0, sizeof(*s));
    s->epoch = next;
    s->exhausted = exhausted;
    s->phase = destination == BVR_PLAYING ? BVR_LOADING : destination;
    s->presentation = previous;
    s->cutscene_view = cutscene_view;
    s->input_neutral_required = 1;
    return s->epoch;
}

static int matching(const BvrLifecycle *s, uint64_t epoch, uint64_t world) {
    return !s->exhausted && s->entered && s->epoch == epoch &&
           world != 0 && s->world == world;
}

int bvr_enter(BvrLifecycle *s, uint64_t epoch, uint64_t world) {
    if (s->exhausted || s->epoch != epoch || !world ||
        (s->phase != BVR_LOADING && s->phase != BVR_INTRO)) return 0;
    if (s->entered) return s->world == world;
    s->world = world;
    s->entered = 1;
    return 1;
}

int bvr_map_ready(BvrLifecycle *s, uint64_t epoch, uint64_t world, uint64_t step) {
    if (!matching(s, epoch, world)) return 0;
    if (s->ready) return step >= s->ready_step;
    s->ready = 1;
    s->ready_step = step;
    s->step = step;
    return 1;
}

int bvr_step(BvrLifecycle *s, uint64_t epoch, uint64_t world, uint64_t step) {
    if (!matching(s, epoch, world) || !s->ready || step < s->step) return 0;
    s->step = step;
    return 1;
}

int bvr_gameplay_handoff(BvrLifecycle *s, uint64_t epoch) {
    if (s->exhausted || s->epoch != epoch ||
        (s->phase != BVR_LOADING && s->phase != BVR_INTRO)) return 0;
    s->handoff = 1;
    return 1;
}

int bvr_world_ready(const BvrLifecycle *s) {
    return !s->exhausted && s->entered && s->ready && s->handoff &&
           s->world && s->step >= s->ready_step && s->step - s->ready_step >= 3;
}

void bvr_pause(BvrLifecycle *s, int active) {
    unsigned next = active != 0;
    if (s->pause != next) s->input_neutral_required = 1;
    s->pause = next;
}

void bvr_inventory(BvrLifecycle *s, int active, int native_pauses) {
    unsigned next = active != 0;
    if (s->inventory != next) s->input_neutral_required = 1;
    s->inventory = next;
    s->inventory_pauses = next && native_pauses;
}

void bvr_cinematic(BvrLifecycle *s, int active) {
    unsigned next = active != 0;
    if (s->cinematic != next) s->input_neutral_required = 1;
    if (s->cinematic && !next) s->wiring_animation = 0;
    if (!next) s->camera_cinematic = 0;
    s->cinematic = next;
}

void bvr_camera_cinematic(BvrLifecycle *s, int active) {
    s->camera_cinematic = active != 0 && s->cinematic;
}

int bvr_set_cutscene_view(BvrLifecycle *s, unsigned mode) {
    if (mode > BVR_CUTSCENE_FULL) return 0;
    s->cutscene_view = mode;
    return 1;
}

BvrViewMotion bvr_view_motion(const BvrLifecycle *s) {
    const int full = s->cutscene_view == BVR_CUTSCENE_FULL;
    /* FullMotionDeath keeps its yaw-following clip; Full 3D adds the tilt so a
     * kill cinematic does not lose pitch/roll when the death clip begins. */
    if (s->death_animation) return full ? BVR_VIEW_FULL_MOTION : BVR_VIEW_NATIVE_YAW;
    /* Physical-interaction clips (dynamite wiring, knock-back) stay in 3D with
     * comfort even when story cutscenes use the panel. */
    if (s->wiring_animation) return full ? BVR_VIEW_FULL_MOTION : BVR_VIEW_HOLD_HEADING;
    if (s->cinematic && s->camera_cinematic) {
        if (full) return BVR_VIEW_FULL_MOTION;
        if (s->cutscene_view == BVR_CUTSCENE_COMFORT) return BVR_VIEW_HOLD_HEADING;
    }
    return BVR_VIEW_NATIVE_YAW;
}

void bvr_flat_scene(BvrLifecycle *s, int active) {
    s->flat_scene = active != 0;
}

int bvr_cutscene_snap_eligible(const BvrLifecycle *s) {
    return s->cinematic && s->camera_cinematic && !s->death_animation && !s->wiring_animation &&
           s->cutscene_view != BVR_CUTSCENE_PANEL && bvr_scene_allows_stereo(s);
}

int bvr_menu_retains_origin(const BvrLifecycle *s) {
    return bvr_world_ready(s) && (s->pause || s->inventory) &&
           (!s->cinematic || bvr_scene_allows_stereo(s));
}

void bvr_scene_hands(BvrLifecycle *s, int hidden) {
    /* No input-neutral requirement: the stick must keep driving the ladder. */
    s->scene_hands = hidden != 0;
}

int bvr_hands_suspended(const BvrLifecycle *s) {
    return s->pause || (s->inventory && !s->bag_open) || s->cinematic || s->scene_hands;
}

void bvr_bag_open(BvrLifecycle *s, int open) {
    s->bag_open = open != 0;
}

int bvr_inventory_blocks_stereo(const BvrLifecycle *s) {
    return s->inventory && !s->bag_open;
}

int bvr_scene_allows_stereo(const BvrLifecycle *s) {
    return !s->cinematic || s->death_animation || s->wiring_animation ||
           (s->camera_cinematic && s->cutscene_view != BVR_CUTSCENE_PANEL &&
            !(s->flat_scene && s->cutscene_view == BVR_CUTSCENE_COMFORT));
}

BvrPresentation bvr_after_end_frame(BvrLifecycle *s, int graphics_ready) {
    BvrPresentation desired = BVR_FLAT;
    if ((s->phase == BVR_LOADING || s->phase == BVR_INTRO || s->phase == BVR_PLAYING) &&
        bvr_world_ready(s) && !s->pause && bvr_scene_allows_stereo(s) && graphics_ready) {
        desired = BVR_STEREO;
        s->phase = BVR_PLAYING;
    }
    if (desired != s->presentation) s->input_neutral_required = 1;
    s->presentation = desired;
    return desired;
}

int bvr_simulation_enabled(const BvrLifecycle *s) {
    /* This is permission for mod updates, not authority to pause the native
     * game. Bunker controls difficulty-specific inventory pause behavior. */
    return s->phase == BVR_PLAYING && bvr_world_ready(s) && !s->pause && !s->cinematic &&
           !(s->inventory && s->inventory_pauses) && s->presentation == BVR_STEREO;
}

int bvr_world_interaction_enabled(const BvrLifecycle *s) {
    return bvr_simulation_enabled(s) && !s->inventory && !s->input_neutral_required;
}

void bvr_observe_neutral(BvrLifecycle *s, int valid, int neutral) {
    if (!valid) {
        s->input_neutral_required = 1;
    } else if (neutral && bvr_simulation_enabled(s) && !s->inventory) {
        s->input_neutral_required = 0;
    }
}

BvrObjectId bvr_object_id(const BvrLifecycle *s, uint64_t logical_id) {
    BvrObjectId out = {0, 0, 0};
    if (bvr_world_ready(s) && logical_id) {
        out.epoch = s->epoch;
        out.world = s->world;
        out.logical_id = logical_id;
    }
    return out;
}

int bvr_object_current(const BvrLifecycle *s, BvrObjectId object) {
    return object.logical_id && matching(s, object.epoch, object.world) && bvr_world_ready(s);
}
