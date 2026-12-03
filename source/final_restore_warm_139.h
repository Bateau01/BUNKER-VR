// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace bvr {
// Only a fully installed, swept/checked final restoration pose may bind this
// fence. It grants one native warm step at expiry, never input or acquisition.
class FinalRestoreWarm139 {
    uint64_t hand_=0,revision_=0,stagedStep_=0;bool used_=false;
public:
    void clear(){hand_=revision_=stagedStep_=0;used_=false;}
    bool stage(uint64_t hand,uint64_t revision,uint64_t step){
        if(!hand||!revision||!step||step==UINT64_MAX)return false;
        if(hand_&&(hand!=hand_||revision<revision_||(revision==revision_&&step!=stagedStep_)))return false;
        if(hand==hand_&&revision==revision_&&step==stagedStep_)return true; //cannot reset allowance
        hand_=hand;revision_=revision;stagedStep_=step;used_=false;return true;
    }
    bool matches(uint64_t hand,uint64_t revision)const{return hand_&&hand==hand_&&revision==revision_;}
    bool completed(uint64_t hand,uint64_t revision,uint64_t step,bool warmed,bool successful)const{
        return matches(hand,revision)&&warmed&&successful&&step>stagedStep_;
    }
    bool allowExpiredWarm(uint64_t hand,uint64_t revision,uint64_t step,bool warmed){
        if(!matches(hand,revision)||warmed||used_||step!=stagedStep_)return false;
        used_=true;return true;
    }
};
}
