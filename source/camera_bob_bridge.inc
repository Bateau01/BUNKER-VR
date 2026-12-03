// Included inside the script bridge. All native references are borrowed only
// during the synchronous player-body animation callback, on the engine thread.
unsigned cameraBobPreference=0;
// Private fixture clock. No timer, logging or native-object access on the
// production callback path; callers must explicitly opt into this diagnostic.
uint64_t cameraBobPrivateClock() {
    if(!allowed()||!currentExecution)return 0;
    static const bool enabled=[](){wchar_t value[4]{};return
        GetEnvironmentVariableW(L"BUNKER_VR_PRIVATE_BOB_TIMING",value,4)==1&&value[0]==L'1';}();
    if(!enabled)return 0;
    LARGE_INTEGER counter{},frequency{};
    if(!QueryPerformanceCounter(&counter)||!QueryPerformanceFrequency(&frequency)||frequency.QuadPart<=0)return 0;
    return uint64_t(counter.QuadPart/frequency.QuadPart)*1000000ull+
        uint64_t((counter.QuadPart%frequency.QuadPart)*1000000ll/frequency.QuadPart);
}
// R18f (1180 #4, bob history): Bunker blends animation layers in GROUPS
// (FUN_1403370d0): consecutive states with the same group name (std::string at
// state+0xb8) sum their weighted quaternions and translations; at each group
// change the bones are finalised (FUN_140317060): the group's rotation is
// normalised, slerped from identity when the group's total weight is < 0.999,
// and pre-multiplied onto the bone (FUN_140324430, Hamilton group*current).
// Translations add over every layer. A held item's tool_*_idle is its own group
// on top of the locomotion group, so the single-group neutral (weights summing
// to one) rejected every frame while an item was held.
constexpr unsigned cameraBobMaxGroups=6;
struct CameraBobBuild {
    uint64_t epoch=0;
    bool valid=false;
    unsigned bones=0;
    unsigned postureMask=0;
    CameraPoseBlend pose[7];
    unsigned groups=0;
    uint64_t groupKey[cameraBobMaxGroups]{};
    float groupWeight[cameraBobMaxGroups]{};
    unsigned groupPosture[cameraBobMaxGroups]{};
    CameraPoseBlend groupPose[cameraBobMaxGroups][7];
    Matrix actual=identity(),neutral=identity();
} cameraBobBuild;
// FNV-1a of the state's native group name (MSVC std::string at +0xb8).
uint64_t cameraBobGroupKey(void* state){
    const auto size=nativeRead<uint64_t>(state,0xb8+0x10),capacity=nativeRead<uint64_t>(state,0xb8+0x18);
    if(size>256||capacity<size)return 0;
    const char* data=capacity>15?nativeRead<const char*>(state,0xb8):reinterpret_cast<const char*>(static_cast<char*>(state)+0xb8);
    if(!data&&size)return 0;
    uint64_t hash=0xcbf29ce484222325ull;
    for(uint64_t i=0;i<size;++i){hash^=static_cast<unsigned char>(data[i]);hash*=0x100000001b3ull;}
    return hash^(size<<56);
}
inline Quat cameraBobQuatMultiply(const Quat& a,const Quat& b){
    return {a.x*b.w+a.w*b.x+a.y*b.z-a.z*b.y, a.y*b.w+a.w*b.y+a.z*b.x-a.x*b.z,
            a.z*b.w+a.w*b.z+a.x*b.y-a.y*b.x, a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
// The counterfactual local pose of rig bone `index` composed group by group as
// the native finaliser does. Pure-neutral groups (a single reference posture)
// keep the existing fade rule: their translation is divided by their weight.
bool cameraBobGroupedLocal(const CameraBobBuild& b,unsigned index,const Matrix& bind,const Matrix& pre,Matrix& result){
    Quat q{0,0,0,1};Vec3 t{};bool any=false;
    for(unsigned g=0;g<b.groups;++g){
        const auto& p=b.groupPose[g][index];
        if(!(p.weight>0))continue;
        Vec3 gt=p.translation;
        const unsigned mask=b.groupPosture[g];
        if((mask==1u||mask==2u)&&p.weight<1.f){gt.x/=p.weight;gt.y/=p.weight;gt.z/=p.weight;}
        t.x+=gt.x;t.y+=gt.y;t.z+=gt.z;
        Quat r=p.rotation;
        if(!normalizeAnimationQuat(r))continue;
        const float gw=std::min(b.groupWeight[g],1.f);
        if(gw<.999f){r={r.x*gw,r.y*gw,r.z*gw,(1.f-gw)+r.w*gw};if(!normalizeAnimationQuat(r))return false;}
        q=cameraBobQuatMultiply(r,q);any=true;
    }
    if(!any||!normalizeAnimationQuat(q)||!finite(t))return false;
    return applyNativeAnimation(multiply(bind,pre),{t,q},result);
}
struct CameraBobValue {uint64_t epoch=0,tick=0;Vec3 delta{};bool valid=false;} cameraBobValue;
unsigned cameraBobMask(){return allowed()?cameraBobPreference:0;}
bool configureCameraBob(unsigned value){
    if(!allowed()||value>3)return false;
    // User direction 2026-11-10: hand bobbing is always removed (bit 2); the
    // VR setting "Hide head bobbing" controls the head (bit 1) only.
    value|=2u;
    if(value!=cameraBobPreference){cameraBobPreference=value;cameraBobBuild={};cameraBobValue={};}
    return true;
}
bool beginCameraBob(uint64_t epoch,bool eligible){
    cameraBobBuild={};cameraBobValue={};
    if(!allowed()||!currentExecution||!cameraBobPreference||!eligible||epoch!=lifecycle.epoch||
       !bvr_world_ready(&lifecycle)||lifecycle.cinematic)return false;
    cameraBobBuild.epoch=epoch;cameraBobBuild.valid=true;return true;
}
bool cameraBobLayer(void* source,void* neutral,unsigned posture){
    auto& b=cameraBobBuild;
    if(!b.valid||!source||!neutral||!currentExecution||b.epoch!=lifecycle.epoch)return false;
    auto reject=[&](){b.valid=false;return false;};
    if(posture>2)return reject();
    const bool liveTime=posture==2;
    float weight=nativeRead<float>(source,0x74);
    if(!std::isfinite(weight)||weight<0||weight>1)return reject();
    if(weight==0)return true;
    // Adjusted root motion needs a separate contract; never silently omit it.
    if(nativeRead<unsigned char>(neutral,0x96))return reject();
    using GetAnimation=void*(__fastcall*)(void*);
    using GetCount=int(__fastcall*)(void*);
    using GetTrack=void*(__fastcall*)(void*,int);
    using Sample=void*(__fastcall*)(void*,void*,float,bool);
    void* animation=reinterpret_cast<GetAnimation>(base+bvr::retail::get_animation)(neutral);
    if(!animation)return reject();
    int count=reinterpret_cast<GetCount>(base+bvr::retail::animation_track_count)(animation);
    if(count<0||count>4096)return reject();
    float time=liveTime?nativeRead<float>(neutral,0x84):0.f;
    if(!std::isfinite(time))return reject();
    // Native group of the ACTUAL layer (consecutive equal names share a group).
    const uint64_t key=cameraBobGroupKey(source);
    if(!b.groups||b.groupKey[b.groups-1]!=key){
        if(b.groups>=cameraBobMaxGroups)return reject();
        b.groupKey[b.groups++]=key;
    }
    const unsigned group=b.groups-1;
    b.groupWeight[group]+=weight;b.groupPosture[group]|=1u<<posture;
    unsigned found=0;
    for(int i=0;i<count;++i){
        void* track=reinterpret_cast<GetTrack>(base+bvr::retail::animation_track_at)(animation,i);
        if(!track)return reject();
        int bone=nativeRead<int>(track,0x20);
        for(unsigned n=0;n<7;++n){
            if(bone!=cameraRigBones[n])continue;
            if(found&(1u<<n))return reject();
            alignas(16) float value[8]{};
            reinterpret_cast<Sample>(base+bvr::retail::animation_track_sample)(track,value,time,liveTime&&nativeRead<unsigned char>(neutral,0x91)!=0);
            const AnimationSample sample{{value[0],value[1],value[2]},{value[4],value[5],value[6],value[7]}};
            if(!b.pose[n].add(sample,weight)||!b.groupPose[group][n].add(sample,weight))return reject();
            found|=1u<<n;
        }
    }
    if(found!=127)return reject();
    b.postureMask|=1u<<posture;
    return true;
}
// R18f (1180 report #4 "hand bobbing while holding an item"; bob r18g10: the
// held lighter's tool_lighter_idle layer, which is not in the script's posture
// lists, aborted the whole correction every frame): does this animation have a
// track on any of the seven camera-rig bones? A layer without one cannot move
// the camera and is ignored like the _larm/_rarm arm layers. Read-only.
bool cameraBobLayerAffectsRig(void* source){
    if(!allowed()||!currentExecution||!source)return true;   // unknown: keep the conservative abort
    using GetAnimation=void*(__fastcall*)(void*);
    using GetCount=int(__fastcall*)(void*);
    using GetTrack=void*(__fastcall*)(void*,int);
    void* animation=reinterpret_cast<GetAnimation>(base+bvr::retail::get_animation)(source);
    if(!animation)return true;
    const int count=reinterpret_cast<GetCount>(base+bvr::retail::animation_track_count)(animation);
    if(count<0||count>4096)return true;
    for(int i=0;i<count;++i){
        void* track=reinterpret_cast<GetTrack>(base+bvr::retail::animation_track_at)(animation,i);
        if(!track)return true;
        // Native blending (FUN_1403370d0) applies a track only when its enabled
        // flag (+0x49) is set; masked tracks cannot move the camera.
        if(!nativeRead<unsigned char>(track,0x49))continue;
        const int bone=nativeRead<int>(track,0x20);
        for(unsigned n=0;n<7;++n)if(bone==cameraRigBones[n])return true;
    }
    return false;
}
bool cameraBobBone(unsigned index,const Matrix& pre,const Matrix& post,const Matrix& actual){
    auto& b=cameraBobBuild;
    if(!b.valid||index!=b.bones||index>=7||!currentExecution)return false;
    Matrix neutral{};auto id=identity();
    // Captured ordinary camera ancestry has no post transform. Reject other
    // procedural ownership instead of assuming its multiplication convention.
    for(unsigned n=0;n<16;++n)if(!std::isfinite(actual.m[n])||!std::isfinite(post.m[n])||std::fabs(post.m[n]-id.m[n])>1e-6f){b.valid=false;return false;}
    const bool uniformNeutral=b.postureMask==1u||b.postureMask==2u;
    // One native group: the original single-blend contract, unchanged.
    // Several (a held item's tool layer over locomotion): native group order.
    const bool built=b.groups>1?cameraBobGroupedLocal(b,index,cameraRigBind[index],pre,neutral):
        b.pose[index].local(cameraRigBind[index],pre,neutral,uniformNeutral);
    if(!built){b.valid=false;return false;}
    b.actual=multiply(b.actual,actual);b.neutral=multiply(b.neutral,neutral);++b.bones;return true;
}
bool finishCameraBob(const Matrix& mesh,const Matrix& socket,const Matrix& observed){
    auto& b=cameraBobBuild;
    if(!b.valid||b.bones!=7||b.epoch!=lifecycle.epoch||!currentExecution)return false;
    Matrix actual=multiply(mesh,multiply(b.actual,socket));
    Matrix neutral=multiply(mesh,multiply(b.neutral,socket));
    // Verify the actual parent chain against the live socket in world metres.
    // A changed model hierarchy must not publish a guessed camera correction.
    for(unsigned i: {3u,7u,11u})if(!std::isfinite(observed.m[i])||std::fabs(actual.m[i]-observed.m[i])>.0002f){b.valid=false;return false;}
    Vec3 delta{actual.m[3]-neutral.m[3],actual.m[7]-neutral.m[7],actual.m[11]-neutral.m[11]};
    b.valid=false;
    if(!finite(delta)||delta.x*delta.x+delta.y*delta.y+delta.z*delta.z>1.f)return false;
    cameraBobValue={b.epoch,GetTickCount64(),delta,true};return true;
}
bool readCameraBob(Vec3& delta){
    delta={};const auto& v=cameraBobValue;
    if(!allowed()||!cameraBobPreference||!v.valid||v.epoch!=lifecycle.epoch||
       !bvr_world_ready(&lifecycle)||lifecycle.cinematic||GetTickCount64()-v.tick>100)return false;
    delta=v.delta;return true;
}
