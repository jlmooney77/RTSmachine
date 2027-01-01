#pragma once
#include "RTSSelection.h"

namespace rts::hud {
enum class Action { None, Previous, Next, Target, Attack, Gather, Deliver, Move, Stop,
    Focus, Clear, Preview, Confirm, CancelSite, Train, Refund, Dismiss, Rally, ClearRally };

struct Button {
    Action action=Action::None;
    Id subject=0,object=0;
    bool enabled=true;
    bool matches(const Button& other) const {
        return enabled && other.enabled && action!=Action::None && action==other.action && subject==other.subject && object==other.object;
    }
};

struct Rect {
    double x,y,w,h;
    bool contains(double a,double b) const { return a>=x && a<x+w && b>=y && b<y+h; }
};

// Logical coordinates shared by canvas painting, input and automated play.
struct Layout {
    double scale,left,top,bottom;
    static constexpr int count=10;
    Layout(double width,double height,bool compact) {
        scale=std::max(.01,std::min(width/1120.,height/630.))*(compact?.85:1.);
        left=(width-1088*scale)*.5;
        top=12*scale;
        bottom=height-143*scale;
    }
    static Rect button(int i) {
        if (i<2) return {14.+i*124,78,118,36};
        if (i<4) return {282.+(i-2)*150,78,144,36};
        return {600.+((i-4)%3)*160,31.+((i-4)/3)*45,151,38};
    }
    int hit(double x,double y) const {
        x=(x-left)/scale;
        y=(y-bottom)/scale;
        if (!Rect{0,0,1088,131}.contains(x,y)) return -1;
        for (int i=0;i<count;++i) if (button(i).contains(x,y)) return i;
        return count;
    }
};

struct ResourcePage {
    static constexpr int size=3;
    int count,index,first,end;
    ResourcePage(int total,int requested) {
        total=std::max(0,total);
        count=std::max(1,(total+size-1)/size);
        index=(requested%count+count)%count;
        first=index*size;
        end=std::min(first+size,total);
    }
    static int hit(const Layout& layout,double x,double y) {
        x=(x-layout.left)/layout.scale;
        y=(y-layout.top)/layout.scale;
        if (Rect{300,6,39,40}.contains(x,y)) return -1;
        if (Rect{1039,6,39,40}.contains(x,y)) return 1;
        return 0;
    }
};

struct Panel {
    std::array<Button,Layout::count> buttons{};
    SelectionIds selection;
    Id target=0;
    bool locked=true;
    int slotForRow(int row) const {
        if (!locked) for (int i=0;i<Layout::count;++i)
            if (buttons[i].action!=Action::None && row--==0) return i;
        return -1;
    }
    bool allows(int slot,const Panel& displayed) const {
        return !locked && !displayed.locked && slot>=0 && slot<Layout::count &&
            selection==displayed.selection && buttons[slot].matches(displayed.buttons[slot]);
    }
};

inline Id cycle(const std::vector<Id>& ids,Id from,bool next) {
    if (ids.empty()) return 0;
    if (next) {
        const auto it=std::upper_bound(ids.begin(),ids.end(),from);
        return it==ids.end()?ids.front():*it;
    }
    const auto it=std::lower_bound(ids.begin(),ids.end(),from);
    return it==ids.begin()?ids.back():*std::prev(it);
}

template<class Selectable,class Hostile>
Panel describe(const std::map<Id,Entity>& visible,const SelectionIds& selected,
               const Definition* type,Id preferred,bool playing,bool confirm,bool placing,
               Selectable selectable,Hostile hostile) {
    Panel panel;
    if (!playing) return panel;
    panel.locked=false;
    auto& b=panel.buttons;
    panel.selection=selected;
    const Id first=selected.empty()?0:*selected.begin();
    std::vector<Id> own;
    for (const auto& [id,unit]:visible) if (selectable(unit)) own.push_back(id);
    if (!own.empty()) {
        b[0]={Action::Previous,first,cycle(own,first,false)};
        b[1]={Action::Next,first,cycle(own,first,true)};
    }
    if (selected.empty()) return panel;
    b[9]={Action::Clear};
    for (Id id:selected) if (!std::binary_search(own.begin(),own.end(),id)) return panel;
    b[7]={Action::Focus,first};
    b[8]={Action::Stop,first};
    if (selected.size()>1) { b[4]={Action::Move,first}; return panel; }
    const auto& unit=visible.at(first);
    if (unit.site.builder) {
        if (std::binary_search(own.begin(),own.end(),unit.site.builder))
            b[4]={Action::CancelSite,first,unit.site.builder};
        return panel;
    }
    const auto& q=unit.production;
    if (q.product) {
        if (q.orders.size()<Production::capacity) b[4]={Action::Train,first};
        if (!q.orders.empty()) b[5]={Action::Refund,first,q.orders.back()};
        b[6]={Action::Rally,first};
        b[8]=q.hasRally?Button{Action::ClearRally,first}:Button{};
    }
    if (!type || type->key!=unit.key) return panel;
    if (!q.product && supportsOrder(*type,rts::Action::Move)) b[4]={Action::Move,first};
    if (!q.product && supportsOrder(*type,rts::Action::Build)) {
        b[5]={confirm?Action::Confirm:Action::Preview,first};
        if (placing) b[6]={Action::Dismiss,first};
    }
    const bool gather=supportsOrder(*type,rts::Action::Gather),attack=supportsOrder(*type,rts::Action::Attack);
    if (!attack && !gather) return panel;
    std::vector<Id> targets;
    for (const auto& [id,other]:visible) {
        if (other.harvest.depositKey) {
            if (gather && other.harvest.remaining>0) targets.push_back(id);
        } else if ((gather && unit.harvest.cargo && other.harvest.storage && other.owner==unit.owner) ||
                   (attack && other.owner!=unit.owner && hostile(unit.owner,other.owner))) targets.push_back(id);
    }
    if (targets.empty()) return panel;
    panel.target=std::binary_search(targets.begin(),targets.end(),preferred)?preferred:targets.front();
    if (targets.size()>1) b[2]={Action::Target,first,cycle(targets,panel.target,true)};
    const auto& dest=visible.at(panel.target);
    b[3]={dest.harvest.depositKey?Action::Gather:dest.owner==unit.owner?Action::Deliver:Action::Attack,first,panel.target};
    return panel;
}
}
