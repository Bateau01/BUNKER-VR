// SPDX-License-Identifier: GPL-3.0-or-later
// Passive, value-only intent. Native permission/owner publication is separate
// from physical articulation, pressure and the existing close action.
namespace {
struct CylinderPalmIntent181 {
    uint64_t epoch=0,world=0,stamp=0;DWORD thread=0;EntityIdentity gun{};
    Vec3 centre{};bool open=false;unsigned side=2;
} cylinderPalmIntent181;
void clearCylinderPalm181(){cylinderPalmIntent181={};}
void publishCylinderPalm181(uint64_t epoch,const EntityIdentity& gun,const Matrix& parent,const Matrix& frame,bool active){
    const auto clearMatching=[&](){if(cylinderPalmIntent181.epoch==epoch&&cylinderPalmIntent181.gun==gun)clearCylinderPalm181();};
    if(!nativePhysicalToolsEnabled()||!active){clearMatching();return;}
    const unsigned holdingSide=scriptGunPhysicalHand(epoch,0);
    if(holdingSide>1){clearMatching();return;}
    const unsigned side=1-holdingSide;
    const auto* h=bodyLeases.find(bodyLeases.at(side));const auto* state=scriptLifecycle();Matrix closed;
    unsigned kind=2;EntityIdentity owner;
    if(physicsDepth||destructionDepth||!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||
       !h||h->epoch!=epoch||!nativeHandWorldReady(epoch,reinterpret_cast<void*>(h->world))||
       !scriptGunDisplayOwner(epoch,kind,owner)||kind!=0||owner!=gun||!rigidMatrix(frame)||!revolverClosedFrame168(parent,closed)){
        clearMatching();return;
    }
    const auto gap=subtract(heldPosition(frame),heldPosition(closed));
    cylinderPalmIntent181={epoch,h->world,GetTickCount64(),GetCurrentThreadId(),gun,heldPosition(frame),dot(gap,gap)>.008f*.008f,side};
}
}
bool nativeCylinderPalmRequested181(uint64_t epoch,uint64_t ticket,bool active){
    if(!nativePhysicalToolsEnabled()||!ticket||physicsDepth||destructionDepth||grabIntent.busy())return false;
    const auto& intent=cylinderPalmIntent181;const auto* state=scriptLifecycle();const auto* h=bodyLeases.find(ticket);const auto now=GetTickCount64();
    const unsigned side=intent.side;
    if(side>1||scriptGunPhysicalHand(epoch,0)!=1-side)return false;
    unsigned kind=2;EntityIdentity owner;
    if(!state||state->epoch!=epoch||!bvr_world_interaction_enabled(state)||!intent.open||intent.epoch!=epoch||
       intent.thread!=GetCurrentThreadId()||now<intent.stamp||now-intent.stamp>100||!h||!h->warmed||
       bodyLeases.at(side)!=ticket||h->epoch!=epoch||h->world!=intent.world||gameplayHolds[side].body||heldGrips.at(side)||
       !handRequests[side].tracked||handRequests[side].retainedSafe||!targetTicks[side]||now<targetTicks[side]||now-targetTicks[side]>100||
       !scriptGunDisplayOwner(epoch,kind,owner)||kind!=0||owner!=intent.gun||
       !nativeHandWorldReady(epoch,reinterpret_cast<void*>(h->world)))return false;
    HandBodyState actual;if(!handJoints[side].snapshot(actual)||!rigidMatrix(actual.pose))return false;
    const auto fit=appliedFits[side];if(fit>=4||fit%2!=side)return false;Vec3 palm{};
    for(const auto& part:metricHandFits[fit].palms){palm.x+=part.matrix.m[3]*.2f;palm.y+=part.matrix.m[7]*.2f;palm.z+=part.matrix.m[11]*.2f;}
    const auto gap=subtract(transform(actual.pose,palm),intent.centre);const float radius=active?.22f:.18f;
    return finite(gap)&&dot(gap,gap)<=radius*radius;
}
HandPoseCommit rebuildNativeCylinderPalm181(uint64_t& ticket,unsigned fit,const Matrix (&local)[19]){
    const unsigned side=fit%2;
    const auto* h=bodyLeases.find(ticket);const auto* state=scriptLifecycle();
    InputIntervalScope143 trace187(state?state->epoch:0,InputInterval143::PalmMorph187,ticket);
    if(fit>=4||physicsDepth||destructionDepth||grabIntent.busy()||!h||!h->warmed||bodyLeases.at(side)!=ticket||
       !state||state->epoch!=h->epoch||!bvr_world_interaction_enabled(state)||gameplayHolds[side].body||heldGrips.at(side)||
       appliedFits[side]!=fit||handModes[side]!=HandServoMode::Free||contactClearSteps[side]<8||handJoints[side].hasContact()||
       !targetTicks[side]||GetTickCount64()-targetTicks[side]>100||handAsleep[side])return HandPoseCommit::Deferred;
    HandBodyState actual;if(!handJoints[side].snapshot(actual)||!rigidMatrix(actual.pose))return HandPoseCommit::Deferred;
    MechanismHandSweep136 sweep;MechanismHandEnvelope160 envelope;
    if(!sweep.initialize(fit,appliedLocal[side],local)||!envelope.initialize(fit,sweep))return HandPoseCommit::Deferred;
    void* world=reinterpret_cast<void*>(h->world);const auto dimensions=envelope.dimensions();const auto offset=envelope.offset();
    auto* shape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&offset);if(!shape)return HandPoseCommit::Deferred;
    // The entire morph enclosure is query-only: no force, pair exclusion or
    // phantom physical barrier is introduced. A zero-depth Hit still rejects.
    privatePalmQuery700=true;
    const auto result=queryNativeHandShape(h->epoch,world,shape,actual.pose,side);
    privatePalmQuery700=false;
    reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);
    if(privatePhysicalRoundSourceFrame()){
        static unsigned acceptedReports=0,blockedReports=0;
        auto& reports=result==ShapeQuery::Clear?acceptedReports:blockedReports;
        if(reports++<(result==ShapeQuery::Clear?16u:32u))log("Native cylinder palm morph181: hand=%llu step=%llu intervals=%u result=%u",
            static_cast<unsigned long long>(ticket),static_cast<unsigned long long>(handPhysicsSteps[side]),sweep.steps(),static_cast<unsigned>(result));
    }
    return result==ShapeQuery::Clear?rebuildNativeHandPose(ticket,fit,local):HandPoseCommit::Deferred;
}
