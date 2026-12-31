#pragma once
#include "RTSMissionState.h"

namespace rts {
enum class Relation { Hostile, Neutral, Allied, JointVictory };
struct TeamRules {
    std::string west,east;
    int initial=0;
    bool sharedVictory=true;
    bool valid() const {
        return missionName(west) && missionName(east) && missionKey(west)!=missionKey(east) &&
               initial>=0 && initial<=2;
    }
};
struct TreatyOrder { int player,offer; };
struct Diplomacy {
    TeamRules teams{};
    int west=-1,east=-1,westOffer=0,eastOffer=0;
    bool practice=false;
    bool enabled() const { return west>=0; }
    bool accepts(int player,int offer) const {
        return enabled() && (player==west || (!practice && player==east)) &&
            offer>=0 && offer<=(teams.sharedVictory ? 3 : 2);
    }
    int agreement() const { return std::min(westOffer,eastOffer); }
    Relation between(int a,int b) const {
        if (a==b) return Relation::Allied;
        if (!enabled() || !((a==west && b==east) || (a==east && b==west))) return Relation::Hostile;
        return static_cast<Relation>(std::min(agreement(),2));
    }
    bool change(TreatyOrder order) {
        auto& own=order.player==west ? westOffer : eastOffer;
        if (own==order.offer) return false;
        // Breaking an agreement also withdraws the other side's old consent.
        if (practice || order.offer<agreement()) westOffer=eastOffer=order.offer;
        else own=order.offer;
        return true;
    }
};
}
