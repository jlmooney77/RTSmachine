#pragma once
#include "RTSTerritory.h"

namespace rts {
enum class VictoryMode { Headquarters, Elimination, Hill };

struct GameModeRules {
    std::string id{};
    VictoryMode kind=VictoryMode::Headquarters;
    std::string hill{};
    int holdTicks=0;
    bool enabled() const { return !id.empty(); }
    bool valid() const {
        if (!missionName(id)) return false;
        if (kind==VictoryMode::Hill) return missionName(hill) && holdTicks>0 && holdTicks<=72000;
        return (kind==VictoryMode::Headquarters || kind==VictoryMode::Elimination) &&
            hill.empty() && holdTicks==0;
    }
    bool scores(const TerritorySpec& zone) const {
        return kind==VictoryMode::Hill && missionKey(zone.id)==missionKey(hill);
    }
};

struct HillScore {
    int player=-1,ticks=0;
    // An empty zone retains economic ownership but cannot score a victory.
    bool advance(int occupant,const Territory& zone) {
        const int next=occupant==zone.owner && !zone.contested && zone.claimant<0 ? occupant : -1;
        if (next<0 && player<0) return false;
        ticks=next<0 ? 0 : next==player ? ticks+1 : 1;
        player=next;
        return true;
    }
};
}
