// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hand_grip_edge.h"
namespace bvr {
// Inventory handoff has a distinct capability surface: it can maintain a
// source-authorized hold, but cannot publish/read/consume a world-contact edge.
class InventoryGripContinuity {
    HandGripEdge state;
public:
    void reset(){state.reset();}
    void sample(uint64_t ticket,uint64_t generation,int64_t frame,uint64_t now,bool active,float squeeze){state.sample(ticket,generation,frame,now,active,squeeze);}
    bool sampleOwned(uint64_t ticket,uint64_t generation,int64_t frame,uint64_t now,bool active,float squeeze,int64_t press){
        return state.sampleOwned(ticket,generation,frame,now,active,squeeze,press);
    }
    void beginStep(uint64_t ticket,uint64_t step,uint64_t now,bool eligible){state.beginStep(ticket,step,now,eligible);}
    void finishStep(uint64_t ticket,uint64_t step,bool valid){state.finishStep(ticket,step,valid);}
    bool holding(uint64_t ticket,uint64_t generation,int64_t press,uint64_t now)const{return state.holding(ticket,generation,press,now);}
    bool staleOwned(uint64_t ticket,uint64_t generation,int64_t press,uint64_t now)const{return state.staleOwned(ticket,generation,press,now);}
    bool openedWithoutPose(uint64_t ticket,uint64_t generation,int64_t press,int64_t frame,float squeeze){
        return state.openedWithoutPose(ticket,generation,press,frame,squeeze);
    }
    bool heldIdentity(uint64_t ticket,uint64_t now,uint64_t& generation,int64_t& press)const{return state.heldIdentity(ticket,now,generation,press);}
    bool adoptContinuingPress(uint64_t ticket,uint64_t now,uint64_t& generation,int64_t& press){
        return state.adoptContinuingPress(ticket,now,generation,press);
    }
    bool adopt(uint64_t ticket,uint64_t generation,int64_t press,int64_t frame,uint64_t now,uint64_t completedStep,float squeeze){
        return state.adoptInventoryHold(ticket,generation,press,frame,now,completedStep,squeeze);
    }
};
}
