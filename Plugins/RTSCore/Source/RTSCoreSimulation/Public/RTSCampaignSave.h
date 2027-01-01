#pragma once
#include "RTSCampaign.h"
#include <charconv>
#include <sstream>

namespace rts {
struct CampaignCheckpoint {
    std::string campaign, current, phase;
    std::uint64_t layout=0;
    bool transfers=false,decisions=false,keyed=false;
    std::vector<CampaignResult> history;
};

constexpr size_t campaignSaveLimit=49152;

// Non-cryptographic corruption check. Saves are local, never network authority.
inline std::uint64_t campaignChecksum(const std::string& bytes) {
    std::uint64_t hash=14695981039346656037ULL;
    for (unsigned char c:bytes) hash=(hash^c)*1099511628211ULL;
    return hash;
}

inline std::uint64_t campaignLayout(const CampaignDefinition& d) {
    std::string key=std::to_string(d.schema)+"/"+std::to_string(d.revision);
    for (const auto& id:d.missions) key+="/"+missionKey(id);
    if (d.transfers()) {
        key+="/caps:"+std::to_string(d.metalCap)+":"+std::to_string(d.energyCap);
        for (const auto& row:d.resources) {
            const auto& r=row.second;
            key+="/resource:"+std::to_string(row.first)+":"+missionKey(r.label)+":"+std::to_string(r.initial)+
                ":"+std::to_string(r.limit)+":"+std::to_string(r.carry);
        }
        for (const auto& seat:d.seats) key+="/seat:"+missionKey(seat);
    }
    std::set<std::string> links;
    for (const auto& link:d.links)
        links.insert(missionKey(link.source+":"+link.rule+":"+link.target+(link.choice.empty()?"":":"+link.choice)));
    for (const auto& link:links) key+="|"+link;
    return campaignChecksum(key);
}

inline bool checkpointPhase(CampaignPhase phase) {
    return phase==CampaignPhase::AwaitingChoice || phase==CampaignPhase::Active || phase==CampaignPhase::BetweenMissions ||
           phase==CampaignPhase::Completed || phase==CampaignPhase::Failed;
}

inline std::string encodeCheckpoint(const CampaignRuntime& run) {
    if (!checkpointPhase(run.phase())) return {};
    const auto& d=run.definition();
    if (d.transfers() && d.seats.size()!=1) return {};
    const char* prefix=!d.resources.empty() ? (d.decisions()?"RTSCampaign 4 1 ":"RTSCampaign 4 0 ") :
        d.decisions() ? (d.transfers()?"RTSCampaign 3 1 ":"RTSCampaign 3 0 ") :
        (d.transfers()?"RTSCampaign 2 ":"RTSCampaign 1 ");
    std::string body=std::string(prefix)+d.id+" "+std::to_string(campaignLayout(d))+" "+
        run.current()+" "+campaignPhaseName(run.phase())+" "+std::to_string(run.history().size())+"\n";
    for (const auto& record:run.history()) {
        body+=record.mission+" "+record.rule+" "+std::to_string(record.tick)+" "+
              std::to_string(record.winner);
        if (d.transfers()) {
            const auto& item=*record.grants.begin();
            body+=" "+item.first+" "+std::to_string(item.second.metal)+" "+std::to_string(item.second.energy);
            if (!d.resources.empty()) {
                body+=" "+std::to_string(item.second.extra.size());
                for (const auto& pair:item.second.extra)
                    body+=" "+std::to_string(pair.first)+" "+std::to_string(pair.second);
            }
        }
        if (d.decisions()) body+=" "+(record.choice.empty()?std::string("-"):record.choice);
        body+="\n";
    }
    return body+"#"+std::to_string(campaignChecksum(body));
}

template<class T>
inline bool checkpointNumber(const std::string& text,T& value) {
    const auto* end=text.data()+text.size();
    const auto result=std::from_chars(text.data(),end,value);
    return result.ec==std::errc{} && result.ptr==end && std::to_string(value)==text;
}

inline std::string decodeCheckpoint(const std::string& bytes,CampaignCheckpoint& output) {
    if (bytes.empty() || bytes.size()>campaignSaveLimit) return "Invalid save size";
    const auto marker=bytes.find('#');
    if (marker==std::string::npos || bytes.substr(marker+1)!=std::to_string(campaignChecksum(bytes.substr(0,marker))))
        return "Damaged checkpoint";
    std::istringstream input(bytes.substr(0,marker));
    input.imbue(std::locale::classic());
    CampaignCheckpoint temp;
    std::string magic,version,layout,count,extra;
    size_t rows=0;
    if (!(input>>magic>>version) || magic!="RTSCampaign" || (version!="1" && version!="2" && version!="3" && version!="4")) return "Unsupported save version";
    temp.keyed=version=="4";
    temp.transfers=version=="2" || temp.keyed;
    if (temp.keyed) {
        std::string flag;
        if (!(input>>flag) || (flag!="0" && flag!="1")) return "Invalid resource header";
        temp.decisions=flag=="1";
    }
    if (version=="3") {
        temp.decisions=true;
        std::string flag;
        if (!(input>>flag) || (flag!="0" && flag!="1")) return "Invalid decision header";
        temp.transfers=flag=="1";
    }
    if (!(input>>temp.campaign>>layout>>temp.current>>temp.phase>>count) ||
        !missionName(temp.campaign) || !missionName(temp.current) ||
        !checkpointNumber(layout,temp.layout) || !checkpointNumber(count,rows) || rows>64 ||
        (temp.phase!="Active" && !(temp.decisions && temp.phase=="AwaitingChoice") && temp.phase!="BetweenMissions" && temp.phase!="Completed" && temp.phase!="Failed"))
        return "Invalid save header";
    for (size_t i=0;i<rows;++i) {
        CampaignResult row{};
        std::string tick,winner;
        if (!(input>>row.mission>>row.rule>>tick>>winner) || !missionName(row.mission) ||
            !missionName(row.rule) || !checkpointNumber(tick,row.tick) || !row.tick ||
            !checkpointNumber(winner,row.winner) || row.winner< -1) return "Invalid saved result";
        if (temp.transfers) {
            std::string seat,metal,energy;
            CampaignGrant g;
            if (!(input>>seat>>metal>>energy) || !missionName(seat) ||
                !checkpointNumber(metal,g.metal) || !checkpointNumber(energy,g.energy) ||
                g.metal<0 || g.metal>2000 || g.energy<0 || g.energy>1000) return "Invalid campaign grant";
            if (temp.keyed) {
                int n=0,last=2;
                std::string token;
                if (!(input>>token) || !checkpointNumber(token,n) || n<1 || n>13) return "Invalid resource count";
                for (int field=0;field<n;++field) {
                    int key=0,amount=0;
                    if (!(input>>token) || !checkpointNumber(token,key) || key<=last ||
                        !(input>>token) || !checkpointNumber(token,amount) || amount<0) return "Invalid resource grant";
                    g.extra.emplace(key,amount);
                    last=key;
                }
            }
            row.grants.emplace(missionKey(seat),g);
        }
        if (temp.decisions) {
            if (!(input>>row.choice) || (row.choice!="-" && !missionName(row.choice))) return "Invalid saved choice";
            if (row.choice=="-") row.choice.clear();
        }
        temp.history.push_back(row);
    }
    if (input>>extra) return "Unexpected save data";
    output=std::move(temp);
    return {};
}

// Replay from a freshly validated definition. Derive every destination from the live graph.
template<class CheckRule>
std::string restoreCheckpoint(const CampaignCheckpoint& saved,CampaignRuntime& loaded,CheckRule checkRule) {
    auto candidate=loaded;
    const auto& d=candidate.definition();
    // A transfer checkpoint predating additional resources starts those grants at zero.
    auto previous=d;
    previous.resources.clear();
    const bool migrate=!saved.keyed && saved.transfers && previous.transfers() && !d.resources.empty() &&
        saved.layout==campaignLayout(previous);
    if ((!migrate && saved.keyed!=(!d.resources.empty())) || saved.decisions!=d.decisions() || saved.transfers!=d.transfers() || missionKey(saved.campaign)!=missionKey(d.id) || (!migrate && saved.layout!=campaignLayout(d)) ||
        !candidate.start(d.entry)) return "Incompatible campaign definition";
    for (auto record:saved.history) {
        if (migrate) for (auto& grant:record.grants) {
            if (!grant.second.extra.empty()) return "Unexpected legacy resource";
            for (const auto& row:d.resources) grant.second.extra.emplace(row.first,0);
        }
        if (candidate.phase()==CampaignPhase::BetweenMissions && !candidate.advance()) return "Invalid route";
        if (missionKey(candidate.current())!=missionKey(record.mission) || !checkRule(record) ||
            !candidate.finish(record.mission,record.rule,record.tick,record.winner,std::max(0,record.winner),record.grants))
            return "Incompatible mission history";
        if (!record.choice.empty() && !candidate.choose(record.choice)) return "Invalid campaign decision";
    }
    if (saved.phase=="Active" && candidate.phase()==CampaignPhase::BetweenMissions) candidate.advance();
    if (saved.phase!=campaignPhaseName(candidate.phase()) || missionKey(saved.current)!=missionKey(candidate.current()))
        return "Inconsistent checkpoint";
    loaded=std::move(candidate);
    return {};
}
}
