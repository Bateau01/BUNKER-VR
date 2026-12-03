// SPDX-License-Identifier: GPL-3.0-or-later
// Native query fixture. Temporary placement is restored before any solver step;
// this proves attribution/filtering, not a physical reach or collision response.
bool verifyPrivateGunAimSpace(void* world,uint64_t epoch,uint64_t right,uint64_t left,unsigned cycle) {
    const auto* r=bodyLeases.find(right);const auto* l=bodyLeases.find(left);
    if(!privateWorldActive||!r||!l||!r->warmed||!l->warmed)return false;
    const auto rightLease=*r,leftLease=*l;
    HandBodyState rightBefore,leftBefore;
    if(!handJoints[1].snapshot(rightBefore)||!handJoints[0].snapshot(leftBefore))return false;
    HandCollisionPose rightShape,leftShape;
    if(!handCollisionPose(appliedFits[1],appliedLocal[1],rightShape)||!handCollisionPose(appliedFits[0],appliedLocal[0],leftShape))return false;
    const auto rightPoint=multiply(rightBefore.pose,rightShape.palms[0]);
    const auto leftPoint=multiply(leftBefore.pose,leftShape.palms[0]);
    const auto shapesBefore=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
    struct Cleanup {
        void* world;void* query=nullptr;void* obstacle=nullptr;uintptr_t left=0;
        Matrix original{};bool moved=false;
        ~Cleanup(){
            if(obstacle)reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,obstacle);
            if(query)reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,query);
            if(moved)placePrivateShapeBody(reinterpret_cast<void*>(left),original);
        }
    } cleanup{world};
    cleanup.left=leftLease.body;cleanup.original=leftBefore.pose;
    const Vec3 size{.004f,.004f,.004f};const auto unit=identity();
    cleanup.query=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,&unit);
    if(!cleanup.query)return false;
    const auto query=reinterpret_cast<NativeWorldCollision>(imageBase+bvr::retail::world_collision);
    const auto solid=[](void*,void*){return HeldObstacle::Solid;};
    const auto raw=[&](const Matrix& pose){return queryGunAimSpace(query,world,cleanup.query,pose,solid,nullptr);};
    const auto filtered=[&](const Matrix& pose){return queryNativeGunAimSpace(epoch,world,cleanup.query,pose);};
    const bool rightOnly=raw(rightPoint)==GunAimSpace::Blocked&&filtered(rightPoint)==GunAimSpace::Clear;
    const bool leftOnly=raw(leftPoint)==GunAimSpace::Blocked&&filtered(leftPoint)==GunAimSpace::Clear;
    Matrix together=leftBefore.pose;
    together.m[3]+=rightPoint.m[3]-leftPoint.m[3];together.m[7]+=rightPoint.m[7]-leftPoint.m[7];together.m[11]+=rightPoint.m[11]-leftPoint.m[11];
    if(!placePrivateShapeBody(reinterpret_cast<void*>(leftLease.body),together))return false;
    cleanup.moved=true;
    HeldWorldCollector::Table table{nullptr,HeldWorldCollector::collect};HeldWorldCollector hits;hits.table=&table;
    Vec3 push{};const bool bothHit=query(world,&push,cleanup.query,&rightPoint,nullptr,0,0,0,&hits,0,0,1,0xffffffffu,0,0)!=0;
    bool sawLeft=false,sawRight=false;
    for(unsigned i=0;i<hits.count;++i){sawLeft=sawLeft||hits.bodies[i]==reinterpret_cast<void*>(leftLease.body);sawRight=sawRight||hits.bodies[i]==reinterpret_cast<void*>(rightLease.body);}
    const bool both=bothHit&&!hits.invalid&&hits.count==2&&sawLeft&&sawRight&&filtered(rightPoint)==GunAimSpace::Clear;
    auto* obstacleShape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,&rightPoint);
    if(!obstacleShape)return false;
    ProbeName name;cleanup.obstacle=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,obstacleShape,0.f);
    if(!cleanup.obstacle){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,obstacleShape);return false;}
    const bool mixed=filtered(rightPoint)==GunAimSpace::Blocked;
    const bool stale=queryNativeGunAimSpace(epoch+1,world,cleanup.query,rightPoint)==GunAimSpace::Invalid;
    reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,cleanup.obstacle);cleanup.obstacle=nullptr;
    if(!placePrivateShapeBody(reinterpret_cast<void*>(leftLease.body),leftBefore.pose))return false;
    cleanup.moved=false;
    HandBodyState rightAfter,leftAfter;
    if(!handJoints[1].snapshot(rightAfter)||!handJoints[0].snapshot(leftAfter))return false;
    float poseError=0;for(unsigned i=0;i<16;++i)poseError=std::max(poseError,std::max(std::fabs(rightBefore.pose.m[i]-rightAfter.pose.m[i]),std::fabs(leftBefore.pose.m[i]-leftAfter.pose.m[i])));
    const bool preserved=poseError<.000002f&&
        !std::memcmp(&rightBefore.velocity,&rightAfter.velocity,sizeof(Vec3))&&!std::memcmp(&rightBefore.omega,&rightAfter.omega,sizeof(Vec3))&&
        !std::memcmp(&leftBefore.velocity,&leftAfter.velocity,sizeof(Vec3))&&!std::memcmp(&leftBefore.omega,&leftAfter.omega,sizeof(Vec3))&&
        bodyLeases.find(right)&&bodyLeases.find(left)&&bodyLeases.find(right)->revision==rightLease.revision&&bodyLeases.find(left)->revision==leftLease.revision;
    auto* retiredShape=cleanup.query;reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,retiredShape);cleanup.query=nullptr;
    const bool retired=queryNativeGunAimSpace(epoch,world,retiredShape,rightPoint)==GunAimSpace::Invalid;
    const bool balanced=field<uint64_t>(world,0x18)==shapesBefore&&field<uint64_t>(world,0x28)==bodiesBefore;
    const bool passed=rightOnly&&leftOnly&&both&&mixed&&stale&&preserved&&retired&&balanced;
    log("Native private gun aim space: cycle=%u passed=%d right=%d left=%d both=%d worldBlocked=%d stale=%d retired=%d preserved=%d balanced=%d poseError=%g",
        cycle,passed,rightOnly,leftOnly,both,mixed,stale,retired,preserved,balanced,poseError);
    return passed;
}
