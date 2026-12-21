#pragma once
#include <cstdint>
#include "RTSSpatial.h"
#include <map>
#include <vector>
#include <utility>

namespace rts {
using Id = std::uint64_t;
struct Definition { int key, lifetime; SpatialRules spatial{}; }; // zero lifetime persists
struct Entity { int owner, key; Id age; int lifetime; Transform transform{}; };
enum class Action { Spawn, Destroy, SpawnAt, Teleport, Rotate };
struct Command { Action action; int issuer; int key; Id target; Transform transform{}; };
enum class Result { Created, Removed, Expired, Invalid, Missing, Forbidden, Teleported, Rotated, OutsideBounds, Restricted };
struct Event { Id tick; Result result; Id id; int player; };

class Model {
    std::map<int,int> catalog;
    Bounds world{};
    std::map<int,SpatialRules> rules;
    std::map<Id,Entity> entities;
    std::vector<Command> pending;
    std::vector<Event> events;
    Id next=1, tick=0;
    double debt=0;
    int hz=20;
    bool ready=false, paused=false;

    void runTick() {
        ++tick;
        for (auto it=entities.begin();it!=entities.end();) {
            auto& e=it->second;
            ++e.age;
            if (e.lifetime && e.age>=static_cast<Id>(e.lifetime)) {
                events.push_back({tick,Result::Expired,it->first,e.owner});
                it=entities.erase(it);
            } else ++it;
        }
        for (auto c:pending) apply(c);
        pending.clear();
    }
    void apply(Command c) {
        auto report=[&](Result r, Id id){ events.push_back({tick,r,id,c.issuer}); };
        if (c.issuer<0) return report(Result::Invalid,c.target);
        if (c.action==Action::Spawn || c.action==Action::SpawnAt) {
            if (c.target || !catalog.count(c.key) || !next) return report(Result::Invalid,c.target);
            const auto& policy=rules.at(c.key);
            Transform pose=c.action==Action::Spawn ? Transform{policy.spawn,{}} : c.transform;
            if (!pose.position.valid() || !pose.rotation.normalize()) return report(Result::Invalid,0);
            if (!world.contains(pose.position)) return report(Result::OutsideBounds,0);
            if (!policy.allows(pose.position)) return report(Result::Restricted,0);
            const Id id=next++;
            entities.emplace(id,Entity{c.issuer,c.key,0,catalog.at(c.key),pose});
            return report(Result::Created,id);
        }
        if (c.key || !c.target || (c.action!=Action::Destroy &&
            c.action!=Action::Teleport && c.action!=Action::Rotate))
            return report(Result::Invalid,c.target);
        auto it=entities.find(c.target);
        if (it==entities.end()) return report(Result::Missing,c.target);
        auto& entity=it->second;
        if (entity.owner!=c.issuer) return report(Result::Forbidden,c.target);
        const auto& policy=rules.at(entity.key);
        if (c.action!=Action::Destroy && policy.stationary) return report(Result::Restricted,c.target);
        if (c.action==Action::Teleport) {
            const auto p=c.transform.position;
            if (!p.valid()) return report(Result::Invalid,c.target);
            if (!world.contains(p)) return report(Result::OutsideBounds,c.target);
            if (!policy.allows(p)) return report(Result::Restricted,c.target);
            entity.transform.position=p;
            return report(Result::Teleported,c.target);
        }
        if (c.action==Action::Rotate) {
            if (!c.transform.rotation.normalize()) return report(Result::Invalid,c.target);
            entity.transform.rotation=c.transform.rotation;
            return report(Result::Rotated,c.target);
        }
        entities.erase(it);
        report(Result::Removed,c.target);
    }
public:
    bool configure(int rate,const std::vector<Definition>& defs,Bounds limits={}) {
        if (ready || !limits.valid() || rate<1 || rate>120 || defs.empty()) return false;
        std::map<int,int> proposed;
        for (auto d:defs)
            if (!d.spatial.valid(limits) || d.key<=0 || d.lifetime<0 || !proposed.emplace(d.key,d.lifetime).second)
                return false;
        world=limits;
        for (const auto& d:defs) rules.emplace(d.key,d.spatial);
        catalog=std::move(proposed);
        hz=rate;
        ready=true; return true;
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
    bool submit(Command c) {
        if (!ready || pending.size()>=1024) return false;
        pending.push_back(c);
        return true;
    }
    int rate() const { return hz; }
    bool isPaused() const { return paused; }
    void setPaused(bool value) { paused=value; }
    auto queued() const { return pending.size(); }
    const auto& definitions() const { return catalog; }
    bool step() {
        if (!ready || !paused) return false;
        runTick();
        return true;
    }
    void advance(double seconds) {
        if (paused || !ready || !(seconds>0)) return;
        debt+=seconds*hz;
        for (int i=0;i<8 && debt>=1;++i) {
            debt-=1;
            runTick();
        }
    }
    auto drain() { return std::exchange(events,std::vector<Event>{}); }
    Id time() const { return tick; }
    const auto& state() const { return entities; }
};
}
