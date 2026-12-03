// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "reload_grip.h"
namespace bvr {
// Physical wrist in the shell's metre frame, backing the distal thumb pad
// against the lower brass rim. Capture: supported-shell-selected.json.
// The finger joints themselves are sampled from Henri's native loading clip.
inline bool shotgunThumbGrip(unsigned side,Matrix& cartridge,Matrix (&fingers)[19]){
    if(side>1)return false;
    constexpr Matrix wristInShell{{
        -.88464015f,-.14981912f, .44154972f, .07630266f,
         .43763277f, .05999703f, .89714985f,-.10278660f,
        -.16090186f, .98689133f, .01248992f, .03972380f,
         0,0,0,1}};
    const auto& reload=reloadGrips[1];
    const int clip=findAuthoredHandClip(reload.clip,reload.side);
    Matrix native[19];
    return clip>=0&&authoredHandPose(static_cast<unsigned>(clip),reload.side,.5296185f,native)&&
        transferHandPose(reload.side,side,native,fingers)&&
        transferAxialItemFrame(0,side,inverseRigid(wristInShell),cartridge);
}
}
