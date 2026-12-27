#pragma once
#include "RTSMissionState.h"

namespace rts {
struct CampaignDefinition {
    int schema=1;
    std::string id, title, description, entry;
    std::vector<std::string> missions;
};

enum class CampaignPhase { Empty, Loaded, Active, BetweenMissions, Completed, Failed, Aborted };

inline const char* campaignPhaseName(CampaignPhase phase) {
    switch (phase) {
        case CampaignPhase::Empty: return "Empty";
        case CampaignPhase::Loaded: return "Loaded";
        case CampaignPhase::Active: return "Active";
        case CampaignPhase::BetweenMissions: return "BetweenMissions";
        case CampaignPhase::Completed: return "Completed";
        case CampaignPhase::Failed: return "Failed";
        case CampaignPhase::Aborted: return "Aborted";
    }
    return "Unknown";
}

// Resolve every reference before publishing anything to the session.
template<class Resolve>
std::string validateCampaign(const CampaignDefinition& d,Resolve resolve) {
    if (d.schema!=1) return "Unsupported campaign schema";
    if (!missionName(d.id)) return "Invalid campaign ID";
    if (d.title.find_first_not_of(" \t\r\n")==std::string::npos) return "Missing campaign title";
    if (d.missions.empty() || d.missions.size()>64) return "Expected 1 to 64 missions";
    if (!missionName(d.entry) || missionKey(d.entry)!=missionKey(d.missions.front()))
        return "Starting mission must be first";
    std::set<std::string> ids;
    for (const auto& id:d.missions) {
        if (!missionName(id) || !ids.insert(missionKey(id)).second)
            return "Invalid or duplicate campaign mission: "+id;
        const std::string problem=resolve(id);
        if (!problem.empty()) return id+": "+problem;
    }
    return {};
}

// Value data only. A world can go away without invalidating the last outcome.
class CampaignRuntime {
    CampaignDefinition data;
    CampaignPhase state=CampaignPhase::Empty;
    std::string result;
    std::uint64_t ended=0;
    int winner=-1;
public:
    const CampaignDefinition& definition() const { return data; }
    CampaignPhase phase() const { return state; }
    const std::string& rule() const { return result; }
    std::uint64_t endTick() const { return ended; }
    int winnerId() const { return winner; }
    std::string next() const {
        return state==CampaignPhase::BetweenMissions ? data.missions[1] : std::string{};
    }
    template<class Resolve>
    std::string load(const CampaignDefinition& candidate,Resolve resolve) {
        if (state==CampaignPhase::Active) return "Campaign already active";
        const auto error=validateCampaign(candidate,resolve);
        if (!error.empty()) return error;
        data=candidate;
        state=CampaignPhase::Loaded;
        ended=0;
        winner=-1;
        result.clear();
        return {};
    }
    bool start(const std::string& mission) {
        if (state!=CampaignPhase::Loaded || missionKey(mission)!=missionKey(data.entry)) return false;
        state=CampaignPhase::Active;
        return true;
    }
    bool finish(const std::string& mission,const std::string& outcome,std::uint64_t tick,
                int victor,int campaignPlayer) {
        if (state!=CampaignPhase::Active || !tick || !missionName(outcome) || campaignPlayer<0 ||
            missionKey(mission)!=missionKey(data.entry)) return false;
        result=outcome;
        ended=tick;
        winner=victor;
        state=victor!=campaignPlayer ? CampaignPhase::Failed :
            data.missions.size()==1 ? CampaignPhase::Completed : CampaignPhase::BetweenMissions;
        return true;
    }
    bool abort() {
        if (state!=CampaignPhase::Loaded && state!=CampaignPhase::Active &&
            state!=CampaignPhase::BetweenMissions) return false;
        state=CampaignPhase::Aborted;
        return true;
    }
};
}
