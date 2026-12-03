// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace bvr {
// SOMA S26BE: physical metres, unchanged panel width and UI coordinates.
// Publish both values together; reject corrupt settings without a half update.
class UiDistances {
    // R37 U7 (user decision): subtitle default index 0 = 0.75 m, the closest
    // step to Half-Life: Alyx's 0.762 m caption distance (was 18 = 1.65 m).
    unsigned panel_=25,subtitle_=0;
public:
    bool configure(unsigned panel,unsigned subtitle) {
        if(panel>65||subtitle>65)return false;
        panel_=panel;subtitle_=subtitle;return true;
    }
    unsigned panelIndex()const{return panel_;}
    unsigned subtitleIndex()const{return subtitle_;}
    float panel()const{return metres(panel_);}
    float subtitle()const{return metres(subtitle_);}
    static float metres(unsigned index){return (75.f+5.f*index)*.01f;}
};
}
