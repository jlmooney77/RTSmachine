#pragma once
#include "RTSModel.h"
#include "RTSMissionState.h"
#include <algorithm>

namespace rts {
struct RegionSpec {
    std::string id;
    Bounds box;
    std::string slot{};
    int type=0;
    std::string markerVariable{};
    int markerValue=0;
};
struct RegionCrossing {
    Id tick, entity;
    size_t region;
    bool entered;
    SpatialChange cause;
    int owner, type;
};
struct RegionOccupancy {
    std::set<Id> members;
    Id entries=0, exits=0;
};

class MissionRegions {
    friend class SimulationArchive;
    struct Volume {
        RegionSpec spec;
        size_t seat;
        RegionOccupancy occupancy{};
    };
    struct Hit { double fraction; size_t index; bool entering; };
    std::vector<Volume> volumes;
    std::vector<RegionCrossing> changes;
    Id lastTick=0;

    // Clip one actual route segment against three closed slabs. A parallel
    // segment must already be within that axis. No division for zero deltas.
    static bool clip(const Bounds& box,Vector3 a,Vector3 b,double& first,double& last) {
        auto axis=[&](double start,double end,double low,double high) {
            if (start==end) return low<=start && start<=high;
            double lo=(low-start)/(end-start), hi=(high-start)/(end-start);
            if (lo>hi) std::swap(lo,hi);
            first=std::max(first,lo);
            last=std::min(last,hi);
            return first<=last;
        };
        return axis(a.x,b.x,box.lower.x,box.upper.x) &&
               axis(a.y,b.y,box.lower.y,box.upper.y) &&
               axis(a.z,b.z,box.lower.z,box.upper.z);
    }
public:
    std::string configure(const std::vector<RegionSpec>& specs,const Model& model,
                          const std::vector<std::string>& seats) {
        if (specs.size()>64) return "Maximum 64 mission regions";
        std::set<std::string> ids;
        MissionRegions draft;
        for (const auto& spec:specs) {
            if (!missionName(spec.id) || !ids.insert(missionKey(spec.id)).second)
                return "Invalid or repeated region ID: "+spec.id;
            if (!spec.box.valid() || !model.bounds().contains(spec.box.lower) ||
                !model.bounds().contains(spec.box.upper)) return "Invalid region bounds: "+spec.id;
            if (spec.type && !model.definition(spec.type)) return "Invalid region type: "+spec.id;
            size_t seat=0;
            if (!spec.slot.empty()) {
                while (seat<seats.size() && missionKey(seats[seat])!=missionKey(spec.slot)) ++seat;
                if (seat==seats.size()) return "Invalid region slot: "+spec.id;
            }
            draft.volumes.push_back({spec,seat});
        }
        *this=std::move(draft);
        return {};
    }
    const RegionOccupancy& at(size_t index) const { return volumes.at(index).occupancy; }
    const auto& events() const { return changes; }
    bool advance(Id tick,const std::vector<int>& owners,const std::vector<SpatialDelta>& motion) {
        if (tick<=lastTick || volumes.empty()) return false;
        lastTick=tick;
        changes.clear();
        append(owners,motion,0);
        return true;
    }
    // Trigger actions can create motion after the ordinary crossing pass.
    void append(const std::vector<int>& owners,const std::vector<SpatialDelta>& motion,size_t firstDelta) {
        std::vector<Hit> hits;
        for (size_t index=firstDelta;index<motion.size();++index) {
            const auto& delta=motion[index];
            hits.clear();
            for (size_t i=0;i<volumes.size();++i) {
                const auto& v=volumes[i];
                const auto& s=v.spec;
                if ((s.type && s.type!=delta.type) || (!s.slot.empty() && owners.at(v.seat)!=delta.owner)) continue;
                const bool inside=v.occupancy.members.count(delta.entity)!=0;
                const bool ends=delta.cause!=SpatialChange::Remove && s.box.contains(delta.to);
                if (delta.cause!=SpatialChange::Travel) {
                    if (inside!=ends) hits.push_back({1,i,ends});
                    continue;
                }
                double first=0, last=1;
                if (!clip(s.box,delta.from,delta.to,first,last)) continue;
                // A point tangent between two outside endpoints has no occupancy.
                if (!inside && !ends && first==last) continue;
                if (!inside) hits.push_back({first,i,true});
                if (!ends) hits.push_back({last,i,false});
            }
            std::stable_sort(hits.begin(),hits.end(),[](const Hit& a,const Hit& b){
                return a.fraction<b.fraction;
            });
            for (const auto& hit:hits) {
                auto& state=volumes[hit.index].occupancy;
                if (hit.entering) {
                    state.members.insert(delta.entity);
                    ++state.entries;
                } else {
                    state.members.erase(delta.entity);
                    ++state.exits;
                }
                changes.push_back({lastTick,delta.entity,hit.index,hit.entering,delta.cause,delta.owner,delta.type});
            }
        }
    }
};
}
