// SPDX-License-Identifier: GPL-3.0-or-later
// R88l (audit finding 12): the script now passes a box on the gun's bore (muzzle back to the grip plane) instead
// of the native camera box; the scan, pair tests and exclusions below are unchanged apart from held props.
// R18 (1180 headset hang, bunker-vr-90020 stall trace): the VR "can use gun"
// check sent the native aim box (PlayerState aim mpCollideShape at mtxBox)
// through native 140384e90 against the whole world. That function runs
// Newton's narrow phase for every eligible body BEFORE its collector sees the
// body, so classifying the held gun or the hands as "ignore" there could not
// prevent the pair test. Near the hip holster the box met the held shotgun's
// coarse-hull compound, and Newton's convex solver never returned
// (newton+0x83c6c..0x98b9d via the 0x98790 hook; same family as the R16 arc
// probe freeze, native_physics.cpp "R16 (1175 headset freeze ...)").
//
// Same outer eligibility as 140384e90 with this call's arguments (verified in
// the decompile: active +0xdc, not character +0x221, collide +0x2b0, priority
// +0x230 >= 0, mask +0x218 & 0xffffffff), then one native pair test per body
// (as weapon_draw_clearance.inc). Excluded BEFORE pair testing: both hand
// bodies (they were already classified Ignore) and every live gun-assembly
// part (never queried unscoped). Deliberate difference from the flat game: a
// gun lying in the world no longer blocks the aim box. Read-only: no collision
// flags or solver state are changed.
namespace {
bool gunAimExcluded(uint64_t epoch,void* world,const void* body){
    for(unsigned side=0;side<2;++side){
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(lease&&lease->epoch==epoch&&lease->world==reinterpret_cast<uintptr_t>(world)&&
           lease->body==reinterpret_cast<uintptr_t>(body))return true;
    }
    for(const auto& assembly:weaponAssemblies){
        if(assembly.world!=world||!assembly.count)continue;
        for(unsigned j=0;j<assembly.count&&j<9;++j)if(body==assembly.bodies[j].wrapper)return true;
    }
    // R88l (audit finding 12): the query now follows the gun's bore (weapon_trigger_patches.py), so a prop the
    // other hand holds along the barrel (a flashlight under it, a support-held item) is the player's, not world
    // geometry: excluded like the hands (weapon_draw_clearance.inc handOrHandHeldBody).
    return handOrHandHeldBody(epoch,world,body);
}
// The forward declaration (native_physics.cpp) is in this file's anonymous namespace.
GunAimSpace queryNativeGunAimSpace(uint64_t epoch,void* world,void* shape,const Matrix& pose) {
    if(physicsDepth||destructionDepth||!nativeHandWorldReady(epoch,world)||!shape||!rigidMatrix(pose)||
       !worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape))||field<void*>(shape,0x68)!=world||
       !bounds||!scanBodies||!bodyCount||!getBodyMatrix||!bodyData)return GunAimSpace::Invalid;
    void* collision=field<void*>(shape,0x118);if(!collision)return GunAimSpace::Invalid;
    const void* rawWorld=field<void*>(world,0x240);if(!rawWorld)return GunAimSpace::Invalid;
    float matrix[16]{},lo[4]{},hi[4]{};
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)matrix[r*4+c]=pose.m[c*4+r];
    bounds(collision,matrix,lo,hi);
    for(unsigned axis=0;axis<3;++axis){
        if(!std::isfinite(lo[axis])||!std::isfinite(hi[axis])||lo[axis]>hi[axis])return GunAimSpace::Invalid;
        lo[axis]-=.001f;hi[axis]+=.001f;
    }
    const int count=bodyCount(rawWorld);if(count<0)return GunAimSpace::Invalid;
    CurrentBodyScan218 scan(static_cast<unsigned>(count));
    if(scan.incomplete)return GunAimSpace::Invalid;
    scanBodies(rawWorld,lo,hi,CurrentBodyScan218::collect,&scan);
    if(scan.incomplete||bodyCount(rawWorld)!=count)return GunAimSpace::Invalid;
    for(unsigned i=0;i<scan.count;++i){
        const void* raw=scan.bodies[i];void* body=bodyData(raw);
        if(!body||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||
           field<void*>(body,0x128)!=world||field<void*>(body,0x2c0)!=rawWorld||
           field<void*>(body,0x2b8)!=raw)return GunAimSpace::Invalid;
        if(gunAimExcluded(epoch,world,body))continue;
        if(!field<uint8_t>(body,0xdc)||field<uint8_t>(body,0x221)||!field<uint8_t>(body,0x2b0)||
           field<int>(body,0x230)<0||!field<uint32_t>(body,0x218))continue;
        void* other=field<void*>(body,0x130);
        if(!other||field<void*>(other,0x68)!=world)return GunAimSpace::Invalid;
        float native[16]{};getBodyMatrix(raw,native);Matrix otherPose;
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)otherPose.m[r*4+c]=native[c*4+r];
        const auto result=queryNativePair(reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision),
            world,shape,pose,other,otherPose,true);
        if(result==ShapeQuery::Invalid)return GunAimSpace::Invalid;
        if(result!=ShapeQuery::Clear)return GunAimSpace::Blocked;
    }
    return GunAimSpace::Clear;
}
}
