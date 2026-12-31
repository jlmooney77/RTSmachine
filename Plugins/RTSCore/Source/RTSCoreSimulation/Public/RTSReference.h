#pragma once
#include "RTSModel.h"

namespace rts {
inline constexpr int headquarters=12;
inline constexpr double baseY=1750;

inline std::vector<Barrier> referenceObstacles() {
    std::vector<Barrier> obstacles;
    for (double y:{-2540.,2540.}) obstacles.push_back({255,y-145,545,y+145});
    return obstacles;
}

inline std::vector<Definition> referenceTypes() {
    auto types=prototypeTypes();
    for (auto& d:types) {
        if (d.key==6) d.stock=400;
        if (d.key==7) d.stock=200;
    }
    Definition hq{headquarters,0};
    hq.spatial.stationary=true;
    hq.attributes.maxHealth=150;
    types.push_back(hq);
    return types;
}

inline bool validDeployment(const Model& model,int side,const std::vector<int>& starters) {
    for (size_t i=0;i<starters.size();++i)
        if (!model.clearFor(starters[i],{0,(1150.+450.*i)*side,0})) return false;
    for (auto p:std::initializer_list<Vector3>{{420,1600,0},{550,920,0},{1080,1450,0},{1030,2140,0}}) {
        p.y*=side;
        if (!model.clearFor(3,p)) return false;
    }
    return true;
}

inline bool deployBases(Model& model,int west,int east,const std::vector<int>& westUnits={3,3,3},
                        const std::vector<int>& eastUnits={3,3,3}) {
    if (west<0 || east<0 || west==east || model.queued() || !model.state().empty() ||
        !model.definition(headquarters)) return false;
    for (int owner:{west,east}) {
        const double side=owner==west ? -1. : 1.;
        auto place=[&](int key,double x,double y) {
            return model.submit({Action::SpawnAt,owner,key,0,{{x,y*side,0},{}}});
        };
        if (!place(headquarters,400,2540)) return false;
        const auto& units=owner==west ? westUnits : eastUnits;
        for (size_t i=0;i<units.size();++i)
            if (!place(units[i],0,1150.+450.*i)) return false;
        if (!place(8,420,1600) || !place(6,550,920) ||
            !place(6,1080,1450) || !place(7,1030,2140)) return false;
    }
    return true;
}

// Logical coordinates shared by the canvas and input, including ultrawide views.
struct CommandLayout {
    double scale,left,bottom,top;
    CommandLayout(double width,double height) {
        scale=std::max(.01,std::min(width/1280.,height/720.));
        left=(width-1232*scale)/2;
        top=16*scale;
        bottom=height-112*scale;
    }
    int hit(double x,double y) const {
        x=(x-left)/scale;
        if (x<0 || x>=1232) return -1;
        if (y>=top && y<top+55*scale) return 0;
        y=(y-bottom)/scale;
        if (y<0 || y>=96) return -1;
        if (y>=18 && y<78 && x>=556 && x<1216) {
            const int offset=static_cast<int>(x-556);
            if (offset%132<124) return 1+offset/132;
        }
        return 0;
    }
};
}
