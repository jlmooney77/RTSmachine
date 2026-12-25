#pragma once
#include "RTSReference.h"
#include "RTSMissionState.h"
#include <limits>
#include <string>
#include <algorithm>

namespace rts {
struct MissionPlacement {
    std::string id;
    int type=0;
    Vector3 position{};
    int stock=0;
};

struct MissionSlot {
    std::string id;
    std::string starter;
    int type=0;
    Vector3 position{};
    bool passive=false;
    Vector3 camera{};
    Amounts resources{};
    std::vector<MissionPlacement> additions{};
};

struct MissionDefinition {
    static constexpr int version=1;
    std::string id, title, description, map;
    int schema=version;
    std::vector<MissionSlot> slots;
    bool headquartersMatch=false;
    bool allowObservers=true;
    std::vector<VariableSpec> variables{};
    std::vector<TimerSpec> timers{};
};

inline std::string prepareState(const MissionDefinition& d,MissionState& state) {
    if (d.variables.empty() && d.timers.empty()) return {};
    if (d.schema!=2) return "Variables and timers require schema 2";
    std::set<std::string> seats,objects;
    for (const auto& slot:d.slots) {
        seats.insert(missionKey(slot.id));
        objects.insert(missionKey(slot.starter));
        for (const auto& item:slot.additions) objects.insert(missionKey(item.id));
    }
    return state.configure(d.variables,d.timers,seats,objects);
}

inline std::string validateMission(const MissionDefinition& d,const Model& model,const std::string& map,
                                   MissionState* initial=nullptr) {
    if (d.schema!=MissionDefinition::version && d.schema!=2) return "Unsupported mission schema";
    if (!missionName(d.id)) return "Invalid mission ID";
    if (d.title.find_first_not_of(" \t\r\n")==std::string::npos) return "Missing mission title";
    if (map.empty() || map.front()!='/' || d.map!=map) return "Mission map mismatch";
    if (d.slots.empty() || d.slots.size()>8) return "Expected 1 to 8 player slots";
    if (d.headquartersMatch && (d.schema!=2 || d.slots.size()!=2)) return "Headquarters requires two roster slots";
    size_t humans=0,blocks=model.mapObstacleCount();
    std::vector<std::pair<Vector3,double>> occupied;
    auto place=[&](int key,Vector3 pos,int stock) -> std::string {
        const auto* type=model.definition(key);
        if (!type || type->lifetime || stock<0 || (stock && !type->depositKey)) return "Invalid type or stock";
        if (!pos.valid() || !model.bounds().contains(pos) || !type->spatial.allows(pos)) return "Invalid position";
        const double radius=key==headquarters && d.headquartersMatch ? 145. :
            type->buildWork ? type->halfWidth : type->spatial.stationary ? 120. : 0.;
        const bool obstacle=type->buildWork || (key==headquarters && d.headquartersMatch);
        if (obstacle && ++blocks>32) return "Navigation barrier limit";
        if (!model.bounds().contains({pos.x-radius,pos.y-radius,pos.z}) ||
            !model.bounds().contains({pos.x+radius,pos.y+radius,pos.z})) return "Footprint outside map";
        for (size_t i=0;i<model.mapObstacleCount();++i) {
            const auto& b=model.barriers()[i];
            const double pad=radius+model.clearance();
            if (pos.x>=b.x0-pad && pos.x<=b.x1+pad && pos.y>=b.y0-pad && pos.y<=b.y1+pad)
                return "Terrain overlap";
        }
        // Buildings occupy XY columns. Mobile units can share XY at different altitudes.
        for (const auto& other:occupied) {
            const auto& q=other.first;
            const double gap=radius+other.second+model.clearance();
            if (std::abs(pos.x-q.x)<=gap && std::abs(pos.y-q.y)<=gap &&
                (radius || other.second || std::abs(pos.z-q.z)<=gap)) return "Placement overlap";
        }
        occupied.emplace_back(pos,radius);
        return {};
    };
    std::set<std::string> names;
    for (const auto& slot:d.slots) {
        for (const auto* name:{&slot.id,&slot.starter}) {
            if (!missionName(*name)) return "Invalid slot or starter ID";
            if (!names.insert(missionKey(*name)).second) return "Duplicate mission object ID: "+*name;
        }
        const auto* type=model.definition(slot.type);
        if (!type || type->depositKey || type->lifetime) return "Invalid starter type: "+slot.starter;
        if (!slot.position.valid() || !model.bounds().contains(slot.position) || !type->spatial.allows(slot.position))
            return "Invalid starter position: "+slot.starter;
        if (d.schema==1) {
            if (slot.passive || !slot.additions.empty() || !slot.resources.empty() || !d.allowObservers ||
                slot.camera.x || slot.camera.y || slot.camera.z) return "Roster fields require schema 2";
            continue;
        }
        if (!slot.passive) ++humans;
        if (!slot.camera.valid() || !model.bounds().contains(slot.camera)) return "Invalid camera: "+slot.id;
        if (!model.economy().validOpening(slot.resources)) return "Invalid balance: "+slot.id;
        if (d.headquartersMatch && slot.type!=headquarters) return "Expected headquarters starter";
        if (slot.additions.size()>127) return "Roster exceeds 128 placements";
        const auto problem=place(slot.type,slot.position,0);
        if (!problem.empty()) return problem+": "+slot.starter;
        for (const auto& item:slot.additions) {
            if (!missionName(item.id) || !names.insert(missionKey(item.id)).second) return "Invalid or repeated placement: "+item.id;
            if (d.headquartersMatch && item.type==headquarters) return "Duplicate headquarters";
            const auto error=place(item.type,item.position,item.stock);
            if (!error.empty()) return error+": "+item.id;
        }
    }
    if (d.schema==2 && !humans) return "At least one human required";
    MissionState checked;
    return prepareState(d,initial ? *initial : checked);
}

class MissionRuntime {
    MissionDefinition data;
    Id epoch=0;
    std::vector<int> players;
    std::map<std::string,Id> bindings;
    bool deployed=false;
    MissionState fields;

