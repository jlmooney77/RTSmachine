#pragma once
#include "RTSModel.h"
#include <set>

namespace rts {
// Render samples are separate from authoritative simulation state.
struct ClientView {
    struct Track {
        Id tick=0;
        Transform start{},goal{};
        double elapsed=0;
    };
    std::map<Id,Entity> visible;
    std::map<Id,Track> tracks;
    std::set<Id> active;
    static constexpr double interval=.10;

    bool receive(Id id,Id tick,const Entity& incoming) {
        auto it=visible.find(id);
        auto& track=tracks[id];
        if (it!=visible.end() && tick<=track.tick) return false;
        const bool snap=it==visible.end() || it->second.discontinuity!=incoming.discontinuity ||
            it->second.owner!=incoming.owner || it->second.key!=incoming.key;
        track.tick=tick;
        track.goal=incoming.transform;
        if (snap) {
            visible.insert_or_assign(id,incoming);
            active.erase(id);
        } else {
            it->second.harvest=incoming.harvest;
            it->second.site=incoming.site;
            it->second.production=incoming.production;
            it->second.attackTarget=incoming.attackTarget;
            it->second.nextFire=incoming.nextFire;
            it->second.health=incoming.health;
            it->second.maxHealth=incoming.maxHealth;
            it->second.statuses=incoming.statuses;
            track.start=it->second.transform;
            track.elapsed=0;
            active.insert(id);
        }
        return true;
    }
    void forget(Id id) {
        visible.erase(id);
        tracks.erase(id);
        active.erase(id);
    }
    template<class Update>
    void advance(double dt,Update update) {
        for (auto it=active.begin();it!=active.end();) {
            const Id id=*it;
            auto& track=tracks.at(id);
            auto& e=visible.at(id);
            track.elapsed+=dt;
            if (track.elapsed>=interval) {
                e.transform=track.goal;
                it=active.erase(it);
            } else {
                double t=track.elapsed/interval;
                const auto& a=track.start.position;
                const auto& b=track.goal.position;
                e.transform.position={a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
                const auto& q=track.start.rotation;
                const auto& r=track.goal.rotation;
                const double s=(q.x*r.x+q.y*r.y+q.z*r.z+q.w*r.w<0 ? -t : t);
                e.transform.rotation={q.x*(1-t)+r.x*s,q.y*(1-t)+r.y*s,q.z*(1-t)+r.z*s,q.w*(1-t)+r.w*s};
                e.transform.rotation.normalize();
                ++it;
            }
            update(id,e);
        }
    }
};

inline bool validOrder(Action action,const Vector3& goal,Id sequence,Id last,size_t count) {
    return (action==Action::Move || action==Action::AppendMove || action==Action::Stop || action==Action::Gather || action==Action::Deliver || action==Action::Attack) &&
        goal.valid() && sequence>last && count>0 && count<=Model::commandLimit;
}
}
