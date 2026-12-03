// SPDX-License-Identifier: GPL-3.0-or-later
// Bounded explicit private capture; all stored addresses remain opaque values.
namespace {
ammo::WorldKey pairObservationWorld104{};
bool pairObservationStarted104=false,pairObservationFinished104=false;
void armPairObservation104(const ammo::WorldKey& key)
{
    if(!nativeAmmoObservationEnabled103())return;
    if(!(pairObservationWorld104==key)){
        pairObservationWorld104=key;pairObservationStarted104=false;pairObservationFinished104=false;
    }
    if(!pairObservationStarted104&&!pairObservationFinished104)
        pairObservationStarted104=ammo::kernel::beginPairObservation(key);
}
}
void freezeNativeAmmoPairObservation104(void* world,float gap)
{
    if(!nativeAmmoObservationEnabled103()||!std::isfinite(gap)||gap>=-.015f||
       !pairObservationStarted104||pairObservationFinished104)return;
    const auto* live=nativeAmmoDomains100.find(reinterpret_cast<uintptr_t>(world));
    if(!live||!(*live==pairObservationWorld104))return;
    // BSS values, not a large stack allocation or retained engine references.
    static std::array<ammo::kernel::PairObservation,256> rows{};
    unsigned count=0;uint64_t written=0,dropped=0;
    const bool complete=ammo::kernel::endPairObservation(*live,rows,count,written,dropped);
    pairObservationFinished104=true;
    log("Native ammunition pair history: world=%llu complete=%d entries=%u written=%llu dropped=%llu wrapped=%d gap=%.9g",
        static_cast<unsigned long long>(live->serial),complete,count,static_cast<unsigned long long>(written),
        static_cast<unsigned long long>(dropped),written>256,gap);
    if(!complete)return;
    for(unsigned index=0;index<count;++index){const auto& row=rows[index];
        std::ostringstream value;value<<std::setprecision(9);
        value<<"{\"sequence\":"<<row.sequence<<",\"update\":"<<row.update<<",\"profile\":"<<row.profile
            <<",\"ownedSide\":"<<row.ownedSide<<",\"originalCount\":"<<row.originalCount<<",\"finalCount\":"<<row.finalCount
            <<",\"copied\":"<<row.copied<<",\"continuous\":"<<row.continuous<<",\"trigger\":"<<row.trigger
            <<",\"duration\":"<<row.duration<<",\"bodies\":["<<row.bodies[0]<<','<<row.bodies[1]<<']';
        const auto array=[&](const auto& data){value<<'[';for(unsigned i=0;i<sizeof(data)/sizeof(data[0]);++i){if(i)value<<',';value<<data[i];}value<<']';};
        value<<",\"inverseMass\":";array(row.inverseMass);
        value<<",\"position\":[";array(row.position[0]);value<<',';array(row.position[1]);value<<']';
        value<<",\"velocity\":[";array(row.velocity[0]);value<<',';array(row.velocity[1]);value<<']';
        value<<",\"omega\":[";array(row.omega[0]);value<<',';array(row.omega[1]);value<<']';
        value<<",\"points\":[";
        for(unsigned i=0;i<row.copied;++i){if(i)value<<',';const auto& p=row.points[i];
            value<<"{\"position\":";array(p.position);value<<",\"normal\":";array(p.normal);
            value<<",\"depth\":"<<p.depth<<",\"children\":";array(p.children);value<<'}';
        }
        value<<"]}";log("Native ammunition pair observation: %s",value.str().c_str());
    }
}
