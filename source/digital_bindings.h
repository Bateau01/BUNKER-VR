// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cmath>
#include <string_view>
namespace bvr {
// A controller component reported by OpenXR for an action. Zero means that
// the game cannot identify a unique physical button for a visual cue.
enum class HintButton : unsigned {
    None, Stick, A, B, X, Y, Menu, Up, Down, Left, Right, Bumper, View, Trigger, Grip,
    Trackpad, Cross, Circle, Square, Triangle, Count
};
inline unsigned hintButtonPath(std::string_view path) {
    constexpr std::string_view prefixes[]{"/user/hand/left/input/","/user/hand/right/input/"};
    for(unsigned side=0;side<2;++side) {
        if(path.substr(0,prefixes[side].size())!=prefixes[side])continue;
        path.remove_prefix(prefixes[side].size());
        const auto slash=path.find('/');
        // A pressed Index trackpad is bound by force (it has no click path): R88l Index Pause.
        if(slash!=path.npos && path.substr(slash)!="/click" && !(path.substr(0,slash)=="trackpad" && path.substr(slash)=="/force"))return 0;
        const auto part=path.substr(0,slash);
        constexpr std::string_view names[]{"","thumbstick","a","b","x","y","menu","dpad_up",
            "dpad_down","dpad_left","dpad_right","shoulder","view","trigger","squeeze",
            "trackpad","cross","circle","square","triangle"};
        static_assert(sizeof(names)/sizeof(names[0])==static_cast<unsigned>(HintButton::Count));
        for(unsigned i=1;i<static_cast<unsigned>(HintButton::Count);++i)
            if(names[i]==part)return (side<<8)|i;
        if(part=="bumper"||part=="shoulder_button")return (side<<8)|static_cast<unsigned>(HintButton::Bumper);
    }
    return 0;
}
// Value-only input snapshots. All state is owned by the existing input/script
// thread; no engine pointers or assumptions about HPL layout live here.
struct DigitalSources {
    static constexpr unsigned Count=13;
    static constexpr unsigned handSources[2][6]{{0,1,2,3,4,5},{6,7,8,3,4,9}};
    static constexpr unsigned extraSources[8]{5,9,1,2,10,11,12,3};
    bool active[Count]{},down[Count]{};
    bool analogNeutral=false;
    void merge(unsigned i,bool available,bool pressed){
        active[i]|=available;down[i]|=available&&pressed;
    }
    bool neutral()const{
        for(unsigned i=0;i<Count;++i)if(active[i]&&down[i])return false;
        return analogNeutral;
    }
};
template<class XR> DigitalSources digitalSources(const XR& xr){
    DigitalSources s;
    s.analogNeutral=true;bool tracked=false;
    for(unsigned h=0;h<2;++h){
        const auto& v=xr.hand(h);
        for(unsigned b=0;b<6;++b)s.merge(DigitalSources::handSources[h][b],v.buttonActive[b],v.buttons[b]);
        // Grip is deliberately excluded: remapping must not drop an item.
        if(!v.gripValid)continue;
        tracked=true;
        s.analogNeutral&=v.triggerActive&&v.stickActive&&
            std::isfinite(v.trigger)&&v.trigger>=0&&v.trigger<.28f&&
            std::isfinite(v.stick.x)&&std::isfinite(v.stick.y)&&
            std::fabs(v.stick.x)<.25f&&std::fabs(v.stick.y)<.25f;
    }
    s.analogNeutral&=tracked;
    for(unsigned i=0;i<8;++i)s.merge(DigitalSources::extraSources[i],xr.extraButtonActive(i),xr.extraButton(i));
    return s;
}
// R88ad (user decision 2026-12-05): both thumbstick clicks = Pause on every controller. Fallback for
// controllers whose menu button never reaches the game (PSVR2 Sense through SteamVR's Touch emulation:
// pause lands on the right Options button; PS buttons are the dashboard). Order-free: a LEFT stick press
// is held back from its own role (default Crouch, a press) for up to windowNs; the right stick down while
// the left is held back forms the chord, whichever was pressed first. The right stick is never delayed:
// its default role (Reset hands) is a 1 s hold, which the chord cancels by suppressing it. The chord
// suppresses both sticks' roles until both are released and holds the pause level while both are down.
// A left press released inside the window is still delivered, held down for flushNs so the update-rate
// consumers (crouch, held crouch) cannot miss it. Prediction time in OpenXR nanoseconds, sampled once
// per actual prediction (as DigitalBindings::sample).
class StickChord {
public:
    static constexpr int64_t windowNs=100000000ll,flushNs=50000000ll;
    static constexpr unsigned leftStick=0,rightStick=6;   // DigitalSources::handSources[h][0]
    void clear(){*this=StickChord{};}
    bool chordDown()const{return chord;}
    // bypass: pass the sources through unchanged (remap capture, probes); clears pending state.
    void filter(int64_t prediction,bool bypass,DigitalSources& s){
        if(bypass||prediction<=0||prediction<last){clear();if(bypass||prediction<=0)return;}
        if(prediction==last){apply(s);return;}
        last=prediction;
        const bool left=s.active[leftStick]&&s.down[leftStick],right=s.active[rightStick]&&s.down[rightStick];
        if(chord){
            if(!left&&!right){chord=false;state=Up;}
            apply(s);return;
        }
        switch(state){
        case Up:if(left){state=Pending;since=prediction;}break;
        case Pending:
            if(!left){state=Flush;since=prediction;}
            else if(prediction-since>=windowNs)state=Passed;
            break;
        case Flush:if(prediction-since>=flushNs)state=left?Passed:Up;break;
        case Passed:if(!left)state=Up;break;
        }
        if(state==Pending&&right)chord=true;
        apply(s);
    }
private:
    enum State:unsigned char {Up,Pending,Flush,Passed};
    void apply(DigitalSources& s)const{
        if(chord){s.down[leftStick]=s.down[rightStick]=false;return;}
        if(state==Pending)s.down[leftStick]=false;
        else if(state==Flush)s.down[leftStick]=s.active[leftStick];
    }
    State state=Up;int64_t since=0,last=0;bool chord=false;
};
class DigitalBindings {
public:
    enum Role:unsigned {Primary,Secondary,Crouch,Inventory,Pause,CenterCamera,ResetHands,Roles};
    static constexpr unsigned Unassigned=15,Default=0x6231087;
    enum State:unsigned {Idle,Listening,Proposed};
    static unsigned source(unsigned map,unsigned role){return role<Roles?(map>>(role*4))&15:Unassigned;}
    static bool valid(unsigned map){
        if(map>>(Roles*4))return false;
        unsigned seen=0;
        for(unsigned r=0;r<Roles;++r){const auto s=source(map,r);
            if(s==Unassigned)continue;
            if(s>=DigitalSources::Count||(seen&(1u<<s)))return false;
            seen|=1u<<s;
        }return true;
    }
    static bool import(unsigned schema,unsigned old,unsigned& result){
        if(schema==3){result=old;return valid(result);}
        if((schema!=1&&schema!=2)||old>>(schema==1?20:24))return false;
        unsigned seen=0;
        for(unsigned r=0;r<(schema==1?5u:6u);++r){const auto s=source(old,r);
            if(s==Unassigned)continue;
            if(s>=DigitalSources::Count||(seen&(1u<<s)))return false;
            seen|=1u<<s;
        }
        result=old;
        if(schema==1)result|=(seen&(1u<<2)?Unassigned:2u)<<20;
        result|=(seen&(1u<<6)?Unassigned:6u)<<24;
        return valid(result);
    }
    static unsigned swapped(unsigned map,unsigned role,unsigned next){
        if(!valid(map)||role>=Roles||(next>=DigitalSources::Count&&next!=Unassigned))return map;
        const unsigned old=source(map,role);
        for(unsigned r=0;r<Roles;++r)if(r!=role&&next!=Unassigned&&source(map,r)==next)
            map=(map&~(15u<<(r*4)))|(old<<(r*4));
        return (map&~(15u<<(role*4)))|(next<<(role*4));
    }
    bool configure(unsigned map){
        if(!valid(map))return false;
        if(map!=mapping){mapping=map;cancel();blocked=true;}
        return true;
    }
    unsigned value()const{return mapping;}
    unsigned state()const{return capture;}
    unsigned proposedSource()const{return capture==Proposed?candidate:Unassigned;}
    bool ready()const{return !blocked&&capture==Idle;}
    bool proposalReleased()const{return capture==Proposed&&released;}
    bool available(unsigned s)const{return s<DigitalSources::Count&&latest.active[s];}
    void cancel(){capture=Idle;armed=0;candidate=Unassigned;released=false;}
    void invalidate(){cancel();latest={};epoch=generation=0;frame=0;blocked=true;}
    bool begin(unsigned role,unsigned page){
        if(role>=Roles||!epoch||!generation||!page)return false;
        cancel();capture=Listening;selected=role;capturePage=page;base=mapping;
        return true;
    }
    bool confirm(){
        if(!proposalReleased()||base!=mapping)return false;
        const auto next=swapped(base,selected,candidate);
        cancel();blocked=true;mapping=next;return true;
    }
    bool proposeClear(unsigned role,unsigned page){
        if(!begin(role,page))return false;
        capture=Proposed;candidate=Unassigned;return true;
    }
    // Call once per actual prediction, never per Newton step. Invalid or
    // disconnected input is not release, including while a proposal is shown.
    void sample(uint64_t worldEpoch,uint64_t inputGeneration,int64_t prediction,
                uint64_t now,bool focused,unsigned page,const DigitalSources& input){
        if(!worldEpoch||!inputGeneration||prediction<=0||!focused){invalidate();return;}
        if(epoch!=worldEpoch||generation!=inputGeneration||prediction<frame||now<stamp||
            (frame&&now-stamp>150)){
            invalidate();epoch=worldEpoch;generation=inputGeneration;
        }
        if(prediction==frame)return;
        frame=prediction;stamp=now;latest=input;
        if(capture!=Idle&&capturePage!=page)cancel();
        if(blocked&&input.neutral())blocked=false;
        if(capture==Listening){
            unsigned held=0,fresh=0;
            for(unsigned i=0;i<DigitalSources::Count;++i){
                const auto bit=1u<<i;
                if(!input.active[i]){armed&=~bit;continue;}
                if(!input.down[i]){armed|=bit;continue;}
                held|=bit;if(armed&bit)fresh|=bit;
            }
            if(held&&(held&(held-1))){armed=0;return;}
            if(fresh){
                for(unsigned i=0;i<DigitalSources::Count;++i)if(fresh&(1u<<i))candidate=i;
                capture=Proposed;armed=0;released=false;
            }
        }else if(capture==Proposed){
            if(candidate!=Unassigned&&!input.active[candidate]){cancel();blocked=true;return;}
            if(input.neutral())released=true;
        }
    }
    // Only the default secondary follows the revolver hand. Reserve that
    // source from other roles so a left B press cannot also jump/crouch.
    unsigned routedSource(unsigned role,bool leftRevolver=false)const{
        if(role>=Roles)return Unassigned;
        const auto s=source(mapping,role);
        if(leftRevolver&&source(mapping,Secondary)==8){
            if(role==Secondary)return 2;
            if(s==2)return Unassigned;
        }return s;
    }
    int signal(unsigned role,bool leftRevolver=false,bool panel=false)const{
        const auto s=routedSource(role,leftRevolver);
        if((!ready()&&!(panel&&!blocked&&proposalReleased()))||!available(s))return -1;
        return latest.down[s]?1:0;
    }
private:
    unsigned mapping=Default,capture=Idle,selected=0,capturePage=0,base=Default;
    unsigned armed=0,candidate=Unassigned;
    bool blocked=true,released=false;
    uint64_t epoch=0,generation=0,stamp=0;int64_t frame=0;
    DigitalSources latest;
};
}
