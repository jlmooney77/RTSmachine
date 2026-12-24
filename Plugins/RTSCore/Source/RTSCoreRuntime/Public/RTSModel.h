#pragma once
#include <cstdint>
#include "RTSNavigation.h"
#include "RTSEconomy.h"
#include <map>
#include <vector>
#include <utility>

namespace rts {
using Id = std::uint64_t;
enum class Capability { Move, Gather, Build, Produce, Attack };
struct Attributes {
    int maxHealth=100, cargoCapacity=0, gatherRate=0, buildRate=0, productKey=0;
    int damage=0, cooldownTicks=0;
    double rangeCm=0;
};
struct Definition {
    int key, lifetime;
    SpatialRules spatial{};
    double speed=500;
    Attributes attributes{};

    bool supports(Capability ability) const {
        switch (ability) {
        case Capability::Move: return !spatial.stationary;
        case Capability::Gather: return attributes.gatherRate>0;
        case Capability::Build: return attributes.buildRate>0;
        case Capability::Produce: return attributes.productKey>0;
        case Capability::Attack: return attributes.damage>0;
        }
        return false;
    }
    const char* invalidAttributes() const {
        const auto& a=attributes;
        if (a.maxHealth<=0) return "MaxHealth must be positive";
        if (a.cargoCapacity<0 || a.gatherRate<0 || (a.cargoCapacity>0)!=(a.gatherRate>0))
            return "CargoCapacity and GatherRate must both be positive or both zero";
        if (a.buildRate<0 || (spatial.stationary && (a.buildRate || a.gatherRate)))
            return "BuildRate must be nonnegative and workers must be mobile";
        if (a.productKey<0 || (a.productKey && !spatial.stationary))
            return "Production requires a stationary facility and positive product key";
        if (!std::isfinite(a.rangeCm) || a.rangeCm<0 || a.damage<0 || a.cooldownTicks<0 ||
            (a.damage>0)!=(a.rangeCm>0) || (a.damage>0)!=(a.cooldownTicks>0))
            return "Damage, RangeCm and CooldownTicks must all be positive or all zero";
        return nullptr;
    }
};

inline std::vector<Definition> prototypeTypes() {
    Definition worker{3,0};
    worker.speed=350;
    worker.attributes={80,50,5,2};
    Definition factory{4,0};
    factory.spatial.stationary=true;
    factory.attributes={600,0,0,0,5};
    Definition soldier{5,0};
    soldier.attributes={150,0,0,0,0,15,20,800};
    return {{1,0},{2,40},worker,factory,soldier};
}
struct Entity { int owner, key; Id age; int lifetime; Transform transform{}; Id discontinuity=0; };
enum class Action { Spawn, Destroy, SpawnAt, Teleport, Rotate, Move, AppendMove, Stop };
struct Command { Action action; int issuer; int key; Id target; Transform transform{}; bool keepAltitude=false; Id request=0; };
enum class Result { Created, Removed, Expired, Invalid, Missing, Forbidden, Teleported, Rotated, OutsideBounds, Restricted,
    Moving, Queued, Stopped, Arrived, Blocked, RouteFull, Moved };
struct Event { Id tick; Result result; Id id; int player; Id request=0; };

class Model {
    std::map<int,int> catalog;
    Bounds world{};
    std::map<Id,Entity> entities;
    std::vector<Command> pending;
    std::vector<Event> events;
    Id next=1, tick=0;
    double debt=0;
    int hz=20;
    bool ready=false, paused=false;

    Navigation navigation;
    std::map<int,Definition> types;
    std::map<Id,Route> routes;

