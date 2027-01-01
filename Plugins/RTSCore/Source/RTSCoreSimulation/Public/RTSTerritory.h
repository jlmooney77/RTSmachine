#pragma once
#include "RTSSpatial.h"
#include "RTSMissionState.h"

namespace rts {
struct TerritorySpec {
    std::string id;
    Bounds box;
    int captureTicks, period, resource, amount;
};

inline bool validTerritories(const std::vector<TerritorySpec>& specs,const Bounds& world) {
    if (specs.size()>8) return false;
    std::set<std::string> names;
    for (const auto& s:specs)
        if (!missionName(s.id) || !names.insert(missionKey(s.id)).second ||
            !s.box.valid() || !world.contains(s.box.lower) || !world.contains(s.box.upper) ||
            s.captureTicks<1 || s.captureTicks>72000 || s.period<20 || s.period>72000 ||
            (s.resource!=1 && s.resource!=2) || s.amount<1 || s.amount>10000) return false;
    return true;
}

struct Territory {
    TerritorySpec spec;
    int owner=-1, claimant=-1, progress=0;
    bool contested=false;
    int elapsed=0;

    // Both seats compete for exclusive income. Allies cannot displace an incumbent.
    void advance(int west,int east,bool allied,bool westHere,bool eastHere) {
        contested=westHere && eastHere && !(allied && owner>=0);
        const int sole=westHere ? west : eastHere ? east : -1;
        const int next=contested || sole==owner || (allied && owner>=0) ? -1 : sole;
        if (claimant!=next) progress=0;
        claimant=next;
        if (claimant>=0 && ++progress==spec.captureTicks) {
            owner=claimant;
            elapsed=progress=0;
            claimant=-1;
        }
    }
};
}
