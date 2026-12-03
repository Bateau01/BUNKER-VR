// SPDX-License-Identifier: GPL-3.0-or-later
// Included in the owner-thread script bridge, after source-string decoding.
bool ejectionContext113(uint64_t epoch,uint64_t token) {
    const auto& spec=ejectionCreation.spec();
    return allowed()&&epoch==lifecycle.epoch&&token&&spec.token==token&&spec.epoch==epoch&&
        spec.world==lifecycle.world&&spec.input==controllerGeneration&&spec.scope==currentExecution;
}
uint64_t beginRoundEjection113(uint64_t epoch,unsigned kind,bool spent,const EntityIdentity* weaponID,
    void* world,const NativeString* name,const Matrix* weapon,const Matrix* socket,const Vec3* kick) {
    const char* text=nullptr;size_t length=0;unsigned actualKind=2;EntityIdentity actual;
    if(!interaction()||epoch!=lifecycle.epoch||!currentExecution||kind>1||(!kind&&!spent)||!weaponID||
       !world||!weapon||!socket||!kick||!rigidMatrix(*weapon)||!rigidMatrix(*socket)||!finite(*kick)||
       !sourceStringView(name,127,text,length)||!scriptGunDisplayOwner(epoch,actualKind,actual)||
       actualKind!=kind||actual!=*weaponID||!nativeHandWorldReady(epoch,world))return 0;
    Vec3 velocity{},omega{};const Vec3 origin{socket->m[3],socket->m[7],socket->m[11]};
    const unsigned side=gunControllerSide(epoch,kind);if(side>1)return 0;
    if(nativeHandsEnabled()) {
        if(!nativePhysicalHandTicket(epoch,side)||!nativeHandPointMotion113(epoch,side,origin,velocity,omega))return 0;
    }else {
        ControllerFrame frame;
        if(!controllers.read(epoch,lifecycle.world,controllerGeneration,side,GetTickCount64(),frame)||!frame.motionValid)return 0;
        omega=frame.angularVelocity;const Vec3 spin=cross(omega,subtract(origin,{frame.grip.m[3],frame.grip.m[7],frame.grip.m[11]}));
        velocity={frame.velocity.x+spin.x,frame.velocity.y+spin.y,frame.velocity.z+spin.z};
    }
    const Vec3 impulse=rotateVector(*socket,*kick);
    velocity={velocity.x+impulse.x,velocity.y+impulse.y,velocity.z+impulse.z};
    EjectionCreationScope::Spec spec;
    spec.epoch=epoch;spec.world=lifecycle.world;spec.input=controllerGeneration;spec.scope=currentExecution;
    spec.physics=reinterpret_cast<uintptr_t>(world);spec.weapon=*weaponID;spec.kind=kind;spec.spent=spent;
    spec.origin=origin;spec.velocity=velocity;spec.omega=omega;
    const auto token=ejectionCreation.begin(spec,text,length);
    if(token)ejectionPrepared113={};return token;
}
bool roundEjectionConstruction113(uint64_t epoch,void* world,const NativeString* name,const NativeString* file) {
    const char *n=nullptr,*f=nullptr;size_t nl=0,fl=0;
    return allowed()&&epoch==lifecycle.epoch&&executionContains(ejectionCreation.spec().scope)&&
        sourceStringView(name,127,n,nl)&&sourceStringView(file,127,f,fl)&&
        ejectionCreation.matches(epoch,reinterpret_cast<uintptr_t>(world),n,nl,f,fl);
}
uint64_t prepareRoundEjection113(uint64_t epoch,uint64_t token,void* world,void* body,void* owner,
    const EntityIdentity* ownerID,const EntityIdentity* bodyID) {
    if(!ejectionContext113(epoch,token)||!ownerID||!bodyID||ejectionPrepared113.token||
       reinterpret_cast<uintptr_t>(world)!=ejectionCreation.spec().physics)return 0;
    const auto spec=ejectionCreation.spec();
    const auto permit=prepareNativeEjectedRound113(epoch,spec.weapon,spec.kind*2+unsigned(spec.spent),world,body,owner,*ownerID,*bodyID);
    if(permit)ejectionPrepared113={token,permit,*ownerID,*bodyID};return permit;
}
bool ejectionMotion113(uint64_t epoch,uint64_t token,const Vec3* point,Vec3* velocity,Vec3* omega) {
    if(velocity)*velocity={};if(omega)*omega={};
    if(!ejectionContext113(epoch,token)||!point||!velocity||!omega||!finite(*point))return false;
    const auto spec=ejectionCreation.spec();const Vec3 spin=cross(spec.omega,subtract(*point,spec.origin));
    *velocity={spec.velocity.x+spin.x,spec.velocity.y+spin.y,spec.velocity.z+spin.z};*omega=spec.omega;
    return finite(*velocity)&&finite(*omega);
}
bool commitRoundEjection113(uint64_t epoch,uint64_t token,uint64_t permit,const EntityIdentity* weapon,
    const EntityIdentity* actor,const EntityIdentity* body) {
    if(!ejectionContext113(epoch,token)||!weapon||!actor||!body||ejectionCreation.spec().weapon!=*weapon||
       ejectionPrepared113.token!=token||ejectionPrepared113.permit!=permit||
       ejectionPrepared113.actor!=*actor||ejectionPrepared113.body!=*body)return false;
    const bool accepted=commitNativeEjectedRound113(epoch,permit,*weapon);
    if(accepted){ejectionCreation.end(currentExecution,token);ejectionPrepared113={};}return accepted;
}
bool cancelRoundEjection113(uint64_t epoch,uint64_t token) {
    if(!ejectionContext113(epoch,token))return false;
    // Pending reservations unwind with the exact script scope. The script
    // destroys its quarantined actor now; body retirement removes it sooner.
    ejectionPrepared113={};return ejectionCreation.end(currentExecution,token);
}
bool consumeRound113(uint64_t epoch,unsigned side,uint64_t held,void* world,void* body,void* owner,
    const EntityIdentity* ownerID,const EntityIdentity* bodyID,bool commit) {
    return allowed()&&epoch==lifecycle.epoch&&currentExecution&&ownerID&&bodyID&&
        consumeNativeRound113(epoch,side,held,world,body,owner,*ownerID,*bodyID,commit);
}
