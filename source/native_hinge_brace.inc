// SPDX-License-Identifier: GPL-3.0-or-later
// Steam Bunker 0ff4a67: cPhysicsJointHingeNewton constructor 140747610.
// The stock constraint uses local child/parent frames at +2d8/+318.
// The temporary brace repeats only the three pivot-position rows, in world
// space. The authored hinge still owns the angular rows, limits and motor.
struct HingeBrace {
    using Callback=void (*)(const void*);
    struct Api {
        void* (*create)(void*,int,void (*)(const void*,float,int),void (*)(const void*,void*),void*,void*)=nullptr;
        void (*destroy)(void*,const void*)=nullptr;
        void (*setDestructor)(const void*,Callback)=nullptr;
        const void* (*next)(const void*,const void*)=nullptr;
        void* (*data)(const void*)=nullptr;
        const void* (*child)(const void*)=nullptr;
        const void* (*parent)(const void*)=nullptr;
        int (*collision)(const void*)=nullptr;
        void (*setCollision)(const void*,int)=nullptr;
        void (*linear)(const void*,const float*,const float*,const float*)=nullptr;
        void (*stiffness)(const void*,float)=nullptr;
        bool valid()const{return create&&destroy&&setDestructor&&next&&data&&child&&parent&&collision&&setCollision&&linear&&stiffness;}
    };
    static const Api& api(){
        static const auto exports=[] {
            Api a;
            const auto mod=GetModuleHandleW(L"Newton.dll");
            a.create=procedure<decltype(a.create)>(mod,"NewtonConstraintCreateUserJoint");
            a.destroy=procedure<decltype(a.destroy)>(mod,"NewtonDestroyJoint");
            a.setDestructor=procedure<decltype(a.setDestructor)>(mod,"NewtonJointSetDestructor");
            a.next=procedure<decltype(a.next)>(mod,"NewtonBodyGetNextJoint");
            a.data=procedure<decltype(a.data)>(mod,"NewtonJointGetUserData");
            a.child=procedure<decltype(a.child)>(mod,"NewtonJointGetBody0");
            a.parent=procedure<decltype(a.parent)>(mod,"NewtonJointGetBody1");
            a.collision=procedure<decltype(a.collision)>(mod,"NewtonJointGetCollisionState");
            a.setCollision=procedure<decltype(a.setCollision)>(mod,"NewtonJointSetCollisionState");
            a.linear=procedure<decltype(a.linear)>(mod,"NewtonUserJointAddLinearRow");
            a.stiffness=procedure<decltype(a.stiffness)>(mod,"NewtonUserJointSetRowStiffness");
            return a;
        }();
        return exports;
    }
    void* world=nullptr;
    void* newton=nullptr;
    const void* authored=nullptr;
    const void* wrapper=nullptr;
    void* bodies[2]{};
    void* raw[2]{};
    Vec3 pivot[2]{};
    uint64_t epoch=0,stamp=0;
    EntityIdentity id{};
    std::atomic<const void*> live{nullptr};
    std::atomic<bool> enabled{false};
    std::atomic<unsigned> submissions{0};
    static void destroyNotice(const void* joint);
    // Newton initializes the record and body pointers before the callback.
    // Bunker's stock hinge also supplies no custom info (vtable slot +b8).
    static void info(const void*,void*){}
    static void submit(const void* joint,float,int);
    static Vec3 worldPivot(const void* body,Vec3 local){
        if(!body)return local;
        float matrix[16]{};
        getBodyMatrix(body,matrix);
        return {
            matrix[0]*local.x+matrix[4]*local.y+matrix[8]*local.z+matrix[12],
            matrix[1]*local.x+matrix[5]*local.y+matrix[9]*local.z+matrix[13],
            matrix[2]*local.x+matrix[6]*local.y+matrix[10]*local.z+matrix[14]
        };
    }
    bool sourceLive()const{
        if(!authored||!raw[0]||!newtonFirstJoint248)return false;
        const auto& a=api();
        unsigned visited=0;
        for(const void* j=newtonFirstJoint248(raw[0]);j&&visited++<128;j=a.next(raw[0],j)){
            if(j==authored)return a.data(j)==wrapper&&a.child(j)==raw[0]&&(!raw[1]||a.parent(j)==raw[1]);
        }
        return false;
    }
    void stop(bool destroyThroughNewton){
        enabled=false;
        if(!destroyThroughNewton||physicsDepth||destructionDepth)return;
        if(const auto* token=live.load()){
            static unsigned reports=0;
            if(log&&reports++<24)log("Native hinge pivot brace released: steps=%u",submissions.load());
            api().destroy(newton,token);
        }
    }
} hingeBrace;

void HingeBrace::destroyNotice(const void* joint){
    const void* expected=joint;
    if(hingeBrace.live.compare_exchange_strong(expected,nullptr))hingeBrace.enabled=false;
}
void HingeBrace::submit(const void* joint,float,int){
    const auto& lease=hingeBrace;
    if(!lease.enabled.load(std::memory_order_acquire)||lease.live.load()!=joint)return;
    float position[2][4]{};
    for(unsigned i=0;i<2;++i){
        const Vec3 calculated=worldPivot(lease.raw[i],lease.pivot[i]);
        if(!finite(calculated))return;
        position[i][0]=calculated.x;position[i][1]=calculated.y;position[i][2]=calculated.z;
    }
    static constexpr float axes[3][4]{{1,0,0,0},{0,1,0,0},{0,0,1,0}};
    for(const auto& axis:axes){
        api().linear(joint,position[0],position[1],axis);
        api().stiffness(joint,1.f);
    }
    hingeBrace.submissions.fetch_add(1,std::memory_order_relaxed);
}

