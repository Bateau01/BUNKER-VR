// SPDX-License-Identifier: GPL-3.0-or-later
// Actual native HPL private-world fixture. Tracking targets are synthetic;
// after initial body creation no body pose/velocity is assigned by the test.
bool verifyPrivateHandPair204(uint64_t epoch,void* world,unsigned cycle){
    if(!privateWorldActive||bodyLeases.at(0)||bodyLeases.at(1))return false;
    const unsigned family=(cycle%4)/2,moving=cycle%2;
    const auto shapesBefore=field<uint64_t>(world,0x18),bodiesBefore=field<uint64_t>(world,0x28);
    const auto rawBefore=bodyCount(field<void*>(world,0x240));
    uint64_t tickets[2]{};Matrix start[2],local[2][19];
    struct Cleanup {uint64_t* tickets;~Cleanup(){for(unsigned s=0;s<2;++s)if(tickets[s])releaseNativeHandBody(tickets[s]);}} cleanup{tickets};
    auto reject=[&](const char* reason){log("Native private hand pair204: cycle=%u failed=%s",cycle,reason);return false;};
    if(!beginNativePlayerBodies(epoch,world,0)||!endNativePlayerBodies(epoch))return reject("player-body-publication");
    for(unsigned side=0;side<2;++side){
        float curls[5]{};if(!freeHandPose(side,curls,local[side]))return reject("pose");
        const auto* points=nativeHandLandmarks[side];Matrix palm;
        if(!palmFrame(points[0],points[1],points[2],points[3],palm))return reject("palm-frame");
        Matrix facing=identity();facing.m[0]=0;facing.m[2]=side?-1.f:1.f;facing.m[8]=side?1.f:-1.f;facing.m[10]=0;
        start[side]=multiply(facing,inverseRigid(palm));start[side].m[3]+=side?.15f:-.15f;
        tickets[side]=createNativeHandBody(epoch,family*2+side,world,local[side],start[side]);
        if(!tickets[side])return reject("create");
    }
    worldUpdate(world,1.f/60);
    for(unsigned side=0;side<2;++side){HandIdleInput request;request.tracked=true;request.target=start[side];
        if(!driveNativeHandBody(tickets[side],request,HandServoMode::Free)||!setNativeHandBodyContacts(tickets[side],true))return reject("enable");}
    const auto* left=bodyLeases.find(tickets[0]);const auto* right=bodyLeases.find(tickets[1]);
    if(!left||!right||!left->warmed||!right->warmed)return reject("warm");
    auto* leftBody=reinterpret_cast<void*>(left->body);auto* rightBody=reinterpret_cast<void*>(right->body);
    auto* leftRaw=field<void*>(leftBody,0x2b8);auto* rightRaw=field<void*>(rightBody,0x2b8);
    const bool pair=originalOverlap(nullptr,leftRaw,rightRaw,0)!=0&&handOverlap(nullptr,leftRaw,rightRaw,0)!=0&&handOverlap(nullptr,rightRaw,leftRaw,0)!=0;
    if(!pair)return reject("pair-filter");
    auto* leftShape=field<void*>(leftBody,0x130);auto* rightShape=field<void*>(rightBody,0x130);
    const bool ownClear=queryNativeHandShape(epoch,world,leftShape,start[0],0)==ShapeQuery::Clear&&queryNativeHandShape(epoch,world,rightShape,start[1],1)==ShapeQuery::Clear;
    const bool peerHit=queryNativeHandShape(epoch,world,leftShape,start[1],0)==ShapeQuery::Hit&&queryNativeHandShape(epoch,world,rightShape,start[0],1)==ShapeQuery::Hit;
    if(!ownClear||!peerHit)return reject("own-peer-query");
    if(!setNativeHandBodyContacts(tickets[1],false))return reject("disable");
    const bool disabled=handOverlap(nullptr,leftRaw,rightRaw,0)==0&&queryNativeHandShape(epoch,world,leftShape,start[1],0)==ShapeQuery::Clear;
    if(!setNativeHandBodyContacts(tickets[1],true)||!disabled||handOverlap(nullptr,leftRaw,rightRaw,0)==0)return reject("native-flags");
    unsigned touching=0;float minimumGap=1,maximumSpeed=0;HandBodyState actual[2];
    for(unsigned step=0;step<300;++step){
        setNativeHandDisplayTime(4000000000ll+int64_t(step)*16666667ll);
        for(unsigned side=0;side<2;++side){
            HandIdleInput request;request.tracked=true;request.target=start[side];
            if(side==moving){const float t=std::min(1.f,float(step)/90.f);request.target.m[3]+=(side?-.29f:.29f)*t;}
            if(!driveNativeHandBody(tickets[side],request,HandServoMode::Free))return reject("drive");
        }
        worldUpdate(world,1.f/60);
        for(unsigned side=0;side<2;++side){Matrix fingers[19];bool warmed=false;if(!readNativeHandBody(tickets[side],actual[side],fingers,warmed)||!warmed)return reject("snapshot");
            maximumSpeed=std::max(maximumSpeed,std::sqrt(dot(actual[side].velocity,actual[side].velocity)));}
        const float gap=actual[1].pose.m[3]-actual[0].pose.m[3];minimumGap=std::min(minimumGap,gap);
        if(handJoints[0].hasContact()&&handJoints[1].hasContact())++touching;
        if(!std::isfinite(gap)||gap<=0||maximumSpeed>8)return reject("crossed-or-unstable");
    }
    if(touching<60)return reject("missing-sustained-contact");
    // Withdrawal must restore independent motion, without changing collision
    // flags or moving either body directly to its expected result.
    for(unsigned step=0;step<120;++step){
        setNativeHandDisplayTime(10000000000ll+int64_t(step)*16666667ll);
        for(unsigned side=0;side<2;++side){HandIdleInput request;request.tracked=true;request.target=start[side];if(!driveNativeHandBody(tickets[side],request,HandServoMode::Free))return reject("withdraw-drive");}
        worldUpdate(world,1.f/60);
    }
    for(unsigned side=0;side<2;++side){Matrix fingers[19];bool warmed=false;
        if(!readNativeHandBody(tickets[side],actual[side],fingers,warmed)||!warmed||
           heldLength(subtract(heldPosition(actual[side].pose),heldPosition(start[side])))>.015f)return reject("withdraw-result");}
    unsigned recontact=0;
    for(unsigned step=0;step<120;++step){setNativeHandDisplayTime(13000000000ll+int64_t(step)*16666667ll);
        for(unsigned side=0;side<2;++side){HandIdleInput request;request.tracked=true;request.target=start[side];
            if(side==moving)request.target.m[3]+=(side?-.29f:.29f)*std::min(1.f,float(step)/30.f);
            if(!driveNativeHandBody(tickets[side],request,HandServoMode::Free))return reject("recontact-drive");}
        worldUpdate(world,1.f/60);if(handJoints[0].hasContact()&&handJoints[1].hasContact())++recontact;
    }
    if(recontact<8)return reject("recontact");
    const unsigned removed=1-moving;if(!releaseNativeHandBody(tickets[removed]))return reject("release");tickets[removed]=0;
    for(unsigned step=0;step<120;++step){setNativeHandDisplayTime(16000000000ll+int64_t(step)*16666667ll);
        HandIdleInput request;request.tracked=true;request.target=start[moving];request.target.m[3]+=(moving?-.34f:.34f);
        if(!driveNativeHandBody(tickets[moving],request,HandServoMode::Free))return reject("survivor-drive");worldUpdate(world,1.f/60);}
    Matrix finalFingers[19];bool finalWarm=false;HandBodyState finalBody;
    if(!readNativeHandBody(tickets[moving],finalBody,finalFingers,finalWarm)||!finalWarm||
       (moving?finalBody.pose.m[3]>=start[removed].m[3]:finalBody.pose.m[3]<=start[removed].m[3]))return reject("survivor-blocked");
    if(!releaseNativeHandBody(tickets[moving]))return reject("survivor-release");tickets[moving]=0;
    const bool balanced=field<uint64_t>(world,0x18)==shapesBefore&&field<uint64_t>(world,0x28)==bodiesBefore&&bodyCount(field<void*>(world,0x240))==rawBefore;
    log("Native private hand pair204: cycle=%u fit=%u moving=%u pairSymmetry=1 ownClear=1 peerHit=1 nativeDisable=1 contactSteps=%u minimumGap=%g maximumSpeed=%g withdrawal=1 recontact=%u survivor=1 balanced=%d passed=%d",
        cycle,family*2,moving,touching,minimumGap,maximumSpeed,recontact,balanced,balanced);
    return balanced;
}
