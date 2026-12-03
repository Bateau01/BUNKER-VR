// SPDX-License-Identifier: GPL-3.0-or-later
// Called only with fresh validated owner-thread native values, outside update.
void capturePrivateHandPair210(uint64_t epoch,unsigned side,uint64_t held,uint64_t hand,
    const HandBodyState& physical,const HandBodyState& peerPhysical,const Matrix& anchorCopy,
    const Matrix& object,const NewtonHandJoint::ContactPoints& contacts,unsigned count){
    static const bool enabled=[](){wchar_t flag[4]{};return GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",flag,4)==1&&flag[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_PAIR_CAPTURE210",flag,4)==1&&flag[0]==L'1';}();
    static unsigned serial=0;
    if(!enabled||serial>=6||side>=2||!privatePhysicalRoundSourceFrame()||physicsDepth||destructionDepth)return;
    const auto* peer=bodyLeases.find(bodyLeases.at(1-side));const auto& hold=gameplayHolds[side];
    if(!peer||peer->epoch!=epoch||peer->world!=hold.world||hold.body!=held||hold.hand!=hand||
       appliedFits[side]>=4||appliedFits[1-side]>=4)return;
    unsigned peerCount=0;for(unsigned i=0;i<count;++i)if(reinterpret_cast<uintptr_t>(bodyData(contacts[i].other))==peer->body)++peerCount;
    if(!peerCount)return;
    const unsigned kind=hold.inventoryTool==HandTool::RevolverRound?0:hold.inventoryTool==HandTool::ShotgunRound?1:2;
    Matrix model,request,nominal;const bool modelOK=kind<2&&readNativeHeldRoundModelPose(epoch,side,kind,model);
    const bool nominalOK=kind<2&&readPrivateRoundNominalTarget175(epoch,side,kind,request,nominal);
    if(!modelOK)return;
    const unsigned capture=++serial;
    log("Private pair210 begin: serial=%u epoch=%llu side=%u kind=%u held=%llu hand=%llu step=%llu fit=%u peerFit=%u contacts=%u model=1 nominal=%d",
        capture,static_cast<unsigned long long>(epoch),side,kind,static_cast<unsigned long long>(held),static_cast<unsigned long long>(hand),
        static_cast<unsigned long long>(handPhysicsSteps[side]),appliedFits[side],appliedFits[1-side],peerCount,nominalOK);
    const auto matrix=[&](const char* name,unsigned index,const Matrix& m){
        log("Private pair210 matrix: serial=%u name=%s index=%u [%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g]",capture,name,index,
            m.m[0],m.m[1],m.m[2],m.m[3],m.m[4],m.m[5],m.m[6],m.m[7],m.m[8],m.m[9],m.m[10],m.m[11],m.m[12],m.m[13],m.m[14],m.m[15]);};
    matrix("physical",0,physical.pose);matrix("peer",0,peerPhysical.pose);matrix("request",0,handRequests[side].target);
    matrix("peer-request",0,handRequests[1-side].target);matrix("anchor-hand-copy",0,anchorCopy);
    matrix("body",0,object);matrix("model",0,model);matrix("anchor-to-model",0,multiply(inverseRigid(anchorCopy),model));
    if(nominalOK){matrix("175-hand-request",0,request);matrix("175-model-target",0,nominal);}
    for(unsigned i=0;i<19;++i){matrix("applied",i,appliedLocal[side][i]);matrix("peer-applied",i,appliedLocal[1-side][i]);}
    unsigned point=0;for(unsigned i=0;i<count;++i)if(reinterpret_cast<uintptr_t>(bodyData(contacts[i].other))==peer->body){
        const auto& p=contacts[i];log("Private pair210 contact: serial=%u index=%u p=(%.9g,%.9g,%.9g) n=(%.9g,%.9g,%.9g)",capture,point++,p.position.x,p.position.y,p.position.z,p.normal.x,p.normal.y,p.normal.z);}
    log("Private pair210 end: serial=%u",capture);
}