bool refreshNativeHingeBrace(uint64_t epoch,void* wrapper,void* child,void* parent){
    const auto& a=HingeBrace::api();
    const auto reject=[](unsigned reason){
        static unsigned reports=0;
        if(log&&reason<32&&!(reports&(1u<<reason))&&privatePhysicalRoundSourceFrame()){
            reports|=1u<<reason;
            log("Private hinge brace admission: refused=%u",reason);
        }
        return false;
    };
    if(!a.valid()||!getBodyMatrix)return reject(1);
    if(physicsDepth||destructionDepth||!wrapper||!child)return reject(2);
    if(field<uintptr_t>(wrapper,0)!=imageBase+bvr::retail::hinge_joint_vtable)return reject(3);
    auto& lease=hingeBrace;
    auto* world=field<void*>(child,0x128);
    if(!world||!nativeHandWorldReady(epoch,world))return reject(4);
    if(field<void*>(wrapper,0x58)!=world||field<void*>(wrapper,0x50)!=child||
       field<void*>(wrapper,0x48)!=parent)return reject(5);
    const auto identity=field<void*>(wrapper,0x2b0);
    if(lease.live.load()&&lease.enabled.load()&&lease.world==world&&lease.wrapper==wrapper&&
       lease.authored==identity&&lease.epoch==epoch){
        lease.stamp=GetTickCount64();
        return true;
    }
    if(!worldContains(world,0x20,reinterpret_cast<uintptr_t>(child))||
       (parent&&!worldContains(world,0x20,reinterpret_cast<uintptr_t>(parent))))return reject(6);
    lease.stop(true);
    if(lease.live.load())return reject(7);
    lease.world=world;lease.epoch=epoch;lease.wrapper=wrapper;lease.authored=identity;
    lease.newton=field<void*>(world,0x240);
    lease.bodies[0]=child;lease.bodies[1]=parent;
    lease.id=copyEntityIdentity(static_cast<unsigned char*>(wrapper)+0x30);
    lease.raw[0]=field<void*>(child,0x2b8);
    lease.raw[1]=parent?field<void*>(parent,0x2b8):nullptr;
    if(!lease.newton||!lease.raw[0]||(parent&&!lease.raw[1]))return reject(8);
    if(!lease.sourceLive())return reject(9);
    const auto* source=static_cast<const unsigned char*>(wrapper);
    const Matrix* local[2]{reinterpret_cast<const Matrix*>(source+0x2d8),reinterpret_cast<const Matrix*>(source+0x318)};
    Matrix authoredWorld[2];
    // The stock hinge's own local-to-world routine. Its constraint bases need
    // not pass a tracked-hand matrix test; the Newton rows use positions.
    using HingeWorldFrames=void (*)(void*,const Matrix*,const Matrix*,Matrix*,Matrix*);
    constexpr uintptr_t hingeWorldFramesRva=bvr::retail::hinge_world_frames;
    reinterpret_cast<HingeWorldFrames>(imageBase+hingeWorldFramesRva)(wrapper,local[0],local[1],&authoredWorld[0],&authoredWorld[1]);
    for(unsigned i=0;i<2;++i){
        lease.pivot[i]=heldPosition(*local[i]);
        const auto nativePoint=heldPosition(authoredWorld[i]);
        const auto expected=HingeBrace::worldPivot(lease.raw[i],lease.pivot[i]);
        const auto mismatch=subtract(nativePoint,expected);
        if(!finite(nativePoint)||!finite(expected)||!(dot(mismatch,mismatch)<=.003f*.003f))return reject(10);
    }
    auto* token=a.create(lease.newton,3,HingeBrace::submit,HingeBrace::info,lease.raw[0],lease.raw[1]);
    if(!token)return reject(11);
    a.setCollision(token,a.collision(identity));
    a.setDestructor(token,HingeBrace::destroyNotice);
    lease.stamp=GetTickCount64();lease.submissions=0;
    lease.live=token;lease.enabled.store(true,std::memory_order_release);
    static unsigned reports=0;
    if(log&&reports++<24)log("Native hinge pivot brace started: epoch=%llu parent=%d rows=3",static_cast<unsigned long long>(epoch),parent!=nullptr);
    return true;
}
void clearNativeHingeBrace(uint64_t epoch,const EntityIdentity& id){
    if(hingeBrace.epoch==epoch&&hingeBrace.id==id)hingeBrace.stop(true);
}
void keepNativeHingeBrace(void* world){
    auto& lease=hingeBrace;
    if(!lease.live.load()||lease.world!=world)return;
    const auto* state=scriptLifecycle();
    const auto now=GetTickCount64();
    if(!lease.enabled.load()||!state||state->epoch!=lease.epoch||!bvr_world_interaction_enabled(state)||
       now<lease.stamp||now-lease.stamp>100||!lease.sourceLive())lease.stop(true);
}
void retireNativeHingeBrace(void* world,void* body){
    if(hingeBrace.world==world&&(!body||body==hingeBrace.bodies[0]||body==hingeBrace.bodies[1])){
        hingeBrace.stop(false);
        // Newton detaches the joint with that body or world. Never ask Newton
        // to destroy a raw handle from a retired epoch after address reuse.
        hingeBrace.live=nullptr;
    }
}
