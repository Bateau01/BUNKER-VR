// Owner-thread, post-step only. No borrowed identity survives a query.
namespace {
bool freeHandRecoveryCorridor(unsigned side,const HandBodyLease& lease,const Matrix& from,const Matrix& to,bool translatingPair,int* rejectedAt){
    const auto reject=[&](unsigned line){
        if(rejectedAt)*rejectedAt=int(line);
        if(privateWorldActive)log("Private free hand corridor832: side=%u rejectLine=%u",side,line);
        return false;
    };
    auto* world=reinterpret_cast<void*>(lease.world);
    if(!nativeHandWorldReady(lease.epoch,world)||!rigidMatrix(from)||!rigidMatrix(to))return reject(__LINE__);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)if(from.m[r*4+c]!=to.m[r*4+c])return reject(__LINE__);
    auto* wrapper=reinterpret_cast<void*>(lease.body);
    if(!worldContains(world,0x20,lease.body))return reject(__LINE__);
    auto* shape=field<void*>(wrapper,0x130);auto* raw=field<void*>(wrapper,0x2b8);
    if(!shape||!raw||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(shape)))return reject(__LINE__);
    const auto* collision=bodyCollision(raw);const auto* rawWorld=field<void*>(world,0x240);
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto cast=procedure<NativeConvexCast>(module,"NewtonWorldConvexCast");
    const auto info=procedure<void (*)(const void*,void*)>(module,"NewtonCollisionGetInfo");
    const auto faces=procedure<NewtonTreeFaces>(module,"NewtonTreeCollisionGetVertexListIndexListInAABB");
    if(!collision||!cast||!info||!faces)return reject(__LINE__);
    auto boxAt=[&](const void* c,const Matrix& pose){
        float m[16],lo[4]{},hi[4]{};
        for(unsigned r=0;r<4;++r)for(unsigned k=0;k<4;++k)m[k*4+r]=pose.m[r*4+k];
        bounds(c,m,lo,hi);
        return transformSolidBounds({lo[0],lo[1],lo[2]},{hi[0],hi[1],hi[2]},identity());
    };
    auto start=boxAt(collision,from),end=boxAt(collision,to);
    if(!start.valid||!end.valid)return reject(__LINE__);
    SolidBounds sweep{{std::min(start.minimum.x,end.minimum.x)-.005f,std::min(start.minimum.y,end.minimum.y)-.005f,std::min(start.minimum.z,end.minimum.z)-.005f},
        {std::max(start.maximum.x,end.maximum.x)+.005f,std::max(start.maximum.y,end.maximum.y)+.005f,std::max(start.maximum.z,end.maximum.z)+.005f},true};
    float lo[4]{sweep.minimum.x,sweep.minimum.y,sweep.minimum.z,0},hi[4]{sweep.maximum.x,sweep.maximum.y,sweep.maximum.z,0};
    ShapeQueryBodies scan;scanBodies(rawWorld,lo,hi,ShapeQueryBodies::collect,&scan);
    if(scan.incomplete)return reject(__LINE__);
    struct Filter {
        const void* ignored[65]{};unsigned count=0;
        static unsigned accept(const void* body,const void*,void* context){
            auto& self=*static_cast<Filter*>(context);
            for(unsigned i=0;i<self.count;++i)if(self.ignored[i]==body)return 0;
            return 1;
        }
    } filter;filter.ignored[filter.count++]=raw;
    // The pair translates without rotating. An overlapping compound bounding box
    // may enclose empty space. Test only its convex pieces near the swept hand.
    std::vector<const void*> handPieces;
    SolidBounds sweptHandPieces[64]{};
    unsigned checkedPairs=0;
    const Vec3 translation=subtract(heldPosition(to),heldPosition(from));
    const auto* peer=bodyLeases.find(bodyLeases.at(1-side));
    for(unsigned i=0;i<scan.count;++i){
        const auto* other=scan.bodies[i];if(other==raw)continue;
        auto* body=bodyData(other);
        if(!body||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||
           field<void*>(body,0x128)!=world||field<void*>(body,0x2b8)!=other)return reject(__LINE__);
        // Unlike authored gun exclusions, recovery always respects the peer hand.
        const bool otherHand=peer&&peer->world==lease.world&&peer->body==reinterpret_cast<uintptr_t>(body);
        if(otherHand && translatingPair)continue;
        if(!otherHand&&excludedHandPair(other,body,side)){filter.ignored[filter.count++]=other;continue;}
        const auto* otherCollision=bodyCollision(other);if(!otherCollision)return reject(__LINE__);
        float native[16];getBodyMatrix(other,native);Matrix pose;
        for(unsigned r=0;r<4;++r)for(unsigned k=0;k<4;++k)pose.m[r*4+k]=native[k*4+r];
        if(!rigidMatrix(pose))return reject(__LINE__);
        const auto otherBounds=boxAt(otherCollision,pose);
        const float gap=solidBoundsGap(sweep,otherBounds);
        if(!std::isfinite(gap))return reject(__LINE__);if(gap>0)continue;
        alignas(16) unsigned char metadata[512]{};info(otherCollision,metadata);
        // Verified against Bunker's setter in Ghidra and native fixture830;
        // SOMA's callback offset0x98 is NOT valid for this Newton DLL.
        if(translatingPair && field<int>(metadata,64)!=9){
            auto* obstacleShape=field<void*>(body,0x130);
            if(!obstacleShape || field<void*>(obstacleShape,0x68)!=world)return reject(__LINE__);
            std::vector<const void*> obstaclePieces;
            if(!slideLeaves(obstacleShape,world,obstaclePieces) || obstaclePieces.empty() || obstaclePieces.size()>128)return reject(__LINE__);
            static const auto closest=procedure<NewtonClosestPoint>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionClosestPoint");
            static const auto support=procedure<NewtonSupportVertex>(GetModuleHandleW(L"Newton.dll"),"NewtonCollisionSupportVertex");
            if(handPieces.empty()){
                if(!slideLeaves(shape,world,handPieces) || handPieces.empty() || handPieces.size()>64)return reject(__LINE__);
                for(size_t j=0;j<handPieces.size();++j){
                    sweptHandPieces[j]=sweptConvexQueryBounds(support,handPieces[j],from,translation);
                    if(!sweptHandPieces[j].valid)return reject(__LINE__);
                }
            }
            for(const auto* obstacle:obstaclePieces){
                const auto obstacleBox=convexQueryBounds(support,obstacle,pose);
                if(!obstacleBox.valid)return reject(__LINE__);
                if(solidBoundsGap(sweep,obstacleBox)>.002f)continue;
                for(size_t j=0;j<handPieces.size();++j){
                    if(solidBoundsGap(sweptHandPieces[j],obstacleBox)>.002f)continue;
                    const auto* piece=handPieces[j];
                    if(++checkedPairs>128)return reject(__LINE__);
                    const auto clearance=nativeConvexSeparation(closest,support,rawWorld,piece,from,obstacle,pose,translation);
                    if(clearance!=ShapeQuery::Clear){
                        static unsigned reports=0;
                        if(reports<8 && privatePhysicalRoundSourceFrame()){
                            ++reports;
                            const Vec3 p=heldPosition(pose),h=heldPosition(from);
                            log("Private paired hand obstruction: side=%u query=%d kind=%d pieces=%u/%u actor=%.4f,%.4f,%.4f hand=%.4f,%.4f,%.4f travel=%.4f,%.4f,%.4f masks=%x/%x",side,int(clearance),field<int>(metadata,64),unsigned(handPieces.size()),unsigned(obstaclePieces.size()),p.x,p.y,p.z,h.x,h.y,h.z,translation.x,translation.y,translation.z,field<unsigned>(wrapper,0x218),field<unsigned>(body,0x218));
                        }
                        return reject(__LINE__);
                    }
                }
            }
            continue;
        }
        if(field<int>(metadata,64)!=9){
            if(privateWorldActive)log("Private corridor obstacle833: kind=%d sweep=[%g,%g,%g;%g,%g,%g] obstacle=[%g,%g,%g;%g,%g,%g]",
                field<int>(metadata,64),sweep.minimum.x,sweep.minimum.y,sweep.minimum.z,sweep.maximum.x,sweep.maximum.y,sweep.maximum.z,
                otherBounds.minimum.x,otherBounds.minimum.y,otherBounds.minimum.z,otherBounds.maximum.x,otherBounds.maximum.y,otherBounds.maximum.z);
            return reject(__LINE__);
        }
        const void* callback=nullptr;
        std::memcpy(&callback,static_cast<const char*>(otherCollision)+0x1d8,sizeof(callback));
        if(callback)return reject(__LINE__);
        for(unsigned k=0;k<16;++k)if(field<float>(metadata,k*4)!=(k%5==0?1.f:0.f))return reject(__LINE__);
        const auto local=transformSolidBounds(sweep.minimum,sweep.maximum,inverseRigid(pose));
        if(!local.valid)return reject(__LINE__);
        NativeTreeTriangles<32> triangles;
        if(!triangles.read(faces,otherCollision,local.minimum,local.maximum))return reject(__LINE__);
        for(unsigned k=0;k<triangles.count;++k){
            const auto& t=triangles.triangles[k];
            SolidBounds triangle{{std::min({t.a.x,t.b.x,t.c.x}),std::min({t.a.y,t.b.y,t.c.y}),std::min({t.a.z,t.b.z,t.c.z})},
                {std::max({t.a.x,t.b.x,t.c.x}),std::max({t.a.y,t.b.y,t.c.y}),std::max({t.a.z,t.b.z,t.c.z})},true};
            if(!(solidBoundsGap(local,triangle)>0))return reject(__LINE__);
        }
    }
    // The entire padded translation box was empty of participating geometry.
    // Both hands move by the same vector, so their mutual separation is fixed.
    if(translatingPair)return true;
    // Compound hand support is not assumed. Cast its actual convex instances.
    std::vector<const void*> leaves;
    if(!slideLeaves(shape,world,leaves)||leaves.empty()||leaves.size()>64)return reject(__LINE__);
    const Vec3 distance=subtract(heldPosition(to),heldPosition(from));
    const float length=heldLength(distance);if(!std::isfinite(length)||length<.00001f||length>=handRecoveryTravelLimit)return reject(__LINE__);
    const unsigned steps=static_cast<unsigned>(std::ceil(length/.2f));
    for(unsigned k=0;k<steps;++k){
        Matrix a=from,b=from;
        auto offsetA=heldScale(distance,float(k)/steps),offsetB=heldScale(distance,float(k+1)/steps);
        a.m[3]+=offsetA.x;a.m[7]+=offsetA.y;a.m[11]+=offsetA.z;
        b.m[3]+=offsetB.x;b.m[7]+=offsetB.y;b.m[11]+=offsetB.z;
        for(const auto* leaf:leaves)
            if(castHeldTranslation(cast,rawWorld,leaf,true,a,b,Filter::accept,&filter).state!=ShapeQuery::Clear||
               castHeldTranslation(cast,rawWorld,leaf,true,b,a,Filter::accept,&filter).state!=ShapeQuery::Clear)return reject(__LINE__);
    }
    return true;
}
void recoverStalledFreeHands(void* world,float delta){
    // Diagnostic worlds have their own lifetimes and synthetic hands; they
    // must not reset the live presenter watch or trigger production recovery.
    if(privateWorldActive)return;
    static HandRecoveryWatch watches[2];
    const auto* state=scriptLifecycle();const auto now=GetTickCount64();
    for(unsigned side=0;side<2;++side){
        const auto* lease=bodyLeases.find(bodyLeases.at(side));
        if(!lease){watches[side].reset();continue;}
        if(lease->world!=reinterpret_cast<uintptr_t>(world))continue;
        const auto input=gripEdges[side].observe();HandBodyState physical;
        // R88i (carryTorch 120 Hz, diagnostic 1845a): a rejected solver step clears targetTicks until the next
        // published target (stepNativeHands), so the next step of that update saw no fresh target and the
        // runaway accumulation below restarted from 0 at ~0.2 s, reseating the hand ~0.25 s late. A missing
        // target or a rejected step is not evidence that the hand came back: those two terms pause the
        // accumulation (neither counted nor reset); every other term still resets it.
        const bool targetFresh=targetTicks[side]&&now>=targetTicks[side]&&now-targetTicks[side]<=100;
        const bool stepClean=handPhysicsSteps[side]>3&&successfulHandSteps[side]==handPhysicsSteps[side];
        // R88l (finding 5): the runaway rules below skip a hand that holds a body, so a hold left behind (a refused
        // teleport relocation, a prop wedged behind a door frame while the player walked on) kept its hand and
        // item 1.5 m+ from the controller until a pause. A live, tracked, fresh hold whose grip point on the body
        // is 1.5 m or more from where the controller puts it, for 0.5 s of step time (SOMA H528 runaway
        // separation and the free-hand rule's window), is released and the hand reseated at its target.
        // The body stays where it is, recoverable. Rate neutral (seconds of step delta); stale input resets.
        {
            static float heldRunaway[2]{};static uint64_t heldRunawayHold[2]{};
            auto& hold=gameplayHolds[side];
            bool counted=false;
            if(hold.body&&!hold.releasePending&&hold.hand==lease->id&&hold.epoch==lease->epoch&&hold.world==lease->world&&
               state&&state->epoch==lease->epoch&&bvr_world_ready(state)&&!bvr_hands_suspended(state)&&lease->warmed&&
               handRequests[side].tracked&&!handRequests[side].retainedSafe&&targetFresh&&rigidMatrix(handRequests[side].target)&&
               std::isfinite(delta)&&delta>0&&delta<=.05f&&getBodyMatrix&&liveGameplayOwner(hold)){
                const auto* id=heldBodies.find(hold.body);
                if(id&&id->raw&&id->epoch==hold.epoch&&id->world==hold.world){
                    float values[16]{};getBodyMatrix(reinterpret_cast<void*>(id->raw),values);
                    Matrix object;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)object.m[r*4+c]=values[c*4+r];
                    const auto& anchor=hold.weaponRecovery.phase()!=RoundRecoveryPhase::Empty?hold.weaponRecovery.presentation():
                        hold.roundRecovery.phase()!=RoundRecoveryPhase::Empty?hold.roundRecovery.presentation():hold.anchor;
                    Vec3 heldAt{},handAt{};Matrix unused;
                    if(rigidMatrix(object)&&anchor.currentPoint(hold.epoch,hold.body,object,heldAt)&&
                       anchor.target(hold.epoch,hold.body,handRequests[side].target,HeldTargetSource::Tracked,unused,handAt)){
                        const float gap=heldLength(subtract(heldAt,handAt));
                        if(heldRunawayHold[side]!=hold.body){heldRunawayHold[side]=hold.body;heldRunaway[side]=0;}
                        heldRunaway[side]=std::isfinite(gap)&&gap>=1.5f?heldRunaway[side]+delta:0.f;counted=true;
                        if(heldRunaway[side]>=.5f){
                            heldRunaway[side]=0;
                            const auto ticket=hold.body;
                            const bool released=releaseGameplayHold(side,__FILE__,__LINE__);
                            HandBodyState current;bool reseated=false;
                            if(released&&!gameplayHolds[side].body&&handJoints[side].snapshot(current)){
                                HandBodyState moved=current;moved.pose=handRequests[side].target;moved.velocity={};moved.omega={};
                                reseated=handJoints[side].relocateReleased(moved);
                                if(reseated){
                                    targetHistory[side].reset();handIdle[side].reset();contactVisual[side].reset();gestureMotion[side].reset();
                                    renderMotion[side].reset();
                                    contactClearSteps[side]=recoveryHold[side]=0;successfulHandSteps[side]=0;recentTouches648[side]={};
                                    fingerQueries[side].step=0;
                                    gripEdges[side].finishStep(lease->id,handPhysicsSteps[side],false);
                                    inventoryGripEdges[side].finishStep(lease->id,handPhysicsSteps[side],false);
                                    invalidateContacts(field<void*>(world,0x240));
                                    watches[side].reset();
                                }
                            }
                            static unsigned reports=0;
                            if(log&&reports<24){++reports;
                                log("Held runaway release: side=%u body=%llu gapMm=%.0f released=%d reseated=%d (held body 1.5 m+ from its controller for 0.5 s)",
                                    side,static_cast<unsigned long long>(ticket),gap*1000.f,int(released),int(reseated));}
                            continue;
                        }
                    }
                }
            }
            if(!counted)heldRunaway[side]=0;
        }
        const bool freeBase=state&&state->epoch==lease->epoch&&bvr_world_ready(state)&&
            !bvr_hands_suspended(state)&&lease->warmed&&
            handRequests[side].tracked&&!handRequests[side].retainedSafe&&!handRequests[side].interactive&&
            handModes[side]==HandServoMode::Free&&
            input.body==lease->id&&!input.pressed&&input.sampleTime&&now>=input.sampleTime&&now-input.sampleTime<=100&&
            !gameplayHolds[side].body&&!gameplayHolds[side].releasePending&&!heldGrips.at(side)&&!grabIntent.busy()&&
            !handReleaseOffsets[side].hand&&!candidates[side].shape&&!nativePhysicalMechanismBusy139(lease->epoch,side)&&
            nativeFreeHandRecoveryReady(lease->epoch,side,lease->id)&&handJoints[side].snapshot(physical);
        const bool eligible=freeBase&&stepClean&&targetFresh;
        // R13 #14 ("broken collision at the doors", 1153a tr-trprobe): a free
        // hand caught behind a door frame or wall while the player moves on is
        // left beyond the stall watch's 2 m window and has no clear corridor
        // back, so it stayed stuck for the rest of the session (seen 18 m from
        // its controller). SOMA's remedy is a manual/post-conversation reseat
        // at the controller (H5710/H5755FM); SOMA's runaway separation is 1.5 m
        // (H528_RUNAWAY_ERROR_M). A free hand 1.5 m or more from its target for
        // 0.5 s is reseated at the target: no throw, no corridor (by
        // definition there is none), contacts and filters reset.
        static float runaway[2]{};static uint64_t runawayLease[2]{};
        // R38 A3c (defect 3; carryL r38c1: after the player dropped to a lower floor the LEFT hand carrying the
        // natively equipped fuel bottle / medkit stayed 13-16 m above, for the rest of the session, drawn there with
        // its item, while the free right hand was reseated by this runaway rule): native Henri keeps an equipped item
        // in his hand through any teleport or fall. A hand carrying a SCRIPT-DRAWN tool (no physics hold: the item is
        // placed from the hand root) is reseated by the same runaway rule only (1.5 m for 0.5 s; never the stall watch).
        const bool carriedBase=!eligible&&state&&state->epoch==lease->epoch&&bvr_world_ready(state)&&
            !bvr_hands_suspended(state)&&lease->warmed&&handRequests[side].tracked&&!handRequests[side].retainedSafe&&
            !gameplayHolds[side].body&&!gameplayHolds[side].releasePending&&!heldGrips.at(side)&&!grabIntent.busy()&&
            !handReleaseOffsets[side].hand&&!candidates[side].shape&&!nativePhysicalMechanismBusy139(lease->epoch,side)&&
            nativeCarriedHandRunawayReady(lease->epoch,side,lease->id)&&handJoints[side].snapshot(physical);
        const bool carriedRunaway=carriedBase&&targetFresh;
        const bool runawayPaused=!eligible&&!carriedRunaway&&
            ((freeBase&&!(stepClean&&targetFresh))||(carriedBase&&!targetFresh));
        bool reseat=false;
        const float runawayBefore=runaway[side];float lagSeen=-1.f;
        if(eligible||carriedRunaway) {
            const Vec3 lagVector=subtract(heldPosition(handRequests[side].target),heldPosition(physical.pose));
            const float lag=heldLength(lagVector);lagSeen=lag;
            if(runawayLease[side]!=lease->id){runawayLease[side]=lease->id;runaway[side]=0;}
            runaway[side]=std::isfinite(lag)&&lag>=1.5f&&std::isfinite(delta)&&delta>0&&delta<=.05f?runaway[side]+delta:0.f;
            reseat=runaway[side]>=.5f;
        } else if(!runawayPaused)runaway[side]=0;
        // R88i diagnostic, retained (bounded troubleshooting): an interrupted runaway accumulation and the
        // failed terms (bit set = failed).
        if(runawayBefore>0&&runaway[side]==0&&!reseat){
            static unsigned resets=0;
            if(log&&resets<48){++resets;
                HandBodyState probe;
                const unsigned bits=(!(state&&state->epoch==lease->epoch)?1u:0u)|(!(state&&bvr_world_ready(state))?2u:0u)|
                    (state&&bvr_hands_suspended(state)?4u:0u)|(!lease->warmed?8u:0u)|(!handRequests[side].tracked?16u:0u)|
                    (handRequests[side].retainedSafe?32u:0u)|(!(targetTicks[side]&&now>=targetTicks[side]&&now-targetTicks[side]<=100)?64u:0u)|
                    (gameplayHolds[side].body?128u:0u)|(gameplayHolds[side].releasePending?256u:0u)|(heldGrips.at(side)?512u:0u)|
                    (grabIntent.busy()?1024u:0u)|(handReleaseOffsets[side].hand?2048u:0u)|(candidates[side].shape?4096u:0u)|
                    (nativePhysicalMechanismBusy139(lease->epoch,side)?8192u:0u)|(!handJoints[side].snapshot(probe)?16384u:0u);
                log("Hand runaway reset: side=%u was=%.3f eligible=%d carried=%d lag=%.3f delta=%.5f bits=%x carriedBits=%x mode=%d",
                    side,runawayBefore,int(eligible),int(carriedRunaway),lagSeen,delta,bits,
                    nativeCarriedHandRunawayBits(lease->epoch,side,lease->id),int(handModes[side]));
            }
        }
        const bool watched=!reseat&&watches[side].sample(lease->id,lease->revision,input.generation,handPhysicsSteps[side],now,delta,eligible,
                heldPosition(physical.pose),heldPosition(handRequests[side].target));
        if(!reseat&&!watched)continue;
        if(reseat){runaway[side]=0;watches[side].reset();}
        Matrix target=physical.pose;target.m[3]=handRequests[side].target.m[3];target.m[7]=handRequests[side].target.m[7];target.m[11]=handRequests[side].target.m[11];
        if(reseat)target=handRequests[side].target;
        const bool clear=reseat||freeHandRecoveryCorridor(side,*lease,physical.pose,target);
        HandBodyState moved=physical;moved.pose=target;moved.velocity={};moved.omega={};
        const bool accepted=clear&&handJoints[side].relocateReleased(moved);
        if(accepted){
            targetHistory[side].reset();handIdle[side].reset();contactVisual[side].reset();gestureMotion[side].reset();
            contactClearSteps[side]=recoveryHold[side]=0;successfulHandSteps[side]=0;recentTouches648[side]={};
            fingerQueries[side].step=0;
            gripEdges[side].finishStep(lease->id,handPhysicsSteps[side],false);
            inventoryGripEdges[side].finishStep(lease->id,handPhysicsSteps[side],false);
            invalidateContacts(field<void*>(world,0x240));
        }
        static unsigned reports=0;
        if(reports++<32)log("Free hand recovery831: side=%u ticket=%llu clear=%d accepted=%d runawayReseat=%d carried=%d",side,(unsigned long long)lease->id,clear,accepted,reseat,int(carriedRunaway));
    }
}
bool verifyPrivateFreeHandRecovery(uint64_t epoch,void* world,unsigned fit,unsigned cycle){
    if(!privateWorldActive||fit>=4)return false;
    const auto initialShapes=field<uint64_t>(world,0x18),initialBodies=field<uint64_t>(world,0x28);
    if(!beginNativePlayerBodies(epoch,world,0)||!endNativePlayerBodies(epoch))return false;
    Matrix local[19];float curls[5]{};
    if(!freeHandPose(fit%2,curls,local))return false;
    const auto ticket=createClearNativeHandBody(epoch,fit,world,local,identity());
    const auto* lease=bodyLeases.find(ticket);HandBodyState initial;
    if(!lease||!handJoints[fit%2].snapshot(initial))return false;
    Vec3 dimensions{.2f,2.f,2.f};Matrix offset=identity();offset.m[3]=.5f;
    auto* shape=reinterpret_cast<CreateBox>(imageBase+bvr::retail::physics_create_box)(world,&dimensions,&offset);
    if(!shape)return false;
    ProbeName name;std::strcpy(name.text,"BVR_recovery_wall");name.length=17;
    auto* wall=reinterpret_cast<CreateBody>(imageBase+bvr::retail::physics_create_body)(world,&name,shape,0.f);
    if(!wall){reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);return false;}
    Matrix across=initial.pose;across.m[3]+=.8f;
    Matrix clear=initial.pose;clear.m[3]-=.3f;
    const bool blocked=!freeHandRecoveryCorridor(fit%2,*lease,initial.pose,across);
    // Observe conservative near-wall rejection separately from EMPTY space.
    const bool nearClear=freeHandRecoveryCorridor(fit%2,*lease,initial.pose,clear);
    reinterpret_cast<DestroyBody>(imageBase+bvr::retail::physics_destroy_body)(world,wall);
    const bool clearPath=freeHandRecoveryCorridor(fit%2,*lease,initial.pose,clear);
    Matrix rotated=clear;rotated.m[0]=-1;rotated.m[10]=-1;
    const bool rotationRejected=!freeHandRecoveryCorridor(fit%2,*lease,initial.pose,rotated);
    HandBodyState moved=initial,observed;moved.pose=clear;moved.velocity={};moved.omega={};
    const bool applied=clearPath&&handJoints[fit%2].relocateReleased(moved)&&handJoints[fit%2].snapshot(observed);
    const Matrix visible=field<Matrix>(reinterpret_cast<void*>(lease->body),0x48);
    float error=0;for(unsigned i=0;i<16;++i)error=std::max(error,std::max(std::fabs(observed.pose.m[i]-clear.m[i]),std::fabs(visible.m[i]-clear.m[i])));
    const bool restored=applied&&handJoints[fit%2].relocateReleased(initial);
    const bool released=releaseNativeHandBody(ticket);
    const bool balanced=field<uint64_t>(world,0x18)==initialShapes&&field<uint64_t>(world,0x28)==initialBodies;
    log("Native free hand corridor833: cycle=%u fit=%u wallRejected=%d nearClear=%d emptyClear=%d rotationRejected=%d moved=%d restored=%d error=%g released=%d balanced=%d",
        cycle,fit,blocked,nearClear,clearPath,rotationRejected,applied,restored,error,released,balanced);
    return blocked&&clearPath&&rotationRejected&&applied&&restored&&error<=.00001f&&released&&balanced;
}
}
