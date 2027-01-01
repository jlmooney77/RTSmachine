#pragma once
#include "RTSNavigation.h"
#include "RTSMissionState.h"
#include "RTSResearch.h"

namespace rts {
struct AIProfile {
    std::string id;
    int interval=10, budget=2, engagement=1000;
    std::vector<Vector3> posts{};
    int wave=0;
    Vector3 factory{},outpost{},rally{};
    std::vector<std::string> research{};
    bool supportsTree(const TechTree& tree) const {
        ResearchState planned;
        planned.tree=tree;
        for (const auto& name:research) {
            const auto key=missionKey(name);
            const auto it=tree.find(key);
            if (it==tree.end() || !planned.eligible(it->second)) return false;
            planned.completed.insert(key);
        }
        return !planned.locked(5);
    }
    bool strategic() const { return wave>0; }
    bool enabled() const { return !id.empty(); }
    bool valid(const Bounds& world) const {
        if (!missionName(id) || interval<1 || interval>1200 || budget<1 || budget>16 ||
            engagement<1 || engagement>100000 || posts.empty() || posts.size()>16) return false;
        if (wave<0 || wave>16 || research.size()>32 || (!wave && !research.empty())) return false;
        if (strategic()) {
            if (budget<2 || !world.contains(factory) || !world.contains(outpost) || !world.contains(rally) ||
                pathLength(factory,outpost)<1. || posts.size()!=1) return false;
            std::set<std::string> seen;
            for (const auto& name:research)
                if (!missionName(name) || !seen.insert(missionKey(name)).second) return false;
        }
        for (size_t i=0;i<posts.size();++i) {
            if (!world.contains(posts[i])) return false;
            for (size_t j=0;j<i;++j)
                if (pathLength(posts[i],posts[j])<1.) return false;
        }
        return true;
    }
};

// The planner has no world pointer. Supply only controlled units and live,
// hostile contacts, never foreign orders, balances or fog memory.
struct AIContact { std::uint64_t id; Vector3 position; bool objective=false; };
struct AIUnit { std::uint64_t id; Vector3 position; bool moving,engaged; };
struct AIObservation {
    std::vector<AIUnit> units;
    std::vector<AIContact> contacts;
};
struct AIIntent {
    std::uint64_t unit,target;
    Vector3 destination;
};
struct AIStats {
    std::uint64_t decisions=0,moves=0,attacks=0,rejected=0,lastTick=0;
    std::uint64_t gathers=0,builds=0,studies=0,training=0;
    bool attacking=false;
};
class AIPlanner {
    friend class SimulationArchive;
    std::map<std::uint64_t,size_t> post;
    std::uint64_t cursor=0;
public:
    // Observations from the model are sorted by entity ID. Rotate the first
    // candidate after each order so one obstructed unit cannot starve the rest.
    std::vector<AIIntent> decide(const AIProfile& profile,const AIObservation& view) {
        std::vector<AIIntent> orders;
        if (profile.posts.empty()) return orders;
        std::set<std::uint64_t> present;
        for (const auto& u:view.units) present.insert(u.id);
        for (auto it=post.begin();it!=post.end();)
            if (!present.count(it->first)) it=post.erase(it); else ++it;
        const auto first=std::upper_bound(view.units.begin(),view.units.end(),cursor,
            [](auto id,const AIUnit& u){return id<u.id;});
        const size_t start=static_cast<size_t>(first-view.units.begin());
        for (size_t i=0;i<view.units.size() && orders.size()<static_cast<size_t>(profile.budget);++i) {
            const auto& unit=view.units[(start+i)%view.units.size()];
            if (unit.engaged) continue;
            double nearest=profile.engagement;
            std::uint64_t target=0;
            bool priority=false;
            for (const auto& enemy:view.contacts) {
                const bool objective=profile.strategic() && enemy.objective;
                if (priority && !objective) continue;
                const double d=pathLength(unit.position,enemy.position);
                if ((objective && !priority && d<=profile.engagement) ||
                    d<nearest || (d==nearest && (!target || enemy.id<target))) {
                    priority=objective;
                    target=enemy.id;
                    nearest=d;
                }
            }
            if (target) orders.push_back({unit.id,target,{}});
            else {
                if (unit.moving) continue;
                auto& next=post[unit.id];
                next%=profile.posts.size();
                if (pathLength(unit.position,profile.posts[next])<1.) {
                    if (profile.posts.size()==1) continue;
                    next=(next+1)%profile.posts.size();
                }
                orders.push_back({unit.id,0,profile.posts[next]});
            }
            cursor=unit.id;
        }
        return orders;
    }
};
}
