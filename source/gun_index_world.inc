// Owner-thread-only query, synchronous and value-scoped. No pose publication.
struct GunIndexWorldStats {unsigned bodies=0,leaves=0,primitivePairs=0,meshSamples=0;};
static int registeredIndexWeaponPart(void* world,const void* raw,void* wrapper,void* shape);
ShapeQuery queryGunIndexWorld(uint64_t epoch,void* world,unsigned fit,const Matrix& root,
    const Matrix (&first)[19],const Matrix (&last)[19],GunIndexWorldStats* statistics=nullptr) {
    int visitedType=-1;
    auto reject=[&](unsigned line){if(privatePhysicalRoundSourceFrame()){static unsigned previous=0;if(previous!=line){previous=line;log("Gun index geometry 425: line=%u type=%d",line,visitedType);}}return ShapeQuery::Invalid;};
    if(statistics)*statistics={};
    if(!nativeHandWorldReady(epoch,world)||grabIntent.busy()||!rigidMatrix(root)||
       field<uintptr_t>(world,0)!=imageBase+bvr::retail::physics_world_vtable)return reject(__LINE__);
    GunIndexSweep sweep;if(!sweep.initialize(fit,first,last))return reject(__LINE__);
    const unsigned side=fit%2;
    const bool trace=privatePhysicalRoundSourceFrame();
    const auto queryStart=GetTickCount64();
    const auto& hold=gameplayHolds[side];
    const auto* held=heldBodies.find(hold.body);
    const bool shotgun=held&&hold.epoch==epoch&&held->world==reinterpret_cast<uintptr_t>(world)&&
        nativeOwnedWeaponFrameKind(epoch,side,bodyLeases.at(side))==1;
    const bool authoredShotgun=shotgun&&shotgunTriggerStroke().index(side,first)>=0&&
        shotgunTriggerStroke().index(side,last)>=0;
    const auto module=GetModuleHandleW(L"Newton.dll");
    const auto closest=procedure<NewtonClosestPoint>(module,"NewtonCollisionClosestPoint");
    const auto treeFaces=procedure<NewtonTreeFaces>(module,"NewtonTreeCollisionGetVertexListIndexListInAABB");
    if(!closest||!treeFaces||!support||!scanBodies||!getBodyMatrix)return reject(__LINE__);
    struct Sample {Matrix frames[4];SolidBounds bounds[4];};Sample samples[129];
    unsigned joints[4]{},jointCount=0;
    for(unsigned j=0;j<19;++j)if(handJointDefinitions[side][j].finger==1){if(jointCount==4)return reject(__LINE__);joints[jointCount++]=j;}
    if(jointCount!=4)return reject(__LINE__);
    float radii[4]{},heights[4]{};
    float lower[4]{1e10f,1e10f,1e10f,0},upper[4]{-1e10f,-1e10f,-1e10f,0};
    for(unsigned step=0;step<=sweep.steps();++step){
        Matrix local[19];HandCollisionPose pose;
        if(!sweep.sample(float(step)/sweep.steps(),local,pose))return reject(__LINE__);
        for(unsigned k=0;k<4;++k){
            Matrix frame;float radius=0,height=0;
            if(!sweep.capsule(joints[k],pose,frame,radius,height))return reject(__LINE__);
            if(step&&(radius!=radii[k]||height!=heights[k]))return reject(__LINE__);
            radii[k]=radius;heights[k]=height;auto& sample=samples[step].frames[k];sample=multiply(root,frame);
            const float half=std::max(height*.5f-radius,0.f);
            float lo[3],hi[3];
            for(unsigned a=0;a<3;++a){
                const float reach=std::fabs(sample.m[a*4])*half+radius+.0001f;
                lo[a]=sample.m[a*4+3]-reach;hi[a]=sample.m[a*4+3]+reach;
                lower[a]=std::min(lower[a],lo[a]);upper[a]=std::max(upper[a],hi[a]);
            }
            samples[step].bounds[k]={{lo[0],lo[1],lo[2]},{hi[0],hi[1],hi[2]},true};
        }
    }
    ShapeQueryBodies scan;scanBodies(field<void*>(world,0x240),lower,upper,ShapeQueryBodies::collect,&scan);
    if(scan.incomplete)return reject(__LINE__);
    GunIndexWorldStats stats;stats.bodies=scan.count;
    struct Shapes {
        void* world;void* values[4]{};
        ~Shapes(){for(auto* shape:values)if(shape)reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape)(world,shape);}
    } shapes{world};
    const auto unit=identity();
    for(unsigned k=0;k<4;++k){shapes.values[k]=createFittedCapsule229(world,radii[k],heights[k],&unit);if(!shapes.values[k])return reject(__LINE__);}
    auto finish=[&](ShapeQuery result){
        if(statistics)*statistics=stats;
        if(trace&&shotgun&&GetTickCount64()-queryStart>=24){
            static unsigned reports=0;
            if(reports++<12)log("Shotgun trigger sweep timing: ms=%llu pairs=%u leaves=%u steps=%u",
                static_cast<unsigned long long>(GetTickCount64()-queryStart),stats.primitivePairs,stats.leaves,sweep.steps());
        }
        return result;
    };
    for(unsigned i=0;i<scan.count;++i){
        const auto* raw=scan.bodies[i];auto* body=bodyData(raw);
        if(!body||!worldContains(world,0x20,reinterpret_cast<uintptr_t>(body))||field<void*>(body,0x128)!=world||field<void*>(body,0x2c0)!=field<void*>(world,0x240)||field<void*>(body,0x2b8)!=raw)return finish(reject(__LINE__));
        // This scoped articulation query includes the opposite physical hand;
        // general native hand-vs-hand filtering remains unchanged.
        if(handWrapper(body)){
            const auto* own=bodyLeases.find(bodyLeases.at(side));
            if((own&&own->body==reinterpret_cast<uintptr_t>(body))||!field<unsigned char>(body,0x2b0))continue;
            if(readyRevolverHand(side)||readyRevolverHand(1-side))continue;
        }else if(excludedHandPair(raw,body,side))continue;
        auto* shape=field<void*>(body,0x130);
        float native[16]{};getBodyMatrix(raw,native);Matrix bodyPose;
        for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)bodyPose.m[r*4+c]=native[c*4+r];
        if(!rigidMatrix(bodyPose)||!shape)return finish(reject(__LINE__));
        const int weaponPart=registeredIndexWeaponPart(world,raw,body,shape);
        // The captured native idle grip intersects the receiver at rest. The
        // native stroke intentionally meets its own trigger. This exception is
        // only for the firing index and this registered, currently held gun.
        if(authoredShotgun&&(weaponPart==7||weaponPart==8)&&
           (held->wrapper==reinterpret_cast<uintptr_t>(body)||
            weaponCollisionGroups247.same(held->wrapper,reinterpret_cast<uintptr_t>(body))))continue;
        if(weaponPart>=0&&field<int>(shape,0x1c)==7){
            // The physical gun factory owns a flat compound of convex children.
            // Test the swept finger against the actual leaves within its bounds.
            const auto beginChild=field<uintptr_t>(shape,0x128),end=field<uintptr_t>(shape,0x130);
            if(!beginChild||end<=beginChild||end>field<uintptr_t>(shape,0x138)||
               (end-beginChild)%sizeof(void*)||(end-beginChild)/sizeof(void*)>4096)return finish(reject(__LINE__));
            const auto localSweep=transformSolidBounds({lower[0],lower[1],lower[2]},
                {upper[0],upper[1],upper[2]},inverseRigid(bodyPose));
            if(!localSweep.valid)return finish(reject(__LINE__));
            for(auto at=beginChild;at<end;at+=sizeof(void*)){
                auto* child=*reinterpret_cast<void**>(at);
                if(!child||field<void*>(child,0x68)!=world||field<int>(child,0x1c)<1||
                   field<int>(child,0x1c)>5)return finish(reject(__LINE__));
                auto* convex=field<void*>(child,0x118);
                if(!convex)return finish(reject(__LINE__));
                bool clear=false;
                for(unsigned axis=0;axis<3&&!clear;++axis){
                    float direction[4]{},point[4]{};
                    direction[axis]=1;support(convex,direction,point);
                    const float high=point[axis];direction[axis]=-1;support(convex,direction,point);
                    const float low=point[axis];
                    if(!std::isfinite(high)||!std::isfinite(low)||high<low)return finish(reject(__LINE__));
                    const float minimum[3]{localSweep.minimum.x,localSweep.minimum.y,localSweep.minimum.z};
                    const float maximum[3]{localSweep.maximum.x,localSweep.maximum.y,localSweep.maximum.z};
                    clear=high+.001f<minimum[axis]||low-.001f>maximum[axis];
                }
                if(clear)continue;
                ++stats.leaves;
                const auto bounds=convexQueryBounds(support,convex,bodyPose);
                for(unsigned step=0;step<=sweep.steps();++step)for(unsigned k=0;k<4;++k){
                    if(bounds.valid&&solidBoundsGap(samples[step].bounds[k],bounds)>.002f)continue;
                    if(++stats.primitivePairs>32768)return finish(reject(__LINE__));
                    const auto result=fittedConvexSeparation229(closest,support,world,shapes.values[k],
                        samples[step].frames[k],convex,bodyPose);
                    if(result!=ShapeQuery::Clear){
                        if(trace){static unsigned reports=0;const bool moving=std::memcmp(first,last,sizeof(first))!=0;if(reports<8||(moving&&reports<24)){++reports;log("Gun finger contact 427: part=%d child=%u joint=%u sample=%u steps=%u moving=%d result=%u",weaponPart,unsigned((at-beginChild)/sizeof(void*)),joints[k],step,sweep.steps(),moving,unsigned(result));}}
                        return finish(result);
                    }
                }
            }
            continue;
        }
        void* pending[128]{shape};unsigned count=1;void* visited[128]{};unsigned seen=0;
        while(count){
            auto* leaf=pending[--count];
            // No borrowed shape is dereferenced until current-world membership
            // is established. No engine/script/physics callbacks span this walk.
            if(!worldContains(world,0x10,reinterpret_cast<uintptr_t>(leaf))||field<void*>(leaf,0x68)!=world||!field<void*>(leaf,0x118)||seen==128)return finish(reject(__LINE__));
            for(unsigned j=0;j<seen;++j)if(visited[j]==leaf)return finish(reject(__LINE__));
            visited[seen++]=leaf;
            const int type=field<int>(leaf,0x1c);visitedType=type;
            if(type==7){
                Matrix offset;std::memcpy(&offset,static_cast<char*>(leaf)+0x20,sizeof(offset));
                if(!rigidMatrix(offset))return finish(reject(__LINE__));
                for(unsigned j=0;j<16;++j)if(std::fabs(offset.m[j]-unit.m[j])>1e-6f)return finish(reject(__LINE__));
                const auto begin=field<uintptr_t>(leaf,0x128),end=field<uintptr_t>(leaf,0x130),capacity=field<uintptr_t>(leaf,0x138);
                if(!begin||end<=begin||end>capacity||(end-begin)%sizeof(void*)||(end-begin)/sizeof(void*)>128-count)return finish(reject(__LINE__));
                for(auto at=begin;at<end;at+=sizeof(void*)){void* child=nullptr;std::memcpy(&child,reinterpret_cast<void*>(at),sizeof(child));pending[count++]=child;}
                continue;
            }
            ++stats.leaves;
            if(type>=1&&type<=4){
                auto* convex=field<void*>(leaf,0x118);
                const auto box=convexQueryBounds(support,convex,bodyPose);
                for(unsigned step=0;step<=sweep.steps();++step)for(unsigned k=0;k<4;++k){
                    // In particular, the pump hand contains many disjoint
                    // finger shapes. Keep nearby leaves in the Newton query.
                    if(box.valid&&solidBoundsGap(samples[step].bounds[k],box)>.002f)continue;
                    if(++stats.primitivePairs>32768)return finish(reject(__LINE__));
                    const auto result=fittedConvexSeparation229(closest,support,world,shapes.values[k],samples[step].frames[k],convex,bodyPose);
                    if(result!=ShapeQuery::Clear)return finish(result==ShapeQuery::Invalid?reject(__LINE__):result);
                }
            }else if(type==6){
                // Audited HPL mesh factories create an identity collision
                // offset. Reject an unverified changed offset rather than
                // querying triangle vertices in an assumed space.
                Matrix offset;std::memcpy(&offset,static_cast<char*>(leaf)+0x20,sizeof(offset));
                if(!rigidMatrix(offset))return finish(reject(__LINE__));
                for(unsigned j=0;j<16;++j)if(std::fabs(offset.m[j]-unit.m[j])>1e-6f)return finish(reject(__LINE__));
                const auto inverse=inverseRigid(bodyPose);Vec3 lo{1e10f,1e10f,1e10f},hi{-1e10f,-1e10f,-1e10f};
                for(unsigned corner=0;corner<8;++corner){const auto p=transform(inverse,{corner&1?upper[0]:lower[0],corner&2?upper[1]:lower[1],corner&4?upper[2]:lower[2]});
                    lo.x=std::min(lo.x,p.x);lo.y=std::min(lo.y,p.y);lo.z=std::min(lo.z,p.z);hi.x=std::max(hi.x,p.x);hi.y=std::max(hi.y,p.y);hi.z=std::max(hi.z,p.z);}
                NativeTreeTriangles<> triangles;
                if(!triangles.read(treeFaces,field<void*>(leaf,0x118),lo,hi))return finish(reject(__LINE__));
                for(unsigned step=0;step<=sweep.steps();++step)for(unsigned k=0;k<4;++k){
                    if(++stats.meshSamples>32768)return finish(reject(__LINE__));
                    const auto result=triangles.fittedCapsule229(multiply(inverse,samples[step].frames[k]),radii[k],heights[k]);
                    if(result!=ShapeQuery::Clear)return finish(result==ShapeQuery::Invalid?reject(__LINE__):result);
                }
            }else return finish(reject(__LINE__));
        }
    }
    return finish(ShapeQuery::Clear);
}
