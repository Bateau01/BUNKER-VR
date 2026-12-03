// SPDX-License-Identifier: GPL-3.0-or-later
// Owner-thread, transactional separation. No borrowed references escape.
bool separateReleasedWeaponHand(unsigned side){
    if(side>=2||physicsDepth||destructionDepth)return false;
    const bool trace=privatePhysicalRoundSourceFrame();
    const auto started=GetTickCount64();
    const auto early=[&](const char* reason){
        if(trace)log("Weapon hand release536: side=%u unavailable=%s",side,reason);
        return false;
    };
    const auto& hold=gameplayHolds[side];const auto* lease=bodyLeases.find(hold.hand);
    auto* world=reinterpret_cast<void*>(hold.world);
    if(!hold.releasePending||!lease||lease->epoch!=hold.epoch||lease->world!=hold.world||
       bodyLeases.at(side)!=hold.hand||!nativeHandWorldReady(hold.epoch,world)||
       !handRequests[side].tracked||handRequests[side].retainedSafe)return early("lease-world-tracking");
    const bool ammunition=hold.inventoryTool==HandTool::RevolverRound||hold.inventoryTool==HandTool::ShotgunRound;
    const WeaponAssembly* gun=nullptr;
    WeaponAssemblyBody parts[9];unsigned partCount=0;
    if(ammunition){
        const auto* body=heldBodies.find(hold.body);
        if(!body||body->epoch!=hold.epoch||body->world!=hold.world||body->owner!=hold.semantic.owner||
           !worldContains(world,0x20,body->wrapper))return early("round-lifetime");
        auto& part=parts[0];part.wrapper=reinterpret_cast<void*>(body->wrapper);
        if(field<void*>(part.wrapper,0x128)!=world)return early("round-world");
        part.raw=field<void*>(part.wrapper,0x2b8);part.shape=field<void*>(part.wrapper,0x130);
        if(!part.raw||reinterpret_cast<uintptr_t>(part.raw)!=body->raw||bodyData(part.raw)!=part.wrapper||
           !part.shape||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(part.shape)))return early("round-body-shape");
        // Consumed/terminal resources are already leaving the world. Searching
        // against them delays the other hand and cannot improve a real drop.
        if(!ammo::kernel::isLooseLiveRound(hold.world,body->wrapper,body->raw,
            reinterpret_cast<uintptr_t>(bodyCollision(part.raw))))return early("round-retired");
        partCount=1;
    }else{
        for(const auto& a:weaponAssemblies)if(a.world==world&&a.identity==hold.semantic.entityID&&
            a.kind<2&&weaponAssemblyLive(a)){gun=&a;break;}
        if(!gun||gun->count>9)return early("assembly");
        partCount=gun->count;for(unsigned i=0;i<partCount;++i)parts[i]=gun->bodies[i];
    }
    auto* wrapper=reinterpret_cast<void*>(lease->body);
    auto* shape=field<void*>(wrapper,0x130);
    if(!shape)return early("shape");
    void* originalShape=shape;
    Matrix releasedLocal[19];bool openPump=hold.foreEndGrip;
    struct TemporaryShape {void* world=nullptr;void* shape=nullptr;
        ~TemporaryShape(){if(shape)reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);}
    } temporary;
    if(openPump){
        const unsigned fit=appliedFits[side];float curls[5]{};Vec3 extent;
        if(fit>=4||fit%2!=side||!freeHandPose(side,curls,releasedLocal))return early("free-pose");
        temporary.world=world;temporary.shape=createNativeHandShape(hold.epoch,fit,world,releasedLocal,extent);
        if(!temporary.shape)return early("free-shape");shape=temporary.shape;
    }else if(ammunition){
        // A touching pinch can impart a large impulse to a12g loose round
        // even with zero positive penetration. Require1mm clearance from
        // the round, using a query-only guard; actual hand/round shapes stay.
        const unsigned fit=appliedFits[side];Vec3 extent;
        if(fit>=4||fit%2!=side)return early("round-hand-fit");
        temporary.world=world;
        temporary.shape=createNativeHandShape(hold.epoch,fit,world,appliedLocal[side],extent,.001f);
        if(!temporary.shape)return early("round-clearance-guard");shape=temporary.shape;
    }
    const auto* collision=field<void*>(shape,0x118);
    HandBodyState initial;
    if(!collision||!handJoints[side].snapshot(initial)||!rigidMatrix(initial.pose))return early("collision-snapshot");
    HeldGraph assembly;float matrices[9][16]{};
    std::vector<const void*> handLeaves,gunLeaves[9];
    std::vector<SolidBounds> gunBounds[9];
    if(!slideLeaves(shape,world,handLeaves))return early("hand-leaves");
    for(unsigned i=0;i<partCount;++i){
        assembly.dynamic[assembly.count++]=reinterpret_cast<uintptr_t>(parts[i].wrapper);
        getBodyMatrix(parts[i].raw,matrices[i]);
        if(!slideLeaves(parts[i].shape,world,gunLeaves[i]))return early("gun-leaves");
        Matrix pose;for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)pose.m[r*4+c]=matrices[i][c*4+r];
        for(const auto* leaf:gunLeaves[i]){
            const auto box=convexQueryBounds(support,leaf,pose);
            if(!box.valid)return early("gun-bounds");
            gunBounds[i].push_back(box);
        }
    }
    // This search translates the root only. Reuse exact initial support
    // bounds under translation; no cached result survives this call.
    std::vector<SolidBounds> initialHandBounds;
    for(const auto* leaf:handLeaves){
        const auto box=convexQueryBounds(support,leaf,initial.pose);
        if(!box.valid)return early("hand-bounds");
        initialHandBounds.push_back(box);
    }
    struct Costs {uint64_t depth=0,world=0;unsigned depthCalls=0,worldCalls=0;bool trace=false;
        ~Costs(){if(trace)log("Release cost542: depthMs=%llu worldMs=%llu depthCalls=%u worldCalls=%u",depth,world,depthCalls,worldCalls);}
    } costs;costs.trace=trace;
    const auto worldClear=[&](const Matrix& at){
        const auto begin=GetTickCount64();
        const auto result=queryNativeHandShapeInternal(hold.epoch,world,ammunition?originalShape:shape,at,side,0,&assembly);
        costs.world+=GetTickCount64()-begin;++costs.worldCalls;return result;
    };
    const auto depth=[&](const Matrix& pose,Vec3& normal,float rejectAbove=-1.f){
        const auto begin=GetTickCount64();
        struct End {Costs& costs;uint64_t begin;~End(){costs.depth+=GetTickCount64()-begin;++costs.depthCalls;}} end{costs,begin};
        float native[16];for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)native[r*4+c]=pose.m[c*4+r];
        float maximum=0;normal={};
        const auto offset=subtract(heldPosition(pose),heldPosition(initial.pose));
        for(size_t h=0;h<handLeaves.size();++h){
            const auto* handLeaf=handLeaves[h];auto box=initialHandBounds[h];
            box.minimum=heldAdd(box.minimum,offset);box.maximum=heldAdd(box.maximum,offset);
            for(unsigned i=0;i<partCount;++i)for(size_t k=0;k<gunLeaves[i].size();++k){
                const float gap=solidBoundsGap(box,gunBounds[i][k]);
                if(!std::isfinite(gap))return -1.f;
                if(gap>.0001f)continue;
                SlideContact contact;
                float d=slideDepth(world,handLeaf,native,gunLeaves[i][k],matrices[i],&contact);
                // Native zero-depth contact is still contact. Only the ammunition
                // clearance guard requires separation; preserve gun overlap policy.
                if(ammunition&&contact.touched&&d==0.f)d=.000001f;
                if(d<0||!std::isfinite(d))return -1.f;
                if(d>maximum){maximum=d;normal=contact.normal;}
                // Callers that only need rejection can stop at its first
                // witness. Never use a truncated maximum as a safe depth.
                if(rejectAbove>=0.f&&maximum>rejectAbove)return maximum;
            }
        }
        return maximum;
    };
    const auto reject=[&](const char* reason){
        if(trace)log("Weapon hand release535: side=%u rejected=%s",side,reason);
        return false;
    };
    // A releasing hand no longer qualifies for its own authored-grip exclusion.
    // Include the gun in the final query; only path checks ignore the initial
    // assembly overlap, which is checked independently for decreasing depth.
    Matrix trial=initial.pose;Vec3 normal;
    float overlap=depth(trial,normal);
    if(overlap<0)return reject("initial-depth");
    if(overlap>0){
        if(!unit(normal))return reject("normal");
        Vec3 radial{};
        if(openPump&&!gunBounds[3].empty()){
            Vec3 lo=gunBounds[3][0].minimum,hi=gunBounds[3][0].maximum;
            for(const auto& b:gunBounds[3]){
                lo={std::min(lo.x,b.minimum.x),std::min(lo.y,b.minimum.y),std::min(lo.z,b.minimum.z)};
                hi={std::max(hi.x,b.maximum.x),std::max(hi.y,b.maximum.y),std::max(hi.z,b.maximum.z)};
            }
            radial=subtract(heldPosition(initial.pose),heldScale(heldAdd(lo,hi),.5f));
            Vec3 bore{matrices[gun->frame][0],matrices[gun->frame][1],matrices[gun->frame][2]};
            if(unit(bore))radial=subtract(radial,heldScale(bore,dot(radial,bore)));
        }
        Vec3 directions[10]{radial,heldScale(radial,-1.f),normal,heldScale(normal,-1.f),
            {trial.m[0],trial.m[4],trial.m[8]}, {-trial.m[0],-trial.m[4],-trial.m[8]},
            {trial.m[1],trial.m[5],trial.m[9]}, {-trial.m[1],-trial.m[5],-trial.m[9]},
            {trial.m[2],trial.m[6],trial.m[10]}, {-trial.m[2],-trial.m[6],-trial.m[10]}};
        const auto translated=[&](Vec3 direction,float distance){
            Matrix at=initial.pose;const auto delta=heldScale(direction,distance);
            at.m[3]+=delta.x;at.m[7]+=delta.y;at.m[11]+=delta.z;return at;
        };
        bool found=false;
        // The free pump-hand's outward palm axis is a search hint only.
        // Test it first; every endpoint and swept sample still needs the
        // same exact clearance checks. Keep every previous fallback ray.
        const unsigned pumpOrder[10]{9,4,0,1,2,3,5,6,7,8};
        for(unsigned candidate=0;candidate<10;++candidate){
            if(openPump&&GetTickCount64()-started>=40)return reject("bounded-pump-search");
            const unsigned rayID=openPump?pumpOrder[candidate]:candidate;
            auto direction=directions[rayID];
            if(!unit(direction))continue;
            const auto rayStart=GetTickCount64();const auto callsStart=costs.depthCalls;
            Vec3 ignored;float low=0,high=.08f;
            if(depth(translated(direction,high),ignored,0.f)!=0.f){
                if(trace)log("Release ray552: side=%u ray=%u endpoint=blocked ms=%llu queries=%u",side,rayID,GetTickCount64()-rayStart,costs.depthCalls-callsStart);
                continue;
            }
            // Find a short clear endpoint on this ray. The following sweep
            // separately rejects any non-monotone crossing or world obstacle.
            for(unsigned search=0;search<6;++search){
                const float mid=(low+high)*.5f;const auto d=depth(translated(direction,mid),ignored,0.f);
                if(d<0)return reject("ray-depth");
                if(d>0)low=mid;else high=mid;
            }
            bool clear=true;float previous=overlap;
            const unsigned samples=static_cast<unsigned>(std::ceil(high/.002f));
            for(unsigned sample=1;sample<=samples;++sample){
                if(openPump&&GetTickCount64()-started>=40)return reject("bounded-pump-search");
                const Matrix at=translated(direction,high*float(sample)/samples);
                const auto d=depth(at,ignored,previous+.00005f);
                if(d<0||d>previous+.00005f||worldClear(at)!=ShapeQuery::Clear){clear=false;break;}
                previous=d;
            }
            if(trace)log("Release ray552: side=%u ray=%u clear=%d distance=%g ms=%llu queries=%u",side,rayID,clear,high,GetTickCount64()-rayStart,costs.depthCalls-callsStart);
            if(clear){trial=translated(direction,high);overlap=0;found=true;break;}
        }
        if(!found)return reject("no-outward-ray");
    }
    // All actual gun leaf pairs were tested above with zero positive depth.
    // HPL 0x72eb60 returns true even when every Newton depth was zero; a
    // second boolean gun query is therefore not a penetration test. Retain
    // full world clearance excluding only the independently checked assembly.
    const auto full=worldClear(trial);
    if(full!=ShapeQuery::Clear){
        if(trace)log("Release final541: side=%u depth=%g world=%u",side,overlap,unsigned(full));
        return reject("world-clearance");
    }
    const float moved=heldLength(subtract(heldPosition(trial),heldPosition(initial.pose)));
    if(moved>0||openPump){
        HandBodyState separated=initial;separated.pose=trial;separated.velocity={};separated.omega={};
        if(!handJoints[side].relocateReleased(separated))return reject("native-transform");
        if(openPump){
            const auto installed=installHandArticulation(*lease,side,appliedFits[side],separated,releasedLocal,false);
            if(installed!=GunIndexCommit::Staged&&installed!=GunIndexCommit::Ready){
                handJoints[side].relocateReleased(initial);return reject("release-articulation");
            }
        }
        if(ammunition)handReleaseOffsets[side]={hold.epoch,hold.world,hold.hand,
            subtract(heldPosition(trial),heldPosition(handRequests[side].target))};
        targetHistory[side].reset();handIdle[side].reset();contactVisual[side].reset();
        invalidateContacts(field<void*>(world,0x240));
    }
    if(trace)log("Weapon hand release535: side=%u clear=1 distance=%g",side,moved);
    return true;
}
