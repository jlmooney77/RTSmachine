#pragma once
#include "RTSFaction.h"
#include <array>
#include <set>

namespace rts {
// Settings revisions invalidate old approvals. Readiness itself does not
// change the revision, so both seats can approve the same snapshot at once.
struct Lobby {
    enum Action { Map, Teams, Fog, Observers, West, East, Swap, Role, Ready, Start, Wait };
    struct Seat { int owner=0, faction=0; bool ready=false; };
    std::array<Seat,2> seats{};
    std::set<int> watching;
    int leader=0,revision=1,relation=0;
    bool reserved=false,open=true,fog=true,divide=false,started=false;
    int side(int owner) const {
        if (owner<=0) return -1;
        for (int i=0;i<2;++i) if (seats[i].owner==owner) return i;
        return -1;
    }
    void changed() {
        ++revision;
        for (auto& seat:seats) seat.ready=false;
    }
    bool join(int id,bool observer=false) {
        if (id<=0 || started || side(id)>=0 || watching.count(id)) return false;
        int slot=reserved ? id-1 : (!seats[0].owner ? 0 : 1);
        if (slot>1 || (reserved && observer)) return false;
        if (observer || seats[slot].owner) {
            if (reserved || !open || watching.size()>=4) return false;
            watching.insert(id);
            return true;
        }
        seats[slot].owner=id;
        if (!leader) leader=id;
        changed();
        return true;
    }
    void leave(int id) {
        if (started || watching.erase(id)) return;
        const int slot=side(id);
        if (slot<0) return;
        seats[slot].owner=0;
        if (leader==id) leader=seats[1-slot].owner;
        changed();
    }
    bool approved() const {
        return !started && seats[0].owner && seats[1].owner && seats[0].ready && seats[1].ready;
    }
    bool allowed(int id,int action) const {
        if (started || id<=0) return false;
        const int i=side(id);
        if (action==Role && !reserved) {
            if (i<0) return watching.count(id) && (!seats[0].owner || !seats[1].owner);
            return id!=leader && open && watching.size()<4;
        }
        if (i<0) return false;
        if (action==Ready || action==Wait) return true;
        if (action==West || action==East) return i==action-West;
        if (id!=leader) return false;
        switch (action) {
        case Map: case Teams: case Fog: return true;
        case Observers: return !reserved && watching.empty();
        case Swap: return !reserved && seats[1-i].owner;
        case Start: return approved();
        default: return false;
        }
    }
    bool apply(int id,int version,int action,int factions) {
        if (version!=revision || !allowed(id,action)) return false;
        switch (action) {
        case Map: divide=!divide; break;
        case Teams: relation=(relation+1)%3; break;
        case Fog: fog=!fog; break;
        case Observers: open=!open; break;
        case West: case East: {
            if (factions<2) return false;
            auto& slot=seats[action-West];
            slot.faction=(slot.faction+1)%factions;
            break;
        }
        case Swap: std::swap(seats[0],seats[1]); break;
        case Role: {
            const bool observer=side(id)>=0;
            leave(id);
            return join(id,observer);
        }
        case Ready: case Wait: seats[side(id)].ready=action==Ready; return true;
        case Start: started=true; return true;
        default: return false;
        }
        changed();
        return true;
    }
    TeamRules teams() const { return {"Dawn","Dusk",relation,true}; }
    SightRules sight() const { return fog ? SightRules{900,1100,200,false} : SightRules{}; }
    std::vector<Barrier> terrain() const {
        auto blocks=referenceObstacles();
        if (divide) blocks.push_back({-650,-180,650,180});
        return blocks;
    }
    // The caller commits the prepared model only after every rule and both
    // deployments succeed. No live account or entity exists during setup.
    bool prepare(Model& game,const Faction& west,const Faction& east) const {
        const int a=seats[0].owner,b=seats[1].owner;
        return approved() && game.configure(20,referenceTypes(),{},terrain(),160,2,headquarters) &&
            configureNativeEconomy(game.economy()) && west.assign(game,a) && east.assign(game,b) &&
            validDeployment(game,-1,west.starters) && validDeployment(game,1,east.starters) &&
            game.bindTeams(teams(),a,b) && (!fog || game.bindSight(sight(),a,b)) &&
            deployBases(game,a,b,west.starters,east.starters) && game.setPaused(true) &&
            game.step() && game.outcome().started && game.state().size()==10+west.starters.size()+east.starters.size() &&
            game.setPaused(false);
    }
};
}
