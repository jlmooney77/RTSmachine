#pragma once
#include "RTSSelection.h"
#include <cmath>

namespace rts::pad {
enum Button { Select, Back, Order, Stop, All, Visible, Fast, Filter, Home, Focus, Panel, Menu,
              Commands, Next, Previous, Alert, PanX, PanY, Orbit, Zoom, Count };
enum class Page { Field, Pause, Settings, Bindings, Wheel, Saves };
enum class Tool { None, Site, Confirm, Rally, Move };
enum class Intent { None, Move, Gather, Deliver, Attack, Rally };
inline double analog(double value,double dead) {
    if (!std::isfinite(value)) return 0;
    return std::copysign(std::clamp((std::abs(value)-dead)/(1-dead),0.,1.),value);
}
inline double radius(double held,double threshold) {
    return held<threshold ? 0. : std::min(320.,40.+240.*(held-threshold));
}
inline Intent intent(const Entity* selected,const Entity* target,bool hostile) {
    if (!selected) return Intent::None;
    if (selected->production.product) return Intent::Rally;
    if (target && target->harvest.depositKey) return Intent::Gather;
    if (target && hostile) return Intent::Attack;
    if (target && target->harvest.storage) return Intent::Deliver;
    return Intent::Move;
}
struct Edges {
    unsigned prior=0,pressed=0,released=0;
    bool blocked=false;
    void reset() { prior=pressed=released=0; blocked=true; }
    void sample(unsigned mask) {
        pressed=released=0;
        if (blocked) { blocked=mask!=0; return; }
        pressed=mask&~prior;
        released=prior&~mask;
        prior=mask;
    }
    bool hit(Button key) const { return (pressed&(1u<<key))!=0; }
};
struct Preferences {
    int dead=18,speed=100,assist=48,hold=35,invert=0,sony=0;
    int keys[PanX]{};
    Preferences() { for (int i=0;i<PanX;++i) keys[i]=i; }
    void bind(int action,int physical) {
        if (action<0 || action>=PanX || physical<0 || physical>=PanX) return;
        for (int& key:keys) if (key==physical) { std::swap(key,keys[action]); return; }
    }
};
struct State {
    Preferences prefs;
    Edges edges;
    Page page=Page::Field;
    Tool tool=Tool::None;
    bool active=false,selecting=false,tilted=false;
    int row=0,rebinding=-1,filterKey=0;
    double held=0;
    Id hover=0,base=0;
    SelectionIds filterPool;
    void cancel() {
        edges.reset();
        selecting=tilted=false;
        held=0;
        tool=Tool::None;
        page=Page::Field;
        rebinding=-1;
        row=0;
    }
};
}
