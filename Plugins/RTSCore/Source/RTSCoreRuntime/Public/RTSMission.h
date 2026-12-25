#pragma once
#include "RTSModel.h"
#include <string>
#include <algorithm>

namespace rts {
struct MissionSlot {
    std::string id;
    std::string starter;
    int type=0;
    Vector3 position{};
};

struct MissionDefinition {
    static constexpr int version=1;
    std::string id, title, description, map;
    int schema=version;
    std::vector<MissionSlot> slots;
};

inline bool missionName(const std::string& id) {
    const auto letter=[](char c){ return (c>='a' && c<='z') || (c>='A' && c<='Z'); };
    if (id.empty() || id.size()>64 || !letter(id[0])) return false;
    for (char c:id) if (!letter(c) && !(c>='0' && c<='9') && c!='_') return false;
    return true;
}

// Match Unreal's case-insensitive identifier semantics for the ASCII schema.
inline std::string missionKey(std::string name) {
    for (char& c:name) if (c>='A' && c<='Z') c+=('a'-'A');
    return name;
}

inline std::string validateMission(const MissionDefinition& d,const Model& model,const std::string& map) {
    if (d.schema!=MissionDefinition::version) return "Unsupported mission schema";
    if (!missionName(d.id)) return "Invalid mission ID";
    if (d.title.find_first_not_of(" \t\r\n")==std::string::npos) return "Missing mission title";
    if (map.empty() || map.front()!='/' || d.map!=map) return "Mission map mismatch";
    if (d.slots.empty() || d.slots.size()>8) return "Expected 1 to 8 player slots";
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
    }
    return {};
}

class MissionRuntime {
    MissionDefinition data;
    Id epoch=0;
    std::vector<int> players;
public:
    bool active() const { return !data.id.empty(); }
    const MissionDefinition& definition() const { return data; }
    size_t occupied() const { return players.size(); }
    Id elapsed(Id now) const { return active() && now>=epoch ? now-epoch : 0; }
    std::string initialize(const MissionDefinition& input,const Model& model,const std::string& map) {
        if (active()) return "Mission already initialized";
        const auto problem=validateMission(input,model,map);
        if (!problem.empty()) return problem;
        data=input;
        epoch=model.time();
        return {};
    }
    const MissionSlot* admit(int player,Model& model) {
        if (!active() || player<0 || players.size()>=data.slots.size() || model.outcome().started ||
            std::find(players.begin(),players.end(),player)!=players.end()) return nullptr;
        const auto& slot=data.slots[players.size()];
        if (!model.submit({Action::SpawnAt,player,slot.type,0,{slot.position,{}}})) return nullptr;
        players.push_back(player);
        return &slot;
    }
};
}
