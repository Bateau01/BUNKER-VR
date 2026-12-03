// SPDX-License-Identifier: GPL-3.0-or-later
// Current Newton solver callback only. Collision graph is constructed before
// user-joint rows; dynamic bodies in this contact chain belong to this island.
// No HPL objects, script calls, allocations or engine references are retained.
namespace handDrive {
using namespace bvr::convex;
using Get=const void* (*)(const void*);
using Next=const void* (*)(const void*,const void*);
using Count=int (*)(const void*);
using Motion=void (*)(const void*,float*);
using Position=void (*)(const void*,const void*,float*,float*);
using Info=void (*)(const void*,void*);
using Ray=float (*)(const void*,const float*,const float*,float*,int*);
Get firstJoint=nullptr,body0=nullptr,body1=nullptr,firstPoint=nullptr,material=nullptr;
Next nextJoint=nullptr,nextPoint=nullptr;Count count=nullptr,trigger=nullptr;
Motion matrix=nullptr,velocity=nullptr,omega=nullptr;Position position=nullptr;Info info=nullptr;Ray ray=nullptr;
std::atomic<uint64_t> counts[8]{};
bool diagnosticOff=false;
bool initialize(HMODULE module){
    firstJoint=symbol<Get>(module,"NewtonBodyGetFirstContactJoint");nextJoint=symbol<Next>(module,"NewtonBodyGetNextContactJoint");
    body0=symbol<Get>(module,"NewtonJointGetBody0");body1=symbol<Get>(module,"NewtonJointGetBody1");
    firstPoint=symbol<Get>(module,"NewtonContactJointGetFirstContact");nextPoint=symbol<Next>(module,"NewtonContactJointGetNextContact");
    material=symbol<Get>(module,"NewtonContactGetMaterial");count=symbol<Count>(module,"NewtonContactJointGetContactCount");
    trigger=symbol<Count>(module,"NewtonCollisionIsTriggerVolume");matrix=symbol<Motion>(module,"NewtonBodyGetMatrix");
    velocity=symbol<Motion>(module,"NewtonBodyGetVelocity");omega=symbol<Motion>(module,"NewtonBodyGetOmega");
    position=symbol<Position>(module,"NewtonMaterialGetContactPositionAndNormal");info=symbol<Info>(module,"NewtonCollisionGetInfo");
    ray=symbol<Ray>(module,"NewtonCollisionRayCast");
    wchar_t option[4]{};
    diagnosticOff=GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",option,4)==1&&option[0]==L'1'&&
        GetEnvironmentVariableW(L"BUNKER_VR_SUPPORTED_AMMO_DRIVE_OFF",option,4)==1&&option[0]==L'1';
    return firstJoint&&nextJoint&&body0&&body1&&firstPoint&&nextPoint&&material&&count&&trigger&&matrix&&velocity&&omega&&position&&info&&ray;
}
const void* other(const void* joint,const void* source){const auto a=body0(joint),b=body1(joint);return a==source?b:(b==source?a:nullptr);}
bool support(const bvr::ammo::Lease& lease,const void* source,const void* fixed,
    Vec handPoint,Vec handNormal,const void* contact,bvr::Vec3& output)
{
    const auto root=angularShape(const_cast<void*>(fixed));
    if(!root||angularWorld(const_cast<void*>(fixed))!=reinterpret_cast<void*>(lease.world.native)||
       ownedQueryObserver::read<float>(fixed,0x16c)!=0||trigger(root))return false;
    float v[4]{},w[4]{};velocity(fixed,v);omega(fixed,w);
    for(unsigned i=0;i<3;++i)if(v[i]!=0||w[i]!=0)return false;
    alignas(16) unsigned char data[512]{};info(root,data);
    const int kind=ownedQueryObserver::read<int>(data,64);if(kind!=0&&kind!=9)return false;
    if(kind==0){for(unsigned i=0;i<16;++i){const float expected=i%5==0?1.f:0.f;
        if(std::fabs(ownedQueryObserver::read<float>(data,i*4)-expected)>1e-6f)return false;}}
    float p[4]{},n[4]{};position(contact,source,p,n);
    Vec point{p[0],p[1],p[2]},normal{n[0],n[1],n[2]};
    if(!finite(point)||!finite(normal)||std::fabs(dot(normal,normal)-1)>.001)return false;
    normal=normal*(1/std::sqrt(dot(normal,normal)));
    // Require a compressive component; ordinary side-sliding keeps its
    // baseline target because the point-motion preview rejects inward-free intent.
    if(dot(normal,handNormal)<.05)return false;
    const auto* meta=ownedRegistry::meta(lease);if(!meta)return false;
    double diameter=0;for(unsigned i=0;i<3;++i){const double d=meta->bounds[1][i]-meta->bounds[0][i];diameter+=d*d;}
    if(dot(handPoint-point,handPoint-point)>diameter+.000001)return false;
    float fm[16]{},sm[16]{};matrix(fixed,fm);matrix(source,sm);Pose floor,body;
    if(!poseFromNewton(fm,floor)||!poseFromNewton(sm,body))return false;
    const auto start=point+normal*.126,end=point-normal*.126;
    const auto a=floor.localDirection(start-floor.origin),b=floor.localDirection(end-floor.origin);
    float from[4]{float(a.x),float(a.y),float(a.z),0},to[4]{float(b.x),float(b.y),float(b.z),0},rn[4]{};int attribute=0;
    const auto t=ray(root,from,to,rn,&attribute);
    if(!std::isfinite(t)||t<0||t>1)return false;
    const auto actual=floor.direction({rn[0],rn[1],rn[2]}),hit=start+(end-start)*t;
    if(!finite(actual)||!finite(hit)||dot(actual,normal)<.9999)return false;
    double low=INFINITY,high=-INFINITY;
    const auto module=reinterpret_cast<uintptr_t>(GetModuleHandleW(L"Newton.dll"));
    for(unsigned i=0;i<lease.childCount;++i){nativeVertices::Snapshot cloud;
        if(!nativeVertices::snapshot(reinterpret_cast<void*>(lease.children[i]),module,cloud))return false;
        low=std::min(low,dot(normal,body.point(cloud.support(body.localDirection(-normal)))-hit));
        high=std::max(high,dot(normal,body.point(cloud.support(body.localDirection(normal)))-hit));
    }
    if(!std::isfinite(low)||!std::isfinite(high)||low>.002||high<-.002)return false;
    output={float(normal.x),float(normal.y),float(normal.z)};return true;
}
bool condition(const void* hand,float dt,const bvr::Matrix& body,bvr::Vec3 v,bvr::Vec3 w,
    bvr::HandServoTarget& target,bvr::HandServoRows& rows)
{
    if(diagnosticOff||!hand)return false;
    const auto token=ownedRegistry::token.load(std::memory_order_acquire);if(!token)return false;
    ownedRegistry::Registry::Read leases(ownedRegistry::registry,token);if(!leases)return false;
    ownedQueryObserver::FP fp;++counts[0];
    unsigned seen=0;
    for(auto joint=firstJoint(hand);joint&&seen++<128;joint=nextJoint(hand,joint)){
        const auto peer=other(joint,hand);if(!peer||count(joint)<=0)continue;
        const auto shape=angularShape(const_cast<void*>(peer));
        const auto* lease=shape?leases.body(reinterpret_cast<uintptr_t>(peer),reinterpret_cast<uintptr_t>(shape)):nullptr;
        if(!lease||!lease->eligible()||angularWorld(const_cast<void*>(hand))!=reinterpret_cast<void*>(lease->world.native)||
           angularCCD(const_cast<void*>(peer))!=1||trigger(shape))continue;
        ++counts[1];unsigned hpCount=0;
        for(auto hp=firstPoint(joint);hp&&hpCount++<128;hp=nextPoint(joint,hp)){
            const auto hm=material(hp);if(!hm)continue;
            float p[4]{},n[4]{};position(hm,hand,p,n);Vec handPoint{p[0],p[1],p[2]},handNormal{n[0],n[1],n[2]};
            if(!finite(handPoint)||!finite(handNormal)||std::fabs(dot(handNormal,handNormal)-1)>.001)continue;
            handNormal=handNormal*(1/std::sqrt(dot(handNormal,handNormal)));unsigned fixedCount=0;
            for(auto floorJoint=firstJoint(peer);floorJoint&&fixedCount++<128;floorJoint=nextJoint(peer,floorJoint)){
                const auto fixed=other(floorJoint,peer);if(!fixed||fixed==hand||count(floorJoint)<=0)continue;
                unsigned pointCount=0;
                for(auto point=firstPoint(floorJoint);point&&pointCount++<128;point=nextPoint(floorJoint,point)){
                    const auto value=material(point);bvr::Vec3 normal;
                    if(!value)continue;
                    float pp[4]{},pn[4]{};position(value,peer,pp,pn);
                    bvr::Vec3 previewNormal{pn[0],pn[1],pn[2]};
                    const float squared=bvr::dot(previewNormal,previewNormal);
                    if(!bvr::finite(previewNormal)||!std::isfinite(squared)||std::fabs(squared-1.f)>.001f)continue;
                    const float inverse=1.f/std::sqrt(squared);
                    previewNormal={previewNormal.x*inverse,previewNormal.y*inverse,previewNormal.z*inverse};
                    auto preparedTarget=target;auto preparedRows=rows;
                    if(!bvr::supportedHandDrive(previewNormal,{float(handPoint.x),float(handPoint.y),float(handPoint.z)},
                        dt,body,v,w,preparedTarget,preparedRows)){++counts[5];continue;}
                    if(!support(*lease,peer,fixed,handPoint,handNormal,value,normal))continue;
                    ++counts[2];
                    target=preparedTarget;rows=preparedRows;++counts[3];return true;
                }
            }
        }
    }
    if(seen>128)++counts[7];return false;
}
}
