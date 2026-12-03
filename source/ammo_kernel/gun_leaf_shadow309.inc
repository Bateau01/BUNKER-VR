// SPDX-License-Identifier: GPL-3.0-or-later
// CPU56 guarded bounds. Caller selects observation or guarded omission.
// Live native callback inputs only; no state survives the synchronous root.
namespace gunLeaf309 {
using ownedQueryObserver::read;
struct Motion416 {const void* body=nullptr;float dt=0;float v[4]{},w[4]{},com[4]{},matrix[16]{};};
struct SweptBounds {
    const void* body=nullptr;const void* shape=nullptr;
    float matrix[16],low[3],high[3],delta,margin,padding;
    unsigned continuous;
    bool angular790;
};
struct State {unsigned queries=0,empty=0,positive=0,unsupported=0; unsigned reasons[8]{}; unsigned unknownKind=0; uintptr_t unknownMethod=0; unsigned tightEmpty412=0,tightPositive412=0; bool liveCylinder413=false; Motion416 motion[2];
    unsigned supplementaryClear419=0, supplementaryPositive419=0, narrowClear419=0, narrowPositive419=0;
    uint64_t filled[2]{};
    bool freeHandCylinderPair=false;
    bool slideWithdrawal=false;
    unsigned freeHandWeaponPart=0;
    unsigned handSeparated=0,handPositive=0,handSideEffects=0;
    bool registeredCylinderPair=false; // Bounds reuse only, never contact admission.
    bool registeredGunAmmo787=false,referenceGunAmmo787=false;
    const void* gunBody787=nullptr;
    bool liveShotgunShell=false;
    unsigned verifiedPlanes=0,planeHits=0;
    unsigned separated787=0,positive787=0,effects787=0;
    unsigned separated790=0,positive790=0,effects790=0,sweepClear790=0,sweepPositive790=0;
    bool boundFrameValid=false;
    bool offeredSource694=false;
    float boundFrame[16]{}; // Value-only basis fixed for this synchronous root.
};
thread_local State* current=nullptr;
// Newton traverses the same convex child against many branches of the peer.
// One worker uses these slots only while its outermost eligible root is live.
thread_local SweptBounds boundsSlots[2][64];
int reject(unsigned reason){if(current)++current->reasons[reason];return -1;}
bool good(float x,float limit){return std::isfinite(x)&&std::fabs(x)<=limit;}
bool orthogonal(const float* m,float tolerance=.0001f){
    for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b){
        float x=0;for(unsigned k=0;k<3;++k)x+=m[a*4+k]*m[b*4+k];
        if(!good(x,2)||std::fabs(x-(a==b?1.f:0.f))>tolerance)return false;
    }
    return true;
}
void useBodyFrame(const void* body){
    const auto* api=ccdReadApi124::published.load(std::memory_order_acquire);
    if(!current||!api||!body)return;
    float m[16];api->matrix(body,m);
    if(!orthogonal(m))return;
    for(unsigned i=0;i<16;++i)if(!good(m[i],100000))return;
    std::memcpy(current->boundFrame,m,sizeof(m));current->boundFrameValid=true;
}
// Intrinsic support frame, deliberately excluding the shape's base offset.
// Type7 support7bc20 delegates to child1c8 then applies internal affine140.
// The native leaf proxy already contains the outer collision offset.
int localBounds(const void* shape,const ccdReadApi124::Api& api,float* lo,float* hi,unsigned depth=0){
    if(!shape||depth>4)return reject(0);
    const auto kind=read<unsigned>(shape,0x68);
    const auto* table=read<const void*>(shape,0);
    if(!table)return reject(0);
    const auto method=read<uintptr_t>(table,32)-api.base;
    if(kind==2&&method==0x6c9c0){
        const float radius=read<float>(shape,0x140);
        if(!good(radius,100)||radius<=0)return reject(4);
        for(unsigned a=0;a<3;++a){lo[a]=-radius;hi[a]=radius;}
        return 0;
    }
    if(kind==7&&method==0x7b740){
        const auto* child=read<const void*>(shape,0x1c8);
        if(child==shape||!child)return reject(0);
        float childLo[3],childHi[3],m[16];
        if(localBounds(child,api,childLo,childHi,depth+1)<0)return -1;
        std::memcpy(m,static_cast<const char*>(shape)+0x140,sizeof(m));
        for(unsigned i=0;i<16;++i)if(!good(m[i],100))return reject(4);
        if(std::fabs(m[3])>.00001f||std::fabs(m[7])>.00001f||std::fabs(m[11])>.00001f||std::fabs(m[15]-1)>.00001f)return reject(4);
        for(unsigned a=0;a<3;++a){
            float l=m[12+a],h=l;
            for(unsigned k=0;k<3;++k){const float x=m[k*4+a]*childLo[k],y=m[k*4+a]*childHi[k];l+=std::fmin(x,y);h+=std::fmax(x,y);}
            lo[a]=l-.00001f;hi[a]=h+.00001f;
            if(!good(lo[a],100)||!good(hi[a],100))return reject(4);
        }
        return 0;
    }
    if(kind>6||kind==5||(method!=0x6f850&&method!=0x684f0)){
        if(current&&!current->unknownMethod){current->unknownKind=kind;current->unknownMethod=method;}return reject(2);
    }
    for(unsigned a=0;a<3;++a){
        const float c=method==0x6f850?0:read<float>(shape,0x90+a*4);
        const float e=read<float>(shape,(method==0x6f850?0x140:0x80)+a*4);
        lo[a]=c-e;hi[a]=c+e;
        if(!good(lo[a],100)||!good(hi[a],100)||e<0)return reject(4);
    }
    return 0;
}
// -1 unsupported, 0 possibly overlapping, 1 conservative swept separation.
int angularMode790(){static const int value=[](){wchar_t test[4]{},flag[4]{};
    if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)!=1||test[0]!=L'1')return 1;
    return GetEnvironmentVariableW(L"BUNKER_VR_ANGULAR_BOUNDS790",flag,4)==1&&
        flag[0]>=L'0'&&flag[0]<=L'2'?int(flag[0]-L'0'):1;}();return value;}
