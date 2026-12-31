#pragma once
#include "RTSNavigation.h"
#include "RTSMissionState.h"

namespace rts {
enum class Shape : unsigned char { Default, Line, Wedge, Column, Free };

inline const char* shapeName(Shape shape) {
    switch (shape) {
    case Shape::Default: return "Default";
    case Shape::Line: return "Line";
    case Shape::Wedge: return "Wedge";
    case Shape::Column: return "Column";
    case Shape::Free: return "Free";
    }
    return "";
}
inline bool parseShape(const std::string& name,Shape& result) {
    for (auto mode:{Shape::Default,Shape::Line,Shape::Wedge,Shape::Column,Shape::Free})
        if (missionKey(name)==missionKey(shapeName(mode))) { result=mode; return true; }
    return false;
}

struct FormationRules {
    Shape shape=Shape::Default;
    int spacing=0;
    bool enabled() const { return shape!=Shape::Default; }
    bool valid(const NavigationRules& lanes) const {
        return lanes.enabled() && shape>=Shape::Line && shape<=Shape::Column &&
            spacing>=2*lanes.spacing && spacing<=2000;
    }
};
struct FormationOrder {
    int player;
    std::vector<std::uint64_t> members;
    Vector3 goal;
    Shape shape;
    bool append;
    std::uint64_t request;
};

// Inputs follow entity ID order. Center the pattern around the requested point,
// then assign front/central slots first, breaking equal-distance ties by ID.
inline std::vector<Vector3> formationSlots(const std::vector<Vector3>& starts,Vector3 goal,Shape shape,int spacing) {
    const size_t n=starts.size();
    if (n<2 || n>64 || spacing<=0 || shape<Shape::Line || shape>Shape::Column) return {};
    Vector3 center{};
    for (auto p:starts) { center.x+=p.x/n; center.y+=p.y/n; }
    const double dx=goal.x-center.x,dy=goal.y-center.y,length=std::hypot(dx,dy);
    const double fx=length>1.e-6 ? dx/length : 0.,fy=length>1.e-6 ? dy/length : 1.;
    std::vector<Vector3> offsets,slots(n);
    double meanX=0,meanY=0;
    for (size_t i=0;i<n;++i) {
        const double rank=double((i+1)/2);
        const double x=shape==Shape::Line ? double(i)-(n-1)*.5 :
            shape==Shape::Wedge ? (i%2 ? -rank : rank) : 0.;
        const double y=shape==Shape::Column ? -double(i) : shape==Shape::Wedge ? -rank : 0.;
        offsets.push_back({x,y,0});
        meanX+=x/n;
        meanY+=y/n;
    }
    if (shape==Shape::Line)
        std::stable_sort(offsets.begin(),offsets.end(),[](auto a,auto b){return std::abs(a.x)<std::abs(b.x);});
    std::vector<bool> taken(n);
    for (auto offset:offsets) {
        const double side=(offset.x-meanX)*spacing,forward=(offset.y-meanY)*spacing;
        Vector3 slot{goal.x+side*fy+forward*fx,goal.y-side*fx+forward*fy,0};
        size_t best=n;
        double cost=0;
        for (size_t i=0;i<n;++i) if (!taken[i]) {
            const double d=std::hypot(starts[i].x-slot.x,starts[i].y-slot.y);
            if (best==n || d<cost) { best=i; cost=d; }
        }
        taken[best]=true;
        slot.z=starts[best].z;
        slots[best]=slot;
    }
    return slots;
}
}
