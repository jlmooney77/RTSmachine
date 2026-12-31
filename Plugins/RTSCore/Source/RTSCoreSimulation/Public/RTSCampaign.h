#pragma once
#include "RTSMissionState.h"
#include <map>
#include "RTSCameraRig.h"

namespace rts {
struct CampaignLink {
    std::string source, rule, target;
    std::string choice{}, label{};
};

struct DialogueCue {
    double start=0,end=0;
    std::string speaker,line;
};
using DialogueTrack=std::vector<DialogueCue>;

inline bool validDialogue(const DialogueTrack& track,double duration) {
    if (track.size()>32 || !std::isfinite(duration)) return false;
    auto readable=[](const std::string& text,size_t limit) {
        return text.size()<=limit && text.find_first_not_of(' ')!=std::string::npos &&
            std::none_of(text.begin(),text.end(),[](unsigned char c){return c<32 || c==127;});
    };
    double previous=0;
    for (const auto& cue:track) {
        if (!(cue.start>=previous && cue.end>cue.start && cue.end<=duration+1e-8) ||
            !readable(cue.speaker,48) || !readable(cue.line,240)) return false;
        previous=cue.end;
    }
    return true;
}

// Absolute time avoids stale lines after a hitch and handles adjacent cues.
inline int dialogueAt(const DialogueTrack& track,double seconds) {
    for (size_t i=0;i<track.size();++i)
        if (seconds>=track[i].start && seconds<track[i].end) return static_cast<int>(i);
    return -1;
}

struct OpeningCamera {
    std::string mission;
    CameraSequence shots;
    std::string sequenceId;
    DialogueTrack dialogue;
    bool shared=false;
    OpeningCamera(std::string id,CameraShot first):mission(std::move(id)),shots{first} {}
};

struct MissionBrief {
    std::string mission,title,orders,victory,defeat,draw;
};

inline bool validBriefText(const std::string& text,size_t limit) {
    return text.size()<=limit && text.find_first_not_of(' ')!=std::string::npos &&
        std::none_of(text.begin(),text.end(),[](unsigned char c){return c<32 || c==127;});
}

enum class BriefResult { Victory, Defeat, Draw };
inline BriefResult briefResult(int player,int winner,bool hasDefeats) {
    if (winner<0 && !hasDefeats) return BriefResult::Draw;
    return winner>=0 && winner==player ? BriefResult::Victory : BriefResult::Defeat;
}

struct CampaignResource {
    std::string label;
    int initial=0,limit=0,carry=0;
};

struct CampaignDefinition {
    int schema=1;
    std::string id, title, description, entry;
    std::vector<std::string> missions;
    std::vector<CampaignLink> links{};
    int revision=1;
    int metalCap=0,energyCap=0;
    std::vector<std::string> seats{};
    std::vector<OpeningCamera> cameras{};
    std::vector<MissionBrief> briefings{};
    std::map<int,CampaignResource> resources{};
    const MissionBrief* briefing(const std::string& mission) const {
        const auto key=missionKey(mission);
        for (const auto& item:briefings) if (missionKey(item.mission)==key) return &item;
        return nullptr;
    }
    bool decisions() const {
        return std::any_of(links.begin(),links.end(),[](const auto& link){ return !link.choice.empty(); });
    }
    bool transfers() const { return metalCap || energyCap || !resources.empty(); }
};

enum class CampaignPhase { Empty, Loaded, Active, AwaitingChoice, BetweenMissions, Completed, Failed, Aborted };

inline const char* campaignPhaseName(CampaignPhase phase) {
    switch (phase) {
        case CampaignPhase::Empty: return "Empty";
        case CampaignPhase::Loaded: return "Loaded";
        case CampaignPhase::AwaitingChoice: return "AwaitingChoice";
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
    if (d.schema!=1 && d.schema!=2) return "Unsupported campaign schema";
    if (d.metalCap<0 || d.metalCap>2000 || d.energyCap<0 || d.energyCap>1000)
        return "Invalid campaign resource caps";
    std::set<std::string> labels{"metal","energy"};
    if (d.resources.size()>13) return "Too many campaign resources";
    for (const auto& row:d.resources) {
        const auto& r=row.second;
        if (row.first<=2 || !missionName(r.label) || !labels.insert(missionKey(r.label)).second ||
            r.initial<0 || r.initial>r.limit || r.carry<=0 || r.carry>r.limit)
            return "Invalid campaign resource";
    }
    if (d.transfers() && (d.seats.empty() || d.seats.size()>8)) return "Expected campaign seats";
    std::set<std::string> uniqueSeats;
    for (const auto& seat:d.seats)
        if (!missionName(seat) || !uniqueSeats.insert(missionKey(seat)).second) return "Invalid campaign seat";
    if (d.revision<1) return "Invalid progress revision";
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
    std::set<std::string> briefed;
    for (const auto& brief:d.briefings) {
        const auto key=missionKey(brief.mission);
        if (!ids.count(key) || !briefed.insert(key).second || !validBriefText(brief.title,64) ||
            !validBriefText(brief.orders,240) || !validBriefText(brief.victory,240) ||
            !validBriefText(brief.defeat,240) || !validBriefText(brief.draw,240))
            return "Invalid or duplicate mission briefing: "+brief.mission;
    }
    std::set<std::string> filmed;
    for (const auto& camera:d.cameras) {
        if (!camera.sequenceId.empty() && !missionName(camera.sequenceId))
            return "Invalid Level Sequence ID: "+camera.sequenceId;
        double duration=0;
        for (const auto& shot:camera.shots) duration+=shot.seconds;
        if (!validDialogue(camera.dialogue,duration)) return "Invalid opening dialogue: "+camera.mission;
        const auto key=missionKey(camera.mission);
        if (!ids.count(key) || !filmed.insert(key).second || !validSequence(camera.shots))
            return "Invalid or duplicate opening camera: "+camera.mission;
    }
    if (d.schema==1) return d.links.empty() ? "" : "Branches require campaign schema 2";
    if (d.links.size()>4096) return "Too many campaign links";
    std::map<std::string,size_t> order;
    for (size_t i=0;i<d.missions.size();++i) order.emplace(missionKey(d.missions[i]),i);
    struct Route {
        bool automatic=false;
        std::set<std::string> choices,targets;
    };
    std::map<std::pair<std::string,std::string>,Route> routes;
    std::set<std::string> incoming{missionKey(d.entry)};
    for (const auto& link:d.links) {
        const auto from=missionKey(link.source),to=missionKey(link.target);
        if (!order.count(from) || !order.count(to)) return "Unknown endpoint: "+link.source+" -> "+link.target;
        if (order.at(from)>=order.at(to)) return "Expected forward link: "+link.source+" -> "+link.target;
        auto& route=routes[{from,missionKey(link.rule)}];
        if (!missionName(link.rule) || route.automatic || !route.targets.insert(to).second)
            return "Invalid or duplicate route: "+link.source+" / "+link.rule;
        if (link.choice.empty()) {
            if (!link.label.empty() || !route.choices.empty()) return "Mixed automatic and decision routes";
            route.automatic=true;
        } else if (!briefed.count(from) || !missionName(link.choice) || !validBriefText(link.label,64) ||
                   !route.choices.insert(missionKey(link.choice)).second || route.choices.size()>4)
            return "Invalid campaign choice: "+link.source+" / "+link.choice;
        incoming.insert(to);
    }
    for (const auto& route:routes)
        if (route.second.choices.size()==1) return "Expected two to four choices: "+route.first.first;
    // With forward edges, every non-entry node with an incoming edge is reachable by induction.
    for (const auto& id:d.missions)
        if (!incoming.count(missionKey(id))) return "Unreachable campaign mission: "+id;
    return {};
}

struct CampaignGrant { int metal=0,energy=0; std::map<int,int> extra{}; };
using CampaignGrants=std::map<std::string,CampaignGrant>;

inline CampaignGrant campaignGrant(const CampaignDefinition& d,int metal,int energy) {
    return {std::clamp(metal,0,d.metalCap),std::clamp(energy,0,d.energyCap)};
}

inline CampaignGrant campaignGrant(const CampaignDefinition& d,const std::map<int,int>& balances) {
    auto amount=[&](int key) { return balances.count(key)?balances.at(key):0; };
    auto grant=campaignGrant(d,amount(1),amount(2));
    for (const auto& row:d.resources)
        grant.extra.emplace(row.first,std::clamp(amount(row.first),0,row.second.carry));
    return grant;
}

inline bool validGrants(const CampaignDefinition& d,const CampaignGrants& grants) {
    if (!d.transfers()) return grants.empty();
    if (grants.size()!=d.seats.size()) return false;
    for (const auto& seat:d.seats) {
        auto it=grants.find(missionKey(seat));
        if (it==grants.end()) return false;
        const auto& g=it->second;
        if (g.extra.size()!=d.resources.size()) return false;
        for (const auto& item:g.extra)
            if (!d.resources.count(item.first) || item.second<0 || item.second>d.resources.at(item.first).carry) return false;
        if (g.metal<0 || g.energy<0 || g.metal>d.metalCap || g.energy>d.energyCap) return false;
    }
    return true;
}

inline int campaignOpening(int initial,int grant,int limit) {
    return initial+std::min(grant,limit-initial);
}

struct CampaignResult {
    std::string mission, rule;
    std::uint64_t tick;
    int winner;
    CampaignGrants grants{};
    std::string choice{};
};

// Value data only. A world can go away without invalidating the last outcome.
class CampaignRuntime {
    friend class SimulationArchive;
    CampaignDefinition data;
    CampaignPhase state=CampaignPhase::Empty;
    size_t index=0;
    std::string destination;
    std::vector<CampaignResult> records;
    const CampaignResult* last() const {
        return !records.empty() && records.back().mission==current() ? &records.back() : nullptr;
    }
public:
    const CampaignDefinition& definition() const { return data; }
    CampaignPhase phase() const { return state; }
    const std::string& current() const {
        return data.missions.empty() ? data.entry : data.missions[index];
    }
    const std::vector<CampaignResult>& history() const { return records; }
    const std::string& rule() const { static const std::string empty; return last() ? last()->rule : empty; }
    std::uint64_t endTick() const { return last() ? last()->tick : 0; }
    int winnerId() const { return last() ? last()->winner : -1; }
    const std::string& next() const { return destination; }
    std::vector<const CampaignLink*> options() const {
        std::vector<const CampaignLink*> result;
        if (state==CampaignPhase::AwaitingChoice && last())
            for (const auto& link:data.links)
                if (missionKey(link.source)==missionKey(current()) && missionKey(link.rule)==missionKey(rule()))
                    result.push_back(&link);
        return result;
    }
    bool choose(const std::string& id) {
        for (const auto* link:options()) {
            if (missionKey(link->choice)!=missionKey(id)) continue;
            records.back().choice=link->choice;
            destination=link->target;
            state=CampaignPhase::BetweenMissions;
            return true;
        }
        return false;
    }
    // A fresh destination always starts from its authored balances and the preceding result.
    const CampaignGrants* incoming() const {
        return state==CampaignPhase::Active && !records.empty() && data.transfers() ? &records.back().grants : nullptr;
    }
    bool advance() {
        if (state!=CampaignPhase::BetweenMissions) return false;
        for (size_t i=index+1;i<data.missions.size();++i) {
            if (missionKey(data.missions[i])!=missionKey(destination)) continue;
            index=i;
            destination.clear();
            state=CampaignPhase::Active;
            return true;
        }
        return false;
    }
    bool retry() {
        if (state!=CampaignPhase::AwaitingChoice && state!=CampaignPhase::Active && state!=CampaignPhase::Failed &&
            state!=CampaignPhase::Completed && state!=CampaignPhase::BetweenMissions) return false;
        if (last()) records.pop_back();
        destination.clear();
        state=CampaignPhase::Active;
        return true;
    }
    template<class Resolve>
    std::string load(const CampaignDefinition& candidate,Resolve resolve) {
        if (state==CampaignPhase::Active) return "Campaign already active";
        const auto error=validateCampaign(candidate,resolve);
        if (!error.empty()) return error;
        data=candidate;
        state=CampaignPhase::Loaded;
        index=0;
        destination.clear();
        records.clear();
        return {};
    }
    bool start(const std::string& mission) {
        if (state!=CampaignPhase::Loaded || missionKey(mission)!=missionKey(data.entry)) return false;
        state=CampaignPhase::Active;
        return true;
    }
    bool finish(const std::string& mission,const std::string& outcome,std::uint64_t tick,
                int victor,int campaignPlayer,const CampaignGrants& grants={}) {
        if (state!=CampaignPhase::Active || !tick || !missionName(outcome) || campaignPlayer<0 ||
            missionKey(mission)!=missionKey(current())) return false;
        if (!validGrants(data,grants)) return false;
        records.push_back({current(),outcome,tick,victor,grants});
        if (data.schema==1 && victor==campaignPlayer && index+1<data.missions.size())
            destination=data.missions[index+1];
        for (const auto& link:data.links) {
            if (missionKey(link.source)==missionKey(current()) && missionKey(link.rule)==missionKey(outcome)) {
                if (!link.choice.empty()) {
                    state=CampaignPhase::AwaitingChoice;
                    return true;
                }
                destination=link.target;
                break;
            }
        }
        state=!destination.empty() ? CampaignPhase::BetweenMissions :
            victor==campaignPlayer ? CampaignPhase::Completed : CampaignPhase::Failed;
        return true;
    }
    bool abort() {
        if (state!=CampaignPhase::Loaded && state!=CampaignPhase::Active && state!=CampaignPhase::AwaitingChoice &&
            state!=CampaignPhase::BetweenMissions) return false;
        destination.clear();
        state=CampaignPhase::Aborted;
        return true;
    }
};
}
