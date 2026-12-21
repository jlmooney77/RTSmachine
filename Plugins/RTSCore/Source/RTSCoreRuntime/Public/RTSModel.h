#pragma once
#include <cstdint>
#include <map>
#include <vector>
#include <utility>

namespace rts {
using Id = std::uint64_t;
struct Definition { int key, lifetime; }; // zero lifetime persists
struct Entity { int owner, key; Id age; int lifetime; };
enum class Action { Spawn, Destroy };
struct Command { Action action; int issuer; int key; Id target; };
enum class Result { Created, Removed, Expired, Invalid, Missing, Forbidden };
struct Event { Id tick; Result result; Id id; int player; };

class Model {
    std::map<int,int> catalog;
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
        if (c.action==Action::Spawn && !c.target && catalog.count(c.key) && next) {
            const Id id=next++;
            entities.emplace(id,Entity{c.issuer,c.key,0,catalog.at(c.key)});
            return report(Result::Created,id);
        }
        if (c.action!=Action::Destroy || c.key || !c.target)
            return report(Result::Invalid,c.target);
        auto it=entities.find(c.target);
        if (it==entities.end()) return report(Result::Missing,c.target);
        if (it->second.owner!=c.issuer) return report(Result::Forbidden,c.target);
        entities.erase(it);
        report(Result::Removed,c.target);
    }
public:
    bool configure(int rate,const std::vector<Definition>& defs) {
        if (ready || rate<1 || rate>120 || defs.empty()) return false;
        std::map<int,int> proposed;
        for (auto d:defs)
            if (d.key<=0 || d.lifetime<0 || !proposed.emplace(d.key,d.lifetime).second)
                return false;
        catalog=std::move(proposed);
        hz=rate;
        ready=true; return true;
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
