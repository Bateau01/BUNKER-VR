// Native-engine diagnostic only, called by the existing private hand suite.
static bool verifyFittedCapsules229(void* world,unsigned fitIndex){
    if(fitIndex==0&&!verifyCapturedHandContact229(world))return false;
    const auto before=field<uint64_t>(world,0x18);
    const auto destroy=reinterpret_cast<DestroyShape>(imageBase+bvr::retail::physics_destroy_shape);
    unsigned samples=0;float worst=0;bool valid=true;
    for(unsigned poseIndex=0;poseIndex<3&&valid;++poseIndex){
        float curls[5];for(auto& c:curls)c=poseIndex*.5f;
        Matrix local[19];HandCollisionPose pose;
        if(!freeHandPose(fitIndex%2,curls,local)||!handCollisionPose(fitIndex,local,pose))return false;
        for(unsigned i=0;i<19&&valid;++i)for(float margin:{0.f,.0025f}){
            if(!valid)break;
            const auto& link=metricHandFits[fitIndex].fingers[i];
            const float radius=link.radius+margin,height=link.height+2*margin;
            void* parts[3]{};unsigned made=0;
            valid=appendFittedCapsule229(world,radius,height,pose.fingers[i],parts,made,3);
            const auto& frame=pose.fingers[i];
            const Vec3 centre{frame.m[3],frame.m[7],frame.m[11]},axis{frame.m[0],frame.m[4],frame.m[8]};
            for(int x=-1;x<=1&&valid;++x)for(int y=-1;y<=1&&valid;++y)for(int z=-1;z<=1&&valid;++z){
                Vec3 n{float(x),float(y),float(z)};if(!unit(n))continue;
                float actual=-INFINITY,direction[4]{n.x,n.y,n.z,0};
                for(unsigned p=0;p<made;++p){
                    float vertex[4]{};support(field<void*>(parts[p],0x118),direction,vertex);
                    if(!std::isfinite(vertex[0])||!std::isfinite(vertex[1])||!std::isfinite(vertex[2])){valid=false;break;}
                    actual=std::max(actual,vertex[0]*n.x+vertex[1]*n.y+vertex[2]*n.z);
                }
                const float expected=dot(centre,n)+radius+std::max(height*.5f-radius,0.f)*std::fabs(dot(axis,n));
                worst=std::max(worst,std::fabs(actual-expected));++samples;
                valid=valid&&std::fabs(actual-expected)<.00002f;
            }
            for(unsigned p=0;p<made;++p)destroy(world,parts[p]);
        }
    }
    const bool balanced=field<uint64_t>(world,0x18)==before;
    log("Native fitted capsule229: fit=%u supportSamples=%u maximumError=%g balanced=%d passed=%d",fitIndex,samples,worst,balanced,valid&&balanced);
    return valid&&balanced&&samples==3*19*2*26;
}
