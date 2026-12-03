// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "menu_press.h"
namespace bvr {
// A native GUI page owns the edge, not the world or pointer hit. Changing
// pages requires another observed release, even when the same button is held.
class PanelButton {
public:
    void reset(){*this=PanelButton{};}
    void sample(uint64_t epoch,uint64_t generation,int64_t frame,uint64_t now,
                unsigned surface,unsigned page,bool focused,bool active,bool down){
        if(!surface||!page||!focused){reset();return;}
        if(surface!=panel||page!=screen){edge.reset();panel=surface;screen=page;}
        const bool available[3]{active,false,false},pressed[3]{down,false,false};
        edge.sample(epoch,generation,frame,now,focused,available,pressed);
    }
    bool consume(uint64_t epoch,unsigned surface,unsigned page,uint64_t now){
        if(!surface||!page||surface!=panel||page!=screen){reset();return false;}
        return edge.consume(epoch,now);
    }
private:
    MenuPress edge;
    unsigned panel=0,screen=0;
};
}