int empty(void* proxy,float extraPadding=.02f,bool unownedPair=false,bool compareAngular790=false){
    const auto* api=ccdReadApi124::published.load(std::memory_order_acquire);
    if(!proxy||!api)return reject(0);
    const float dt=read<float>(proxy,0xa0),margin=read<float>(proxy,0xa4);
    if(!good(dt,1)||dt<0||!good(margin,1)||margin<0)return reject(1);
    float lows[2][3]{},highs[2][3]{};
    // Actual native animated source Gram error is0.000234. Keep its pose.
    // For max Gram error<=.001, ||R||2<=sqrt(1.003)<1.002. Expand the
    // local angular-sweep radius accordingly; bounds use the actual matrix.
    // Other roots retain strict admission; inverse-frame bases remain strict.
    const bool nearRotation694=current&&current->offeredSource694;
    const bool tightAngular790=current&&(angularMode790()==1||compareAngular790);
    const float rotationTolerance694=nearRotation694?.001f:.0001f;
    for(unsigned b=0;b<2;++b){
        const auto* body=read<const void*>(proxy,b*8);
        const auto* shape=read<const void*>(proxy,0x10+b*8);
        if(!body||!shape)return reject(0);
        alignas(16) float m[16],bm[16]{},v[4]{},w[4]{},com[4]{};
        std::memcpy(m,static_cast<const char*>(proxy)+0x20+b*0x40,sizeof(m));
        const unsigned continuous=read<unsigned>(proxy,0xa8);
        // Newton revisits a leaf against many children of the opposite body.
        // Reuse only inside the same synchronous immutable eligible pair
        // traversal, and only on an exact transform and sweep-parameter match.
        const auto key=reinterpret_cast<uintptr_t>(shape);
        const unsigned slot=unsigned((key>>6)^(key>>13))&63u;
        const uint64_t bit=uint64_t{1}<<slot;
        // Live-cylinder roots already use the identical query-local motion
        // snapshot below. No material callback or cross-root reuse is allowed.
        SweptBounds* last=current&&(unownedPair||current->liveCylinder413||current->registeredCylinderPair||current->registeredGunAmmo787)?&boundsSlots[b][slot]:nullptr;
        if(last&&(current->filled[b]&bit)&&last->body==body&&last->shape==shape&&last->continuous==continuous&&
           last->delta==dt&&last->margin==margin&&last->padding==extraPadding&&last->angular790==tightAngular790&&
           !std::memcmp(last->matrix,m,sizeof(m))){
            std::memcpy(lows[b],last->low,sizeof(last->low));std::memcpy(highs[b],last->high,sizeof(last->high));
            continue;
        }
        if(!orthogonal(m,rotationTolerance694)){
            if(current&&bvr::gunNarrowTrace412()){
                bvr::reportGunTransform693(body,m,nullptr);
            }
            return reject(3);
        }
        float lo[3],hi[3];
        if(localBounds(shape,*api,lo,hi)<0)return -1;
        for(unsigned a=0;a<3;++a)if(!good(m[12+a],100000))return reject(4);
        float pad=margin+extraPadding;
        if(continuous){
            // Synchronous root only, with no custom material callback. A new
            // body or CCD dt replaces the snapshot; no world-lifetime cache.
            Motion416* cached=nullptr;
            if(current&&(current->liveCylinder413||current->registeredCylinderPair||current->registeredGunAmmo787||unownedPair)){
                for(auto& row:current->motion)if(row.body==body){cached=&row;break;}
                if(!cached)for(auto& row:current->motion)if(!row.body){cached=&row;break;}
            }
            if(cached&&cached->body==body&&cached->dt==dt){
                std::memcpy(v,cached->v,sizeof(v));std::memcpy(w,cached->w,sizeof(w));
                std::memcpy(com,cached->com,sizeof(com));std::memcpy(bm,cached->matrix,sizeof(bm));
            }else{
                api->predict(body,dt,v,w);api->centre(body,com);api->matrix(body,bm);
                if(cached){cached->body=body;cached->dt=dt;
                    std::memcpy(cached->v,v,sizeof(v));std::memcpy(cached->w,w,sizeof(w));
                    std::memcpy(cached->com,com,sizeof(com));std::memcpy(cached->matrix,bm,sizeof(bm));}
            }
            if(!orthogonal(bm,rotationTolerance694))return reject(5);
            float radius=0,angle=0;
            double offset2790=0,local2790=0,omega2790=0;
            for(unsigned a=0;a<3;++a){
                if(!good(com[a],1000)||!good(bm[12+a],100000))return reject(6);
                float x=m[12+a]-bm[12+a];
                for(unsigned k=0;k<3;++k)x-=bm[k*4+a]*com[k];
                radius+=std::fabs(x)+(nearRotation694?1.002f:1.f)*std::fmax(std::fabs(lo[a]),std::fabs(hi[a]));
                angle+=std::fabs(w[a])*dt;
                if(!good(v[a],1000)||!good(w[a],1000)||!good(radius,1000))return reject(7);
                if(tightAngular790){
                    const double local790=std::fmax(std::fabs(lo[a]),std::fabs(hi[a]));
                    offset2790+=double(x)*x;local2790+=local790*local790;omega2790+=double(w[a])*w[a];
                }
            }
            pad+=tightAngular790?bvr::sweptAngularPadding790(offset2790,local2790,omega2790,dt):radius*std::fmin(angle,2.f);
        }
        float boundMatrix[16],boundVelocity[4];
        std::memcpy(boundMatrix,m,sizeof(m));std::memcpy(boundVelocity,v,sizeof(v));
        if(current&&current->boundFrameValid){
            const auto* frame=current->boundFrame;
            for(unsigned a=0;a<3;++a){
                boundMatrix[12+a]=0;boundVelocity[a]=0;
                for(unsigned k=0;k<3;++k){
                    boundMatrix[12+a]+=frame[a*4+k]*(m[12+k]-frame[12+k]);
                    boundVelocity[a]+=frame[a*4+k]*v[k];
                }
                for(unsigned column=0;column<3;++column){
                    boundMatrix[column*4+a]=0;
                    for(unsigned k=0;k<3;++k)boundMatrix[column*4+a]+=frame[a*4+k]*m[column*4+k];
                }
            }
        }
        for(unsigned a=0;a<3;++a){
            float l=boundMatrix[12+a],h=l;
            for(unsigned k=0;k<3;++k){float x=boundMatrix[k*4+a]*lo[k],y=boundMatrix[k*4+a]*hi[k];l+=std::fmin(x,y);h+=std::fmax(x,y);}
            const float d=boundVelocity[a]*dt;
            lows[b][a]=l+std::fmin(d,0.f)-pad;highs[b][a]=h+std::fmax(d,0.f)+pad;
        }
        if(last){
            current->filled[b]|=bit;
            last->body=body;last->shape=shape;last->continuous=continuous;last->delta=dt;last->margin=margin;last->padding=extraPadding;
            last->angular790=tightAngular790;
            std::memcpy(last->matrix,m,sizeof(m));std::memcpy(last->low,lows[b],sizeof(last->low));std::memcpy(last->high,highs[b],sizeof(last->high));
        }
    }
    for(unsigned a=0;a<3;++a)if(highs[0][a]<lows[1][a]||highs[1][a]<lows[0][a])return 1;
    return 0;
}
struct Root {
    State state;State* previous=current;const void* pair;
    Root(const void* p,int simd):pair(p){
        current=nullptr;
        if(previous||!simd||!p||!bvr::gunCompoundDiagnostic309(p))return;
        const auto* material=read<const void*>(p,0x18);
        if(!material||read<const void*>(material,0xb8))return;
        current=&state;
        state.offeredSource694=bvr::offeredGunCompound694(p);
    }
    ~Root(){
        if(current==&state){
            for(unsigned b=0;b<2;++b)for(uint64_t used=state.filled[b];used;used&=used-1){
                auto& row=boundsSlots[b][__builtin_ctzll(used)];
                row.body=nullptr;row.shape=nullptr;
            }
            bvr::reportGunLeaf309(pair,state.queries,state.empty,state.positive,state.unsupported,state.reasons,state.unknownKind,state.unknownMethod,state.tightEmpty412,state.tightPositive412);
        }
        current=previous;
    }
};
}
