// Read-only diagnostic. Call only after current-world/lease checks in the
// private route API. No engine reference leaves this owner-thread call.
static int capturePrivateHandGeometry228(uint64_t epoch,unsigned side,uint64_t ownID,uint64_t peerID,
    void* world,void* shape,void* peerShape,void* peerBody,const HandBodyState& own,const HandBodyState& peer,
    bool requireContact) {
    static const bool enabled=[](){wchar_t flag[4]{};return
        GetEnvironmentVariableW(L"BUNKER_VR_HAND_GEOMETRY228",flag,4)==1&&flag[0]==L'1';}();
    if(!enabled)return -1;
    struct Remember {uint64_t epoch=0,own=0,peer=0;bool contract=false,contact=false;};
    static Remember remembered;static unsigned captures=0,rejections=0;
    if(remembered.epoch!=epoch||remembered.own!=ownID||remembered.peer!=peerID)remembered={epoch,ownID,peerID};
    if(requireContact?remembered.contact:remembered.contract)return 1;
    const auto reject=[&](const char* reason){
        if(rejections++<8)log("Native hand geometry228 rejected: reason=%s side=%u contactRequired=%d",reason,side,requireContact);
        return -1;
    };
    if(captures>=2)return reject("capture-budget");
    NativeHandTouch touches[128];unsigned count=0;Vec3 contact{},normal{};bool peerContact=false;
    if(readNativeHandTouches(ownID,nativeHandPhysicsStep(ownID),touches,count))
        for(unsigned i=0;i<count;++i)if(touches[i].body==peerBody){contact=touches[i].position;normal=touches[i].normal;peerContact=true;break;}
    if(requireContact&&!peerContact)return 0;
    if(!finite(contact)||!finite(normal))return reject("nonfinite-contact");
    struct Primitive {int type=0;Vec3 size{};Matrix offset{};};
    struct Values {Matrix roots[2];Primitive parts[2][fittedHandPartCapacity229];unsigned counts[2]{};uint64_t steps[2];};
    Values values{};values.roots[0]=own.pose;values.roots[1]=peer.pose;
    values.steps[0]=nativeHandPhysicsStep(ownID);values.steps[1]=nativeHandPhysicsStep(peerID);
    void* roots[2]{shape,peerShape};
    for(unsigned h=0;h<2;++h){
        auto* root=roots[h];
        if(!worldContains(world,0x10,reinterpret_cast<uintptr_t>(root))||field<void*>(root,0x68)!=world||field<int>(root,0x1c)!=7)return reject("current-compound");
        Matrix rootOffset;std::memcpy(&rootOffset,static_cast<unsigned char*>(root)+0x20,sizeof(rootOffset));
        for(unsigned i=0;i<16;++i)if(!std::isfinite(rootOffset.m[i])||std::abs(rootOffset.m[i]-identity().m[i])>1e-6f)return reject("unexpected-compound-offset");
        const auto begin=field<uintptr_t>(root,0x128),end=field<uintptr_t>(root,0x130),capacity=field<uintptr_t>(root,0x138);
        if(!begin||end<begin||end>capacity||(end-begin)%sizeof(void*)||end-begin<24*sizeof(void*)||end-begin>fittedHandPartCapacity229*sizeof(void*))return reject("owned-child-vector");
        values.counts[h]=unsigned((end-begin)/sizeof(void*));
        for(unsigned i=0;i<values.counts[h];++i){
            auto* child=reinterpret_cast<void**>(begin)[i];
            if(!child||!worldContains(world,0x10,reinterpret_cast<uintptr_t>(child))||field<void*>(child,0x68)!=world||!field<void*>(child,0x118))return reject("current-child-membership");
            auto& out=values.parts[h][i];out.type=field<int>(child,0x1c);
            if(i<5?out.type!=1:(out.type<2||out.type>4))return reject("hand-primitive-order");
            // Actual Bunker getters230cc0/055170/5f1ff0 independently confirm
            // size+10h, local offset+20h and type+1ch; never call its broken
            // GetSubShapeNum script binding (indexed virtual38h, not count40h).
            std::memcpy(&out.size,static_cast<unsigned char*>(child)+0x10,sizeof(out.size));
            std::memcpy(&out.offset,static_cast<unsigned char*>(child)+0x20,sizeof(out.offset));
            if(!finite(out.size)||out.size.x<=0||out.size.y<=0||(out.type==1&&out.size.z<=0)||!rigidMatrix(out.offset))return reject("primitive-value-contract");
        }
    }
    // All pointer reads finish before emission. Only immutable copied values,
    // epoch and monotonic lease IDs reach this bounded diagnostic output.
    const unsigned serial=++captures;
    log("Native hand geometry228: capture=%u mode=%s epoch=%llu ownSide=%u ownParts=%u peerParts=%u ownTicket=%llu peerTicket=%llu stepOwn=%llu stepPeer=%llu peerContact=%d point=(%.9g,%.9g,%.9g) normal=(%.9g,%.9g,%.9g)",
        serial,requireContact?"contact":"contract",static_cast<unsigned long long>(epoch),side,values.counts[0],values.counts[1],static_cast<unsigned long long>(ownID),static_cast<unsigned long long>(peerID),
        static_cast<unsigned long long>(values.steps[0]),static_cast<unsigned long long>(values.steps[1]),peerContact,contact.x,contact.y,contact.z,normal.x,normal.y,normal.z);
    const auto matrix=[&](unsigned h,int child,const Matrix& m){
        log("Native hand geometry matrix228: capture=%u side=%u child=%d [%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g;%.9g,%.9g,%.9g,%.9g]",
            serial,h?1-side:side,child,m.m[0],m.m[1],m.m[2],m.m[3],m.m[4],m.m[5],m.m[6],m.m[7],m.m[8],m.m[9],m.m[10],m.m[11],m.m[12],m.m[13],m.m[14],m.m[15]);
    };
    for(unsigned h=0;h<2;++h){
        matrix(h,-1,values.roots[h]);
        for(unsigned i=0;i<values.counts[h];++i){const auto& p=values.parts[h][i];
            log("Native hand geometry primitive228: capture=%u side=%u child=%u type=%d size=(%.9g,%.9g,%.9g)",serial,h?1-side:side,i,p.type,p.size.x,p.size.y,p.size.z);
            matrix(h,int(i),p.offset);
        }
    }
    if(requireContact)remembered.contact=true;else remembered.contract=true;
    return 1;
}