    void advanceRoutes() {
        for (auto it=routes.begin();it!=routes.end();) {
            const Id id=it->first;
            auto& e=entities.at(id);
            auto& p=e.transform.position;
            auto& path=it->second;
            double remaining=types.at(e.key).speed/hz;
            bool moved=false;
            while (!path.empty() && remaining>0) {
                const auto goal=path.front();
                const auto b=goal.position;
                const double length=pathLength(p,b);
                if (length>0) {
                    const Vector3 delta{b.x-p.x,b.y-p.y,b.z-p.z};
                    faceTravel(e.transform.rotation,delta);
                    moved=true;
                    if (length>remaining) {
                        const double t=remaining/length;
                        p={p.x+t*delta.x,p.y+t*delta.y,p.z+t*delta.z};
                        break;
                    }
                }
                p=b;
                remaining-=length;
                path.pop_front();
                if (goal.destination) events.push_back({tick,Result::Arrived,id,e.owner});
            }
            if (moved) events.push_back({tick,Result::Moved,id,e.owner});
            if (path.empty()) it=routes.erase(it);
            else ++it;
        }
    }

    Economy ledger;
    void runTick() {
        ++tick;
        ledger.settle();
        for (auto it=entities.begin();it!=entities.end();) {
            auto& e=it->second;
            ++e.age;
            if (e.lifetime && e.age>=static_cast<Id>(e.lifetime)) {
                events.push_back({tick,Result::Expired,it->first,e.owner});
                routes.erase(it->first);
                it=entities.erase(it);
            } else ++it;
        }
        for (auto c:pending) apply(c);
        pending.clear();
        advanceRoutes();
    }
    void apply(Command c) {
        auto report=[&](Result r, Id id){ events.push_back({tick,r,id,c.issuer,c.request}); };
        if (c.issuer<0) return report(Result::Invalid,c.target);
        if (c.action==Action::Spawn || c.action==Action::SpawnAt) {
            if (c.target || !catalog.count(c.key) || !next) return report(Result::Invalid,c.target);
            const auto& policy=types.at(c.key).spatial;
            Transform pose=c.action==Action::Spawn ? Transform{policy.spawn,{}} : c.transform;
            if (!pose.position.valid() || !pose.rotation.normalize()) return report(Result::Invalid,0);
            if (!world.contains(pose.position)) return report(Result::OutsideBounds,0);
            if (!policy.allows(pose.position)) return report(Result::Restricted,0);
            const Id id=next++;
            entities.emplace(id,Entity{c.issuer,c.key,0,catalog.at(c.key),pose});
            return report(Result::Created,id);
        }
        if (c.key || !c.target || (c.action!=Action::Destroy &&
            c.action!=Action::Teleport && c.action!=Action::Rotate && c.action!=Action::Move &&
            c.action!=Action::AppendMove && c.action!=Action::Stop))
            return report(Result::Invalid,c.target);
        auto it=entities.find(c.target);
        if (it==entities.end()) return report(Result::Missing,c.target);
        auto& entity=it->second;
        if (entity.owner!=c.issuer) return report(Result::Forbidden,c.target);
        const auto& policy=types.at(entity.key).spatial;
        if (c.action!=Action::Destroy && !types.at(entity.key).supports(Capability::Move)) return report(Result::Restricted,c.target);
        if (c.action==Action::Stop) {
            routes.erase(c.target);
            return report(Result::Stopped,c.target);
        }
        if (c.action==Action::Move || c.action==Action::AppendMove) {
            const auto current=routes.find(c.target);
            const bool append=c.action==Action::AppendMove && current!=routes.end();
            const Vector3 start=append ? current->second.back().position : entity.transform.position;
            auto goal=c.transform.position;
            if (c.keepAltitude) goal.z=start.z;
            if (!goal.valid()) return report(Result::Invalid,c.target);
            if (!world.contains(goal)) return report(Result::OutsideBounds,c.target);
            if (!policy.allows(goal)) return report(Result::Restricted,c.target);
            auto path=navigation.plan(start,goal);
            if (path.empty()) return report(Result::Blocked,c.target);
            if (append) {
                auto& queue=current->second;
                if (queue.size()+path.size()>256) return report(Result::RouteFull,c.target);
                queue.insert(queue.end(),path.begin(),path.end());
            } else routes[c.target]=std::move(path);
            return report(append ? Result::Queued : Result::Moving,c.target);
        }
        if (c.action==Action::Teleport) {
            const auto p=c.transform.position;
            if (!p.valid()) return report(Result::Invalid,c.target);
            if (!world.contains(p)) return report(Result::OutsideBounds,c.target);
            if (!policy.allows(p)) return report(Result::Restricted,c.target);
            routes.erase(c.target);
            entity.transform.position=p;
            entity.discontinuity=tick;
            return report(Result::Teleported,c.target);
        }
        if (c.action==Action::Rotate) {
            if (!c.transform.rotation.normalize()) return report(Result::Invalid,c.target);
            entity.transform.rotation=c.transform.rotation;
            return report(Result::Rotated,c.target);
        }
        routes.erase(c.target);
        entities.erase(it);
        report(Result::Removed,c.target);
    }
public:
    Economy& economy() { return ledger; }
    bool configure(int rate,const std::vector<Definition>& defs,Bounds limits={},
                   const std::vector<Barrier>& obstacles={},double clearance=0) {
        if (ready || !limits.valid() || rate<1 || rate>120 || defs.empty()) return false;
        std::map<int,int> proposed;
        std::map<int,Definition> checked;
        for (const auto& d:defs) {
            if (d.invalidAttributes() || !std::isfinite(d.speed) || d.speed<=0 || !d.spatial.valid(limits) || d.key<=0 || d.lifetime<0 || !proposed.emplace(d.key,d.lifetime).second)
                return false;
            checked.emplace(d.key,d);
        }
        for (const auto& d:defs) {
            if (!d.supports(Capability::Produce)) continue;
            const auto product=checked.find(d.attributes.productKey);
            if (product==checked.end() || !product->second.supports(Capability::Move)) return false;
        }
        if (!navigation.setup(limits,obstacles,clearance)) return false;
        types=std::move(checked);
        world=limits;
        catalog=std::move(proposed);
        hz=rate;
        ready=true; return true;
    }
    const auto& barriers() const { return navigation.barriers(); }
    const Route* route(Id id) const {
        const auto it=routes.find(id);
        return it==routes.end() ? nullptr : &it->second;
    }
    const Bounds& bounds() const { return world; }
    std::vector<Id> nearby(Vector3 center,double radius,DistanceMode mode=DistanceMode::XYZ) const {
        std::vector<Id> hits;
        if (!center.valid() || !std::isfinite(radius) || radius<0) return hits;
        for (const auto& pair:entities) {
            const auto p=pair.second.transform.position;
            const double dz=mode==DistanceMode::XY ? 0 : p.z-center.z;
            if (std::hypot(std::hypot(p.x-center.x,p.y-center.y),dz)<=radius)
                hits.push_back(pair.first);
        }
        return hits;
    }
    static constexpr size_t commandLimit=1024;
    bool submit(Command c) {
        if (!ready || pending.size()>=commandLimit) return false;
        pending.push_back(c);
        return true;
    }
    int rate() const { return hz; }
    bool isPaused() const { return paused; }
    void setPaused(bool value) { paused=value; }
    auto queued() const { return pending.size(); }
    const Definition* definition(int key) const {
        const auto it=types.find(key);
        return it==types.end() ? nullptr : &it->second;
    }
    const auto& definitions() const { return catalog; }
    bool step() {
        if (!ready || !paused) return false;
        runTick();
        return true;
    }
    void advance(double seconds) { advance(seconds,[]{}); }
    template<class AfterTick>
    void advance(double seconds,AfterTick afterTick) {
        if (paused || !ready || !(seconds>0)) return;
        debt+=seconds*hz;
        for (int i=0;i<8 && !paused && debt>=1;++i) {
            debt-=1;
            runTick();
            afterTick();
        }
    }
    auto drain() { return std::exchange(events,std::vector<Event>{}); }
    Id time() const { return tick; }
    const auto& state() const { return entities; }
};
}
