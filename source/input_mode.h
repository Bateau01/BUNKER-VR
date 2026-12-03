// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace bvr {
// Process lifetime, not world lifetime. A menu change never retires held items.
class InputMode {
public:
    bool configure(unsigned requested) {
        if(requested>2)return false;
        if(!configured){mode=requested;configured=true;}
        return mode==requested;
    }
    unsigned active()const{return mode;}
    bool motion()const{return mode==0;}
private:
    unsigned mode=0;
    bool configured=false;
};
}
