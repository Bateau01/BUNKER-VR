// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "held_anchor.h"
#include "hand_pose.h"
namespace bvr {
struct HeldFingerSample {float depth[19]{};bool guardClear[19]{};};
// H557/H558/H560: independent joints, immutable acquisition depths, bounded
// closing, immediate deliberate opening, and three actual forward-clear proofs.
// Query must evaluate every link in the mask at the supplied complete pose.
// Failure (including exhausted query budget) is not evidence of clearance.
class HeldFingers {
    uint64_t epoch=0,body=0,step=0;unsigned side=0;
    float safe[19]{};bool stopped[19]{};unsigned clear[19]{};
    HeldFingerBaseline baseline;
    uint32_t fingerMask(unsigned finger,unsigned first=0)const {
        uint32_t mask=0;for(unsigned i=first;i<19;++i)
            if(handJointDefinitions[side][i].finger==finger)mask|=1u<<i;
        return mask;
    }
    bool allowed(uint32_t mask,const HeldFingerSample& sample)const {
        for(unsigned i=0;i<19;++i)if(mask&(1u<<i))
            if(!baseline.allows(epoch,body,i,sample.depth[i],sample.guardClear[i]))return false;
        return true;
    }
    bool excess(uint32_t mask,const HeldFingerSample& sample,float& worst)const {
        worst=0;
        for(unsigned i=0;i<19;++i)if(mask&(1u<<i)) {
            float value=0;if(!baseline.excess(epoch,body,i,sample.depth[i],value))return false;
            worst=std::max(worst,value);
        }
        return true;
    }
public:
    void reset(){*this=HeldFingers{};}
    // S26DK/DL supersedes the earlier coarse-proxy seed for loose/cluster
    // articulation. Solve the object-specific wrap during acquisition, before
    // publishing any fist frame. The physical root/anchor is not moved here.
    template<class Query>bool seedWrap(uint64_t generation,uint64_t ticket,unsigned hand,
                                       const float (&raw)[19],Query&& query,float (&out)[19]) {
        if(epoch||!generation||!ticket||hand>1)return false;
        for(float value:raw)if(!std::isfinite(value)||value<0||value>1)return false;
        float open[19]{},solved[19]{};HeldFingerSample sample;
        if(!query(0x7ffffu,open,sample))return false;
        HeldFingers candidate;
        if(!candidate.capture(generation,ticket,hand,open,sample.depth))return false;
        for(uint64_t pass=1;pass<=5;++pass)
            if(!candidate.update(generation,ticket,pass,raw,query,solved))return false;
        candidate.step=0; // Five acquisition solves are not five engine steps.
        *this=candidate;std::copy(solved,solved+19,out);return true;
    }
    bool capture(uint64_t generation,uint64_t ticket,unsigned hand,const float (&seed)[19],const float (&depth)[19]) {
        if(epoch||!generation||!ticket||hand>1)return false;
        for(float value:seed)if(!std::isfinite(value)||value<0||value>1)return false;
        if(!baseline.capture(generation,ticket,depth))return false;
        epoch=generation;body=ticket;side=hand;std::copy(seed,seed+19,safe);return true;
    }
    template<class Query>bool update(uint64_t generation,uint64_t ticket,uint64_t frame,
                                    const float (&raw)[19],Query&& query,float (&out)[19]) {
        if(!epoch||generation!=epoch||ticket!=body||!frame||frame<=step)return false;
        for(float value:raw)if(!std::isfinite(value)||value<0||value>1)return false;
        // R88i (audit; as hand_gesture.h R88e): this runs once per RENDER (readNativeHeldFingers /
        // readNativeMechanismFingers), so at 120 Hz physics on a 90 Hz display renders skip steps, and at 45 fps
        // reprojection advance ~2.7 steps each; requiring contiguous steps wiped the 3-proof streak every skip, so a
        // finger stopped by contact never closed again. Skips of up to 3 steps keep the streak; a longer gap
        // (a hitch or a pause) still resets it. 60 Hz physics with renders at or above 60 Hz is unchanged.
        if(step&&frame>step+4)for(auto& streak:clear)streak=0;
        step=frame;
        for(unsigned f=0;f<5;++f) {
            const auto mask=fingerMask(f);HeldFingerSample current;
            float before=0;
            if(query(mask,safe,current)&&excess(mask,current,before)&&before>.000001f) {
                float candidate[19];std::copy(safe,safe+19,candidate);
                for(unsigned i=0;i<19;++i)if(mask&(1u<<i))candidate[i]=std::max(0.f,safe[i]-.08f);
                HeldFingerSample recovered;float after=0;
                if(query(mask,candidate,recovered)&&excess(mask,recovered,after)&&after+.000001f<before)
                    std::copy(candidate,candidate+19,safe);
            }
            for(unsigned i=0;i<19;++i)if(mask&(1u<<i)) {
                const float cap=f==0?.78f:f==1?.88f:1.f;
                const float want=raw[i]*cap,old=safe[i];
                if(want<old-.025f||(want<old-.0005f&&!stopped[i])) {
                    safe[i]=want;stopped[i]=false;clear[i]=0;continue;
                }
                if(want<=old+.0005f)continue;
                const auto moving=fingerMask(f,i);
                auto proof=[&](float curl) {
                    float candidate[19];std::copy(safe,safe+19,candidate);candidate[i]=curl;
                    HeldFingerSample sample;
                    return query(moving,candidate,sample)&&allowed(moving,sample);
                };
                if(stopped[i]) {
                    if(!proof(std::min(want,old+.040f))){clear[i]=0;continue;}
                    if(++clear[i]<3)continue;
                    clear[i]=0;stopped[i]=false;
                }
                const float goal=std::min(want,old+.20f);
                float lo=0,hi=-1;
                for(unsigned sample=1;sample<=2;++sample) {
                    const float t=float(sample)/2;
                    if(!proof(old+(goal-old)*t)){hi=t;break;}
                    lo=t;
                }
                if(hi<0){safe[i]=goal;continue;}
                for(unsigned iteration=0;iteration<5;++iteration) {
                    const float mid=(lo+hi)*.5f;
                    if(proof(old+(goal-old)*mid))lo=mid;else hi=mid;
                }
                safe[i]=old+(goal-old)*lo;stopped[i]=true;clear[i]=0;
            }
        }
        std::copy(safe,safe+19,out);return true;
    }
};
}
