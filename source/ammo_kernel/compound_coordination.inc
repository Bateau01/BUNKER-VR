// SPDX-License-Identifier: GPL-3.0-or-later
// Retain the native root-pair scope needed by empty-contact coordination.
// No overlap-box expansion or collision-geometry change.
namespace ownedCompoundCoordination {
using Dispatch=int (*)(void*,void*,void*,int);Dispatch original=nullptr;
int dispatch(void* root,void* pair,void* proxy,int simd){
    ownedNeighborhood::RootScope scope(pair);
    gunLeaf309::Root shadow(pair,simd);
    ownedRegistry::NegativeCompound320 negative(pair);
    // Immutable current-update registry proof. No shape/engine reference is
    // retained beyond this synchronous compound traversal.
    if(gunLeaf309::current==&shadow.state){
        shadow.state.slideWithdrawal=bvr::slideWithdrawalRoot(pair);
        auto* round=bvr::revolverCylinderPeer413(pair);
        shadow.state.freeHandCylinderPair=bvr::isFreeSolverHand(round);
        if(!round)shadow.state.freeHandWeaponPart=bvr::freeHandWeaponPart(pair);
        const unsigned handPart=shadow.state.freeHandWeaponPart;
        if(handPart==10||handPart==14||handPart==17){
            const auto* first=ownedQueryObserver::read<const void*>(pair,0);
            const auto* second=ownedQueryObserver::read<const void*>(pair,8);
            ownedQueryObserver::FP preserve;
            gunLeaf309::useBodyFrame(bvr::isFreeSolverHand(first)?second:first);
        }
        if(round&&ownedRegistry::bindings319.shape){
            ownedRegistry::Registry::Read view(ownedRegistry::registry,ownedRegistry::token.load(std::memory_order_acquire));
            const auto* lease=view?view.body(reinterpret_cast<uintptr_t>(round),
                reinterpret_cast<uintptr_t>(ownedRegistry::bindings319.shape(round))):nullptr;
            shadow.state.liveCylinder413=lease&&lease->profile==0&&lease->eligible();
            shadow.state.registeredCylinderPair=lease&&lease->eligible();
            if(shadow.state.registeredCylinderPair){
                ownedQueryObserver::FP preserve;
                const auto* a=ownedQueryObserver::read<const void*>(pair,0);
                const auto* b=ownedQueryObserver::read<const void*>(pair,8);
                gunLeaf309::useBodyFrame(a==round?b:a);
            }
            bvr::traceCylinderAdmission415(!view?0:!lease?1:lease->profile!=0?2:!lease->eligible()?3:4);
        }
        // Registered ammunition uses the same verified bounds policy on all
        // gun parts. Private modes retain native comparison and baseline.
        // Registry ownership is read only inside this synchronous root.
        static const int mode787=[](){wchar_t test[4]{},flag[4]{};
            if(GetEnvironmentVariableW(L"BUNKER_VR_BACKGROUND_TEST",test,4)!=1||test[0]!=L'1')return 2;
            return GetEnvironmentVariableW(L"BUNKER_VR_GUN_AMMO_BOUNDS787",flag,4)==1&&
                flag[0]>=L'0'&&flag[0]<=L'2'?int(flag[0]-L'0'):2;}();
        if(mode787&&!shadow.state.registeredCylinderPair&&ownedRegistry::bindings319.shape){
            ownedRegistry::Registry::Read view(ownedRegistry::registry,ownedRegistry::token.load(std::memory_order_acquire));
            if(view)for(unsigned side=0;side<2;++side){
                auto* body=ownedQueryObserver::read<void*>(pair,side*8);
                const auto* lease=body?view.body(reinterpret_cast<uintptr_t>(body),
                    reinterpret_cast<uintptr_t>(ownedRegistry::bindings319.shape(body))):nullptr;
                if(!lease||!lease->eligible())continue;
                shadow.state.gunBody787=ownedQueryObserver::read<const void*>(pair,(1-side)*8);
                shadow.state.liveShotgunShell=lease->profile==2;
                shadow.state.referenceGunAmmo787=mode787==1;
                shadow.state.registeredGunAmmo787=mode787==2;
                if(mode787==2){ownedQueryObserver::FP preserve;gunLeaf309::useBodyFrame(shadow.state.gunBody787);}
                break;
            }
        }
    }
    bvr::traceWeaponCompoundDiagnostic246(pair,false);
    const auto result=original(root,pair,proxy,simd);
    if(gunLeaf309::angularMode790()==2)
        bvr::reportAngular790(shadow.state.separated790,shadow.state.positive790,shadow.state.effects790,
            shadow.state.sweepClear790,shadow.state.sweepPositive790);
    if(shadow.state.verifiedPlanes)
        bvr::reportShellPlanes(shadow.state.verifiedPlanes,shadow.state.planeHits);
    if(shadow.state.referenceGunAmmo787)
        bvr::reportGunAmmo787(shadow.state.separated787,shadow.state.positive787,shadow.state.effects787);
    if(shadow.state.freeHandCylinderPair||shadow.state.freeHandWeaponPart)
        bvr::reportCylinderHand(shadow.state.handSeparated,shadow.state.handPositive,shadow.state.handSideEffects,shadow.state.freeHandWeaponPart);
    if(shadow.state.liveCylinder413&&bvr::gunNarrowTrace412())
        bvr::traceCylinderBounds419(shadow.state.queries,shadow.state.supplementaryClear419,
            shadow.state.supplementaryPositive419,shadow.state.narrowClear419,shadow.state.narrowPositive419);
    bvr::traceWeaponCompoundDiagnostic246(pair,true,shadow.state.queries,shadow.state.empty,shadow.state.unsupported,
        shadow.state.supplementaryClear419,shadow.state.supplementaryPositive419);
    ownedNeighborhood::result(pair,result);return result;
}
}
bool installCompoundCoordination(unsigned char* base){
    const unsigned char expected[]{0x44,0x89,0x4c,0x24,0x20,0x48,0x89,0x54,0x24,0x10};
    return !std::memcmp(base+0x81900,expected,sizeof(expected))&&
        MH_CreateHook(base+0x81900,reinterpret_cast<void*>(ownedCompoundCoordination::dispatch),reinterpret_cast<void**>(&ownedCompoundCoordination::original))==MH_OK&&
        MH_EnableHook(base+0x81900)==MH_OK;
}
