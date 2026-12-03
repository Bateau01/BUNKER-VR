// Explicit private-world diagnostic only. No player item or pose publication.
bool verifyPrivateGunIndexTree(void* world,unsigned cycle) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_GUN_INDEX_SWEEP_PROBE",flag,4)!=1||flag[0]!=L'1')return true;
    if(!privateWorldActive||physicsDepth||destructionDepth||!world)return false;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto create=procedure<void* (*)(const void*,int)>(module,"NewtonCreateTreeCollision");
    const auto begin=procedure<void (*)(const void*)>(module,"NewtonTreeCollisionBeginBuild");
    const auto add=procedure<void (*)(const void*,int,const float*,int,int)>(module,"NewtonTreeCollisionAddFace");
    const auto end=procedure<void (*)(const void*,int)>(module,"NewtonTreeCollisionEndBuild");
    const auto release=procedure<void (*)(const void*,const void*)>(module,"NewtonReleaseCollision");
    const auto faces=procedure<NewtonTreeFaces>(module,"NewtonTreeCollisionGetVertexListIndexListInAABB");
    if(!create||!begin||!add||!end||!release||!faces)return false;
    auto* rawWorld=field<void*>(world,0x240);
    auto* tree=create(rawWorld,0);if(!tree)return false;
    const float first[]{0,-.1f,-.1f,0,.1f,-.1f,0,0,.1f};
    const float remote[]{2,-.1f,-.1f,2,.1f,-.1f,2,0,.1f};
    const float quad[]{-.1f,-.1f,.5f,.1f,-.1f,.5f,.1f,.1f,.5f,-.1f,.1f,.5f};
    begin(tree);add(tree,3,first,12,101);add(tree,3,remote,12,202);add(tree,4,quad,12,303);end(tree,1);
    NativeTreeTriangles<> snapshot,empty;NativeTreeTriangles<1> limited;
    const bool captured=snapshot.read(faces,tree,{-1,-1,-1},{3,1,1})&&snapshot.count==4;
    const bool emptyRead=empty.read(faces,tree,{3,3,3},{4,4,4})&&empty.count==0;
    const bool saturated=!limited.read(faces,tree,{-1,-1,-1},{3,1,1})&&!limited.complete;
    unsigned attributes[3]{};
    if(captured)for(unsigned i=0;i<snapshot.count;++i){
        const auto id=snapshot.triangles[i].attribute;
        if(id==101)++attributes[0];else if(id==202)++attributes[1];else if(id==303)++attributes[2];
    }
    release(rawWorld,tree);tree=nullptr;
    bool passed=captured&&emptyRead&&saturated&&attributes[0]==1&&attributes[1]==1&&attributes[2]==2;
    unsigned boundaries=0;
    Matrix root;if(!poseMatrix({.2f,.1f,.3f,.9f},{.37f,-.21f,.49f},root))return false;
    for(float distance:{.01f,.02f,.021f,.023f,.1f}) {
        auto local=identity();local.m[3]=distance;
        const auto recovered=multiply(inverseRigid(root),multiply(root,local));
        const auto result=snapshot.capsule(recovered,.01f,.0360937f);
        // Tree face has zero thickness; unlike the separate 2mm box fixture,
        // it touches at the capsule's .02m axial extent, not at .021m.
        const bool accepted=result==(distance<=.02f?ShapeQuery::Hit:ShapeQuery::Clear);
        boundaries+=accepted;passed=passed&&accepted&&empty.capsule(recovered,.01f,.0360937f)==ShapeQuery::Clear;
        log("Native private gun index tree boundary: cycle=%u distance=%g result=%u passed=%d",cycle,distance,unsigned(result),accepted);
    }
    passed=passed&&boundaries==5;
    log("Native private gun index tree: cycle=%u triangles=%u boundaries=%u saturationRejected=%d snapshotAfterRelease=1 empty=%d passed=%d",cycle,snapshot.count,boundaries,saturated,emptyRead,passed);
    return passed;
}
bool verifyPrivateGunIndexSweep(void* world,unsigned cycle) {
    wchar_t flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_GUN_INDEX_SWEEP_PROBE",flag,4)!=1||flag[0]!=L'1')return true;
    if(!privateWorldActive||physicsDepth||destructionDepth||!world)return false;
    const auto* lifecycle=scriptLifecycle();
    if(!lifecycle||!beginNativePlayerBodies(lifecycle->epoch,world,0)||!endNativePlayerBodies(lifecycle->epoch))return false;
    const unsigned kind=cycle%2,fit=(cycle/2)%2*2+1;
    const auto before=field<uint64_t>(world,0x18);
    Matrix idle[19],pressed[19];
    if(!gunIndexPose(kind,false,idle)||!gunIndexPose(kind,true,pressed))return false;
    const auto create=reinterpret_cast<CreateCapsule>(imageBase+bvr::retail::physics_create_capsule);
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    const auto query=reinterpret_cast<NativeShapeCollision>(imageBase+bvr::retail::physics_check_shape_collision);
    const auto closest=procedure<NewtonClosestPoint>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionClosestPoint");
    if(!closest)return false;
    const Matrix unit=identity();Matrix root;
    if(!poseMatrix({0,std::sin(.31f),0,std::cos(.31f)},{.37f,-.21f,.49f},root))return false;
    const Vec3 size{.002f,.002f,.002f};
    auto* obstacle=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,&unit);
    if(!obstacle)return false;
    bool passed=true;unsigned found=0,blocked=0,clear=0,queries=0,boundaries=0,worldCases=0;
    auto* boundaryShape=create(world,.01f,.0360937f,&unit);
    if(!boundaryShape){destroy(world,obstacle);return false;}
    for(float distance:{.01f,.02f,.021f,.023f,.1f}) {
        Matrix offset=unit;offset.m[3]=distance;
        const auto result=nativeConvexSeparation(closest,support,field<void*>(world,0x240),field<void*>(boundaryShape,0x118),root,field<void*>(obstacle,0x118),multiply(root,offset));
        const bool accepted=result==(distance<=.021f?ShapeQuery::Hit:ShapeQuery::Clear);
        boundaries+=accepted;passed=passed&&accepted;
        log("Native private gun index boundary: cycle=%u distance=%g result=%u passed=%d",cycle,distance,unsigned(result),accepted);
    }
    destroy(world,boundaryShape);
    for(bool reverse:{false,true}) {
        GunIndexSweep sweep;
        if(!sweep.initialize(fit,reverse?pressed:idle,reverse?idle:pressed)){passed=false;break;}
        Matrix local[19];HandCollisionPose oldPose,newPose;
        if(!sweep.sample(0,local,oldPose)||!sweep.sample(1,local,newPose)){passed=false;break;}
        bool witnessed=false;
        for(unsigned joint=0;joint<19&&!witnessed;++joint)if(handJointDefinitions[1][joint].finger==1) {
            const auto& link=metricHandFits[fit].fingers[joint];
            auto* exact=createFittedCapsule229(world,link.radius,link.height,&unit);
            if(!exact){passed=false;break;}
            for(float fraction:{.25f,.5f,.75f}) {
                HandCollisionPose midway;
                if(!sweep.sample(fraction,local,midway)){passed=false;break;}
                const auto& frame=midway.fingers[joint];
                const float half=std::max(link.height*.5f-link.radius,0.f);
                for(int sign:{-1,1})for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)for(int dz=-1;dz<=1;++dz) {
                    if(witnessed||(!dx&&!dy&&!dz))continue;
                    Vec3 normal{float(dx),float(dy),float(dz)};if(!bvr::unit(normal))continue;
                    Vec3 point{sign*half+normal.x*(link.radius-.0002f),normal.y*(link.radius-.0002f),normal.z*(link.radius-.0002f)};
                    const auto worldPoint=transform(multiply(root,frame),point);
                    Matrix target=unit;target.m[3]=worldPoint.x;target.m[7]=worldPoint.y;target.m[11]=worldPoint.z;
                    const auto old=fittedConvexSeparation229(closest,support,world,exact,multiply(root,oldPose.fingers[joint]),field<void*>(obstacle,0x118),target);
                    const auto last=fittedConvexSeparation229(closest,support,world,exact,multiply(root,newPose.fingers[joint]),field<void*>(obstacle,0x118),target);
                    const auto middle=fittedConvexSeparation229(closest,support,world,exact,multiply(root,frame),field<void*>(obstacle,0x118),target);queries+=3;
                    if(old==ShapeQuery::Invalid||last==ShapeQuery::Invalid||middle==ShapeQuery::Invalid){passed=false;continue;}
                    if(old!=ShapeQuery::Clear||last!=ShapeQuery::Clear||middle!=ShapeQuery::Hit)continue;
                    ++found;bool sweptHit=false,farClear=true;
                    const auto beforeWorld=field<uint64_t>(world,0x18);
                    GunIndexWorldStats stats;
                    const auto worldClear=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed,&stats);
                    auto* contactShape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,&target);
                    if(!contactShape){passed=false;continue;}
                    ProbeName name;
                    auto* contactBody=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,contactShape,0);
                    if(!contactBody){destroy(world,contactShape);passed=false;continue;}
                    const auto worldHit=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed,&stats);
                    const unsigned pairs=stats.primitivePairs;
                    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(contactBody,false);
                    const auto disabled=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed);
                    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(contactBody,true);
                    const auto restored=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed);
                    reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,contactBody);
                    const auto removed=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed);
                    Matrix compoundPose;
                    if(!poseMatrix({.1f,-.2f,.3f,.9f},{-.4f,.3f,.7f},compoundPose)){passed=false;continue;}
                    const auto localTarget=multiply(inverseRigid(compoundPose),target);
                    auto remoteTarget=localTarget;remoteTarget.m[3]+=3.f;
                    void* children[2]{reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,&localTarget),reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&size,&remoteTarget)};
                    if(!children[0]||!children[1]){for(auto* child:children)if(child)destroy(world,child);passed=false;continue;}
                    const ShapeVector parts{children,children+2,children+2};
                    auto* compound=reinterpret_cast<CreateCompound>(imageBase+bvr::retail::physics_create_compound)(world,&parts);
                    if(!compound){for(auto* child:children)destroy(world,child);passed=false;continue;}
                    auto* compoundBody=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,compound,0);
                    if(!compoundBody){destroy(world,compound);passed=false;continue;}
                    if(!placePrivateShapeBody(compoundBody,compoundPose)){reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,compoundBody);passed=false;continue;}
                    const auto compoundHit=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed,&stats);
                    const unsigned compoundLeaves=stats.leaves;
                    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(compoundBody,false);
                    const auto compoundDisabled=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed);
                    reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,compoundBody);
                    const auto compoundRemoved=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed);
                    const bool compoundPassed=compoundHit==ShapeQuery::Hit&&compoundDisabled==ShapeQuery::Clear&&compoundRemoved==ShapeQuery::Clear&&compoundLeaves==2;
                    // Native builder retains this measured 20mm-wide triangle;
                    // it discarded the initial 2mm fixture as degenerate.
                    const Vec3 worldTriangle[3]{{worldPoint.x-.01f,worldPoint.y,worldPoint.z-.01f},{worldPoint.x+.01f,worldPoint.y,worldPoint.z-.01f},{worldPoint.x,worldPoint.y,worldPoint.z+.01f}};
                    Matrix meshPose;if(!poseMatrix({-.2f,.3f,.1f,.9f},{.5f,-.7f,.2f},meshPose)){passed=false;continue;}
                    const auto inverseMesh=inverseRigid(meshPose);
                    const Vec3 triangle[3]{transform(inverseMesh,worldTriangle[0]),transform(inverseMesh,worldTriangle[1]),transform(inverseMesh,worldTriangle[2])};
                    auto* mesh=createPrivateTriangleMesh(world,triangle);
                    if(!mesh){passed=false;continue;}
                    auto* meshBody=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,mesh,0);
                    if(!meshBody){destroy(world,mesh);passed=false;continue;}
                    if(!placePrivateShapeBody(meshBody,meshPose)){reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,meshBody);passed=false;continue;}
                    const auto meshHit=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed,&stats);
                    const unsigned meshSamples=stats.meshSamples;
                    reinterpret_cast<void (*)(void*,bool)>(imageBase+bvr::retail::physics_set_collision)(meshBody,false);
                    const auto meshDisabled=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed);
                    reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,meshBody);
                    const auto meshRemoved=queryGunIndexWorld(lifecycle->epoch,world,fit,root,reverse?pressed:idle,reverse?idle:pressed);
                    const bool meshPassed=meshHit==ShapeQuery::Hit&&meshDisabled==ShapeQuery::Clear&&meshRemoved==ShapeQuery::Clear&&meshSamples>0;
                    const bool worldPassed=worldClear==ShapeQuery::Clear&&worldHit==ShapeQuery::Hit&&disabled==ShapeQuery::Clear&&restored==ShapeQuery::Hit&&removed==ShapeQuery::Clear&&compoundPassed&&meshPassed&&field<uint64_t>(world,0x18)==beforeWorld;
                    worldCases+=worldPassed;passed=passed&&worldPassed;
                    log("Native private gun index world: cycle=%u reverse=%d clear=%u hit=%u disabled=%u restored=%u removed=%u pairs=%u balanced=%d passed=%d",cycle,reverse,unsigned(worldClear),unsigned(worldHit),unsigned(disabled),unsigned(restored),unsigned(removed),pairs,field<uint64_t>(world,0x18)==beforeWorld,worldPassed);
                    log("Native private gun index mesh world: cycle=%u reverse=%d hit=%u disabled=%u removed=%u samples=%u passed=%d",cycle,reverse,unsigned(meshHit),unsigned(meshDisabled),unsigned(meshRemoved),meshSamples,meshPassed);
                    log("Native private gun index compound world: cycle=%u reverse=%d hit=%u disabled=%u removed=%u leaves=%u passed=%d",cycle,reverse,unsigned(compoundHit),unsigned(compoundDisabled),unsigned(compoundRemoved),compoundLeaves,compoundPassed);
                    const unsigned nearestStep=unsigned(std::round(fraction*sweep.steps()));
                    for(unsigned step=0;step<=sweep.steps();++step) {
                        HandCollisionPose sample;Matrix envelope;float r=0,h=0;
                        if(!sweep.sample(float(step)/sweep.steps(),local,sample)||!sweep.capsule(joint,sample,envelope,r,h)){passed=false;break;}
                        auto* guard=createFittedCapsule229(world,r,h,&unit);if(!guard){passed=false;break;}
                        const auto nearbyResult=fittedConvexSeparation229(closest,support,world,guard,multiply(root,envelope),field<void*>(obstacle,0x118),target);
                        Matrix distant=target;distant.m[7]+=1.f;
                        const auto distantResult=fittedConvexSeparation229(closest,support,world,guard,multiply(root,envelope),field<void*>(obstacle,0x118),distant);queries+=2;
                        if(step==nearestStep) {
                            const auto backwards=queryNativePair(query,world,obstacle,target,guard,multiply(root,envelope));
                            const auto depth=queryNativePenetration(query,world,guard,multiply(root,envelope),obstacle,target);
                            const auto baseDepth=queryNativePenetration(query,world,exact,multiply(root,frame),obstacle,target);
                            log("Native private gun index nearest: cycle=%u reverse=%d joint=%u fraction=%g sample=%g point=(%g,%g,%g) r=%g h=%g shapeX=%g shapeY=%g forward=%u backward=%u depthValid=%d depthHit=%d depth=%g baseValid=%d baseHit=%d baseDepth=%g",
                                cycle,reverse,joint,fraction,float(step)/sweep.steps(),worldPoint.x,worldPoint.y,worldPoint.z,r,h,field<float>(guard,0x10),field<float>(guard,0x14),unsigned(nearbyResult),unsigned(backwards),depth.valid,depth.hit,depth.depth,baseDepth.valid,baseDepth.hit,baseDepth.depth);
                            log("Native private gun index frames: cycle=%u reverse=%d exactCentre=(%g,%g,%g) exactAxis=(%g,%g,%g) guardCentre=(%g,%g,%g) guardAxis=(%g,%g,%g)",cycle,reverse,frame.m[3],frame.m[7],frame.m[11],frame.m[0],frame.m[4],frame.m[8],envelope.m[3],envelope.m[7],envelope.m[11],envelope.m[0],envelope.m[4],envelope.m[8]);
                        }
                        destroy(world,guard);
                        if(nearbyResult==ShapeQuery::Invalid||distantResult==ShapeQuery::Invalid)passed=false;
                        sweptHit=sweptHit||nearbyResult==ShapeQuery::Hit;farClear=farClear&&distantResult==ShapeQuery::Clear;
                    }
                    blocked+=sweptHit;clear+=farClear;passed=passed&&sweptHit&&farClear;witnessed=true;
                    log("Native private gun index witness: cycle=%u kind=%u fit=%u reverse=%d joint=%u fraction=%g endpointsClear=1 midpointHit=1 sweptHit=%d farClear=%d steps=%u",cycle,kind,fit,reverse,joint,fraction,sweptHit,farClear,sweep.steps());
                }
                if(witnessed)break;
            }
            destroy(world,exact);
        }
        passed=passed&&witnessed;
    }
    destroy(world,obstacle);
    const bool balanced=field<uint64_t>(world,0x18)==before;
    passed=passed&&found==2&&blocked==2&&clear==2&&boundaries==5&&worldCases==2&&balanced;
    log("Native private gun index sweep: cycle=%u kind=%u fit=%u found=%u blocked=%u clear=%u boundaries=%u worldCases=%u queries=%u balanced=%d passed=%d",cycle,kind,fit,found,blocked,clear,boundaries,worldCases,queries,balanced,passed);
    return passed;
}
