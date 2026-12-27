#pragma once
#include "RTSEconomy.h"
#include "RTSUpgrade.h"
#include "RTSMissionState.h"

namespace rts {
struct Technology {
    std::string id;
    Amounts costs;
    int ticks=0;
    std::vector<std::string> prerequisites{};
    std::vector<int> unlocks{};
    int schema=1;
    std::vector<Upgrade> upgrades{};
};
using TechTree=std::map<std::string,Technology>;

struct TechnologyCatalog {
    TechTree entries;
    std::string add(const Economy& bank,Technology tech) {
        if (tech.schema!=1 || !missionName(tech.id) || tech.ticks<=0 ||
            tech.costs.empty() || !bank.validOpening(tech.costs)) return "Invalid technology "+tech.id;
        for (auto item:tech.costs)
            if (item.second<=0) return "Invalid price for "+tech.id;
        std::set<std::string> seen;
        for (const auto& ref:tech.prerequisites)
            if (!missionName(ref) || !seen.insert(missionKey(ref)).second)
                return "Invalid prerequisite for "+tech.id;
        std::set<int> units;
        for (int key:tech.unlocks)
            if (key<=0 || !units.insert(key).second) return "Invalid unlock for "+tech.id;
        const auto key=missionKey(tech.id);
        if (!entries.emplace(key,std::move(tech)).second) return "Duplicate technology "+key;
        return {};
    }
    // Remove reachable roots in dependency order, including unused definitions.
    std::string validate() const {
        std::map<std::string,size_t> remaining;
        std::map<std::string,std::vector<std::string>> children;
        std::vector<std::string> ready;
        for (const auto& pair:entries) {
            const auto& deps=pair.second.prerequisites;
            remaining[pair.first]=deps.size();
            if (deps.empty()) ready.push_back(pair.first);
            for (const auto& ref:deps) {
                if (!entries.count(missionKey(ref))) return "Unknown prerequisite "+ref;
                children[missionKey(ref)].push_back(pair.first);
            }
        }
        while (!ready.empty()) {
            const auto key=ready.back();
            ready.pop_back();
            for (const auto& child:children[key])
                if (!--remaining.at(child)) ready.push_back(child);
        }
        for (const auto& pair:remaining)
            if (pair.second) return "Technology cycle blocking "+pair.first;
        return {};
    }
};

struct ResearchOrder { int player; std::string id; bool cancel; };
struct ResearchNotice { int player; std::string text; };
struct ResearchState {
    TechTree tree;
    std::set<std::string> completed;
    std::string active;
    int progress=0;
    bool eligible(const Technology& tech) const {
        for (const auto& ref:tech.prerequisites)
            if (!completed.count(missionKey(ref))) return false;
        return true;
    }
    bool locked(int unit) const {
        for (const auto& item:tree) {
            const auto& keys=item.second.unlocks;
            if (!completed.count(item.first) && std::find(keys.begin(),keys.end(),unit)!=keys.end()) return true;
        }
        return false;
    }
    // One hold per commander. Player zero is valid, job zero is reserved.
    static std::uint64_t job(int player) { return static_cast<std::uint64_t>(player)+1; }
    std::string finish(Economy& bank,int player,bool refund) {
        if (active.empty()) return "Research idle";
        if (!bank.settleJob(JobKind::Research,job(player),refund)) return "Research settlement failed";
        const auto& tech=tree.at(active);
        if (!refund) completed.insert(active);
        active.clear();
        progress=0;
        return (refund ? "Research refunded " : "Research completed ")+tech.id;
    }
    std::string apply(Economy& bank,const ResearchOrder& order) {
        if (order.cancel) return finish(bank,order.player,true);
        const auto key=missionKey(order.id);
        const auto it=tree.find(key);
        if (it==tree.end()) return "Research unknown "+order.id;
        const auto& tech=it->second;
        if (completed.count(key)) return "Research already completed "+tech.id;
        if (!active.empty()) return "Research busy "+tree.at(active).id;
        if (!eligible(tech)) return "Research prerequisites missing "+tech.id;
        if (!bank.reserveCosts(JobKind::Research,job(order.player),order.player,tech.costs))
            return "Research unaffordable "+tech.id;
        active=key;
        return "Research started "+tech.id;
    }
};
}
