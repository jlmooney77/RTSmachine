#pragma once
#include "RTSModel.h"
#include <algorithm>
#include <array>
#include <set>

namespace rts {
using SelectionIds=std::set<Id>;
enum class SelectionOp { Replace, Add, Toggle };

class Selection {
    SelectionIds current;
    std::array<SelectionIds,10> groups;
public:
    const SelectionIds& ids() const { return current; }
    void apply(const SelectionIds& hits,SelectionOp op) {
        if (op==SelectionOp::Replace) current.clear();
        for (Id id:hits) {
            if (!id) continue;
            if (op==SelectionOp::Toggle && current.erase(id)) continue;
            current.insert(id);
        }
    }
    void forget(Id id) {
        current.erase(id);
        for (auto& group:groups) group.erase(id);
    }
    bool save(unsigned slot) {
        if (slot>=groups.size()) return false;
        groups[slot]=current;
        return true;
    }
    bool recall(unsigned slot,bool add=false) {
        if (slot>=groups.size()) return false;
        apply(groups[slot],add ? SelectionOp::Add : SelectionOp::Replace);
        return true;
    }
};

struct SelectionRect {
    double x0,y0,x1,y1;
    bool drag() const { return std::hypot(x1-x0,y1-y0)>=5.; }
    bool contains(double x,double y) const {
        return x>=std::min(x0,x1) && x<=std::max(x0,x1) &&
               y>=std::min(y0,y1) && y<=std::max(y0,y1);
    }
};

// Transform the ray into mesh space without renormalizing it. The returned
// parameter still measures distance along the original unit world ray.
inline bool rayBox(Vector3 origin,Vector3 direction,Bounds box,double& closest) {
    double nearT=0,farT=closest;
    auto axis=[&](double p,double v,double lo,double hi) {
        if (std::abs(v)<1e-12) return p>=lo && p<=hi;
        double a=(lo-p)/v,b=(hi-p)/v;
        if (a>b) std::swap(a,b);
        nearT=std::max(nearT,a);
        farT=std::min(farT,b);
        return nearT<=farT;
    };
    if (!axis(origin.x,direction.x,box.lower.x,box.upper.x) ||
        !axis(origin.y,direction.y,box.lower.y,box.upper.y) ||
        !axis(origin.z,direction.z,box.lower.z,box.upper.z) || nearT>=closest)
        return false;
    closest=nearT;
    return true;
}
}
