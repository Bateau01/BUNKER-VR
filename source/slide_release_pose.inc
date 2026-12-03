// On a released native pump grip, test the opening fingers against the precise
// gun leaves separately from the rest of the world. Existing penetration may
// diminish. A new leaf contact, or an increase in depth, blocks articulation.
namespace {
struct ReleaseMetal {
    const void* shape;
    unsigned part,index;
    SolidBounds box;
};
bool measureOpeningPose(void* world,const HandBodyState& hand,const std::vector<const void*>& fingers,
    const std::vector<ReleaseMetal>& metal,const float (&gunPose)[9][16],
    std::vector<SlideLeafPair>& limits,const std::vector<const void*>& original,unsigned thumbEnd,const unsigned (&thumbLink)[9],const HandCollisionPose& previousPose,
    const HandCollisionPose& nextPose,SlideContact* thumbContact){
    bool accepted=!fingers.empty()&&fingers.size()==original.size();
    float wrist[16];
    for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j)wrist[4*j+i]=hand.pose.m[4*i+j];
    std::vector<SlideLeafPair> remaining;
    for(unsigned i=0;accepted&&i<fingers.size();++i){
        if(fingers[i]==original[i]){
            for(const auto& p:limits)if(p.handLeaf==i)remaining.push_back(p);
            continue;
        }
        const auto box=convexQueryBounds(support,fingers[i],hand.pose);
        if(!box.valid){accepted=false;break;}
        for(const auto& target:metal){
            if(solidBoundsGap(box,target.box)>.0001f)continue;
            const float depth=slideDepth(world,fingers[i],wrist,target.shape,gunPose[target.part]);
            if(depth==0.f)continue;
            const auto match=std::find_if(limits.begin(),limits.end(),[&](const SlideLeafPair& p){
                return p.handLeaf==i&&p.gunShape==target.shape&&p.part==target.part&&p.gunLeaf==target.index;
            });
            // Some unrelated fingers can already bear a new solid contact
            // before this digit starts moving. Compare the actual old shape
            // at the same wrist and gun poses; never add it to the exception.
            SlideContact hit;
            const float before=slideDepth(world,original[i],wrist,target.shape,gunPose[target.part],&hit);
            bool sourceExit=false;
            const bool oldWood=target.part==3&&std::find(slideWithdrawal.woodFingers.begin(),slideWithdrawal.woodFingers.end(),i)!=slideWithdrawal.woodFingers.end();
            if(depth>before+.00001f&&before>0&&(match!=limits.end()||oldWood)&&target.part==3&&i>=5&&i<thumbEnd){
                const unsigned link=thumbLink[i-5];
                const auto from=multiply(hand.pose,previousPose.fingers[link]);
                const auto to=multiply(hand.pose,nextPose.fingers[link]);
                const auto moved=transform(to,transform(inverseRigid(from),hit.point));
                const auto direction=subtract(moved,hit.point);
                Matrix wood;
                for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)wood.m[4*r+c]=gunPose[3][4*c+r];
                const auto local=inverseRigid(wood);
                sourceExit=pumpNearSideExit(transform(local,hit.point),rotateVector(local,direction),std::sqrt(dot(direction,direction)));
                if(!sourceExit&&privatePhysicalRoundSourceFrame()){
                    static unsigned rejected=0;
                    if(rejected++<24){
                        const auto p=transform(local,hit.point),d=rotateVector(local,direction);
                        log("Pump exit ray articulation: leaf=%u wood=%u point=(%.9g,%.9g,%.9g) direction=(%.9g,%.9g,%.9g) travel=%.9g before=%.9g after=%.9g",i,target.index,p.x,p.y,p.z,d.x,d.y,d.z,std::sqrt(dot(direction,direction)),before,depth);
                    }
                }
            }
            if(depth<0||before<=0.f||(depth>before+.00001f&&!sourceExit)){
                if(thumbContact&&i>=5&&i<thumbEnd&&target.part==3&&match!=limits.end()&&before>0.f)*thumbContact=hit;
                if(privatePhysicalRoundSourceFrame()){
                    static unsigned reports=0;
                    if(reports++<12)log("Pump release contact: handLeaf=%u part=%u gunLeaf=%u existing=%d before=%g after=%g",
                        i,target.part,target.index,match!=limits.end(),before,depth);
                }
                accepted=false;break;
            }
            if(match!=limits.end()){
                remaining.push_back(*match);
            }
        }
    }
    if(accepted)limits=std::move(remaining);
    return accepted;
}
}
bool openReleasedPumpFingers(uint64_t ticket,unsigned fit,const Matrix (&desired)[19]){
    auto& state=slideWithdrawal;
    if(!ticket||state.hand!=ticket||fit>=4||state.side!=fit%2||state.overlaps.empty())return false;
    const auto side=state.side;const auto* lease=bodyLeases.find(ticket);
    void* world=reinterpret_cast<void*>(state.world);
    if(!lease||lease->world!=state.world||lease->epoch!=state.epoch||lease->revision!=state.revision||
       bodyLeases.at(side)!=ticket||!nativeHandWorldReady(state.epoch,world))return false;
    if(!lease->warmed||!handPhysicsSteps[side]||state.poseStep==handPhysicsSteps[side])return true;
    if(!std::memcmp(desired,appliedLocal[side],sizeof(appliedLocal[side])))return false;
    state.poseStep=handPhysicsSteps[side];
    HandBodyState hand;
    const auto* gun=slideGun(world,state.gun);
    if(!gun||!handJoints[side].snapshot(hand)||!rigidMatrix(hand.pose))return false;
    std::vector<const void*> original;
    if(!slideLeaves(field<void*>(reinterpret_cast<void*>(lease->body),0x130),world,original))return false;
    HeldGraph own;float gunPose[9][16];std::vector<ReleaseMetal> metal;
    for(unsigned part=0;part<gun->count;++part){
        const auto& body=gun->bodies[part];own.dynamic[own.count++]=reinterpret_cast<uintptr_t>(body.wrapper);
        Matrix pose;if(!carrierPartPose(*gun,part,pose))return false;
        getBodyMatrix(body.raw,gunPose[part]);std::vector<const void*> leaves;
        if(!slideLeaves(body.shape,world,leaves))return false;
        for(unsigned i=0;i<leaves.size();++i){
            const auto box=convexQueryBounds(support,leaves[i],pose);
            if(!box.valid)return false;
            metal.push_back({leaves[i],part,i,box});
        }
    }
    // Work on one anatomical digit per update: the thumb can disengage while
    // the other fingers are still touching the receiver, and vice versa.
    unsigned digit=5;
    Matrix goal[19];std::memcpy(goal,appliedLocal[side],sizeof(goal));
    for(unsigned attempt=0;attempt<5&&digit==5;++attempt){
        const unsigned candidate=state.nextFinger++%5;
        for(unsigned i=0;i<19;++i){
            if(handJointDefinitions[side][i].finger!=candidate||
               !std::memcmp(&goal[i],&desired[i],sizeof(Matrix)))continue;
            goal[i]=desired[i];digit=candidate;
        }
    }
    if(digit==5)return true;
    unsigned thumbEnd=5,thumbLink[9]{};
    for(unsigned i=0;i<19&&handJointDefinitions[side][i].finger==0;++i){
        const auto& link=metricHandFits[fit].fingers[i];
        FittedCapsule229 capsule;
        if(!capsule.initialize(link.radius,link.height,identity()))return false;
        if(thumbEnd-5+capsule.count>9)return false;
        for(unsigned n=0;n<capsule.count;++n)thumbLink[thumbEnd++-5]=i;
    }
    const auto blocked=[&](const char* why){
        static unsigned reports=0;
        if(weaponContactTrace246()&&reports++<64)log("Pump withdrawal opening blocked: digit=%u reason=%s",digit,why);
        return true;
    };
    Matrix acceptedPose[19];
    std::vector<SlideLeafPair> limits;
    unsigned acceptedSamples=0;
    auto trySweep=[&](SlideContact* contact){
        MechanismHandSweep136 sweep;
        if(!sweep.initialize(fit,appliedLocal[side],goal)||!sweep.steps())return false;
        const unsigned span=std::min(4u,sweep.steps());
        const float fraction=1.f/sweep.steps();
        void* guard=pumpPoseGuard136(world,fit,sweep,.5f*span*fraction,span);
        if(!guard)return false;
        const auto clear=queryNativeHandShapeInternal(state.epoch,world,guard,hand.pose,side,0,&own);
        reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,guard);
        if(clear!=ShapeQuery::Clear)return false;
        limits=state.overlaps;
        Matrix pose[19];HandCollisionPose collision;
        HandCollisionPose previousPose;
        if(!handCollisionPose(fit,appliedLocal[side],previousPose))return false;
        void* previousShape=nullptr;
        auto previousLeaves=original;
        const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
        acceptedSamples=0;
        for(unsigned i=1;i<=span*2;++i){
            if(!sweep.sample(std::min(1.f,.5f*i*fraction),pose,collision))break;
            Vec3 extent;
            void* shape=createNativeHandShape(state.epoch,fit,world,pose,extent);
            if(!shape)break;
            std::vector<const void*> leaves;
            if(!slideLeaves(shape,world,leaves)||!measureOpeningPose(world,hand,leaves,metal,gunPose,limits,previousLeaves,thumbEnd,thumbLink,previousPose,collision,contact)){
                destroy(world,shape);break;
            }
            if(previousShape)destroy(world,previousShape);
            previousShape=shape;previousLeaves=std::move(leaves);previousPose=collision;
            std::memcpy(acceptedPose,pose,sizeof(pose));
            ++acceptedSamples;
        }
        if(previousShape)destroy(world,previousShape);
        if(!acceptedSamples)return false;
        return true;
    };
    SlideContact blockedThumb;
    if(!trySweep(&blockedThumb)){
        // Rotate about Henri's proximal thumb joint. The contact moment arm
        // determines the exit direction; both signs still require a clear sweep.
        constexpr float budget=.17453293f;
        const float angle=std::min(.03490659f,budget-state.thumbEscapeAngle);
        if(digit!=0||angle<.0001f||!unit(blockedThumb.normal))return blocked("gun-leaf");
        const auto root=multiply(multiply(hand.pose,metricHandFits[fit].wrist),appliedLocal[side][0]);
        // A digit may touch both sides of the same carved piece. Rotating
        // directly away from either face alone can drive it into the other.
        // Find the rotation most nearly separating all current thumb contacts.
        float wrist[16];
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)wrist[4*c+r]=hand.pose.m[4*r+c];
        std::vector<Vec3> gradients;
        Vec3 sum{};const Vec3 pivot=transform(root,{});
        static unsigned captures=0;
        const bool capture=privatePhysicalRoundSourceFrame()&&captures++==0;
        if(capture){
            const auto requested=heldPosition(handRequests[side].target);
            const auto drive=subtract(requested,heldPosition(hand.pose));
            log("Release snapshot drive %g %g %g",drive.x,drive.y,drive.z);
            Matrix bone=multiply(hand.pose,metricHandFits[fit].wrist);
            for(unsigned i=0;i<3;++i){
                bone=multiply(bone,appliedLocal[side][i]);
                const auto pos=transform(bone,{});
                log("Release snapshot joint %u %g %g %g",i,pos.x,pos.y,pos.z);
            }
        }
        for(const auto& pair:state.overlaps){
            if(pair.handLeaf<5||pair.handLeaf>=thumbEnd)continue;
            SlideContact hit;
            const float depth=slideDepth(world,pair.handShape,wrist,pair.gunShape,gunPose[pair.part],&hit);
            if(depth<=0)continue;
            if(capture)log("Release snapshot pair %u %u %u %g %g %g %g %g %g %g",pair.handLeaf,pair.part,pair.gunLeaf,
                depth,hit.point.x,hit.point.y,hit.point.z,hit.normal.x,hit.normal.y,hit.normal.z);
            Vec3 axis=cross(subtract(hit.point,pivot),hit.normal);
            if(!unit(axis))continue;
            gradients.push_back(axis);
            sum={sum.x+axis.x,sum.y+axis.y,sum.z+axis.z};
        }
        if(gradients.empty())return blocked("thumb-lever");
        float best=-2.f;Vec3 axisWorld{};
        const auto consider=[&](Vec3 candidate){
            if(!unit(candidate))return;
            float minimum=1.f;
            for(Vec3 gradient:gradients)minimum=std::min(minimum,dot(candidate,gradient));
            if(minimum>best){best=minimum;axisWorld=candidate;}
        };
        consider(sum);
        for(unsigned i=0;i<gradients.size();++i){
            const auto a=gradients[i];consider(a);
            for(unsigned j=0;j<i;++j){
                const auto b=gradients[j];consider({a.x+b.x,a.y+b.y,a.z+b.z});
                const auto edge=cross(a,b);consider(edge);consider({-edge.x,-edge.y,-edge.z});
            }
        }
        if(privatePhysicalRoundSourceFrame()){
            static unsigned captured=0;
            if(captured++<10)log("Pump thumb contact cone: faces=%u margin=%g",unsigned(gradients.size()),best);
        }
        auto axis=rotateVector(inverseRigid(root),axisWorld);
        if(!unit(axis))return blocked("thumb-axis");
        std::memcpy(goal,appliedLocal[side],sizeof(goal));
        bool cleared=false;
        for(float sign:{1.f,-1.f}){
            const float sine=sign*std::sin(angle*.5f);
            Matrix turn;
            if(!poseMatrix({axis.x*sine,axis.y*sine,axis.z*sine,std::cos(angle*.5f)},{},turn))break;
            goal[0]=multiply(appliedLocal[side][0],turn);
            if(trySweep(nullptr)){cleared=true;break;}
        }
        if(!cleared)return blocked("thumb-clearance");
        state.thumbEscapeAngle+=angle;
        if(privatePhysicalRoundSourceFrame()){
            static unsigned captured=0;
            if(captured++<12)log("Pump released thumb clearance: samples=%u angleBudgetUsed=%g",acceptedSamples,state.thumbEscapeAngle);
        }
    }
    if(installHandArticulation(*lease,side,fit,hand,acceptedPose,false)!=GunIndexCommit::Staged)return blocked("installation");
    state.revision=lease->revision;state.overlaps=std::move(limits);
    std::vector<const void*> installed;
    if(!slideLeaves(field<void*>(reinterpret_cast<void*>(lease->body),0x130),world,installed)||
       installed.size()!=original.size()){state={};return true;}
    for(auto& p:state.overlaps)p.handShape=installed[p.handLeaf];
    if(weaponContactTrace246())log("Pump withdrawal articulation: digit=%u samples=%u remaining=%u",digit,acceptedSamples,unsigned(state.overlaps.size()));
    return true;
}