    // Build a fresh first tick off to the side. No balances or entities escape on failure.
    bool deploy(Model& model,const std::vector<int>& owners) {
        if (model.time() || model.queued() || !model.state().empty()) return false;
        Model draft=model;
        draft.waitingForRoster=false;
        std::vector<MissionPlacement> placements;
        for (size_t i=0;i<data.slots.size();++i) {
            const auto& slot=data.slots[i];
            if (!draft.economy().open(owners[i],slot.resources)) return false;
            const auto first=placements.size();
            placements.push_back({slot.starter,slot.type,slot.position});
            placements.insert(placements.end(),slot.additions.begin(),slot.additions.end());
            for (size_t j=first;j<placements.size();++j) {
                const auto& item=placements[j];
                if (!draft.submit({Action::SpawnAt,owners[i],item.type,0,{item.position,{}}})) return false;
            }
        }
        if (data.headquartersMatch && !draft.startMatch(headquarters)) return false;
        draft.runTick();
        if (draft.entities.size()!=placements.size() || (data.headquartersMatch && !draft.outcome().started)) return false;
        // Initial spawn commands are the only commands on this tick. Bind their actual IDs in creation order.
        size_t index=0;
        for (auto& pair:draft.entities) {
            const auto& item=placements[index++];
            bindings.emplace(missionKey(item.id),pair.first);
            auto& unit=pair.second;
            if (item.stock) unit.harvest.remaining=item.stock;
            const int work=draft.definition(unit.key)->buildWork;
            if (work) unit.site={0,work,work};
            if (data.headquartersMatch && unit.key==headquarters)
                draft.terrain.push_back(Model::footprint(item.position,145));
        }
        draft.rebuildNavigation();
        model=std::move(draft);
        deployed=true;
        return true;
    }
public:
    bool active() const { return !data.id.empty(); }
    const MissionDefinition& definition() const { return data; }
    MissionState& state() { return fields; }
    const MissionState& state() const { return fields; }
    size_t occupied() const {
        return players.size()-std::count(players.begin(),players.end(),-1);
    }
    bool waiting() const { return active() && data.schema==2 && !deployed; }
    int owner(size_t index) const { return index<players.size() ? players[index] : -1; }
    const auto& namedEntities() const { return bindings; }
    Id resolve(const std::string& name) const {
        const auto it=bindings.find(missionKey(name));
        return it==bindings.end() ? 0 : it->second;
    }
    Id elapsed(Id now) const { return active() && now>=epoch ? now-epoch : 0; }
    std::string initialize(const MissionDefinition& input,Model& model,const std::string& map) {
        if (active()) return "Mission already initialized";
        MissionState initial;
        const auto problem=validateMission(input,model,map,&initial);
        if (!problem.empty()) return problem;
        if (input.schema==2) {
            if (!model.ready || model.time() || model.queued() || model.waitingForRoster ||
                model.economy().caps().empty() || model.expectedPlayers || model.startRequested) return "Roster requires a fresh configured model";
            model.waitingForRoster=true;
            for (const auto& slot:input.slots)
                players.push_back(slot.passive ? std::numeric_limits<int>::max()-static_cast<int>(players.size()) : -1);
        }
        fields=std::move(initial);
        data=input;
        epoch=model.time();
        return {};
    }
    const MissionSlot* admit(int player,Model& model) {
        if (!active() || player<0 || occupied()>=data.slots.size() || model.outcome().started ||
            std::find(players.begin(),players.end(),player)!=players.end()) return nullptr;
        if (data.schema==2) {
            const auto index=std::find(players.begin(),players.end(),-1)-players.begin();
            auto owners=players;
            owners[index]=player;
            if (std::find(owners.begin(),owners.end(),-1)==owners.end() && !deploy(model,owners)) return nullptr;
            players.swap(owners);
            return &data.slots[index];
        }
        const auto& slot=data.slots[players.size()];
        if (!model.submit({Action::SpawnAt,player,slot.type,0,{slot.position,{}}})) return nullptr;
        players.push_back(player);
        return &slot;
    }
};
}
