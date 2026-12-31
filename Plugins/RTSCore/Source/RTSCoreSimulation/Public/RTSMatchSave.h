#pragma once
#include "RTSSimulationArchive.h"

namespace rts {
// A disk slot binds the portable archive to a world. Campaign checkpoints
// have their own directory and format and never enter this decoder.
struct MatchSave {
    using Bytes=SimulationArchive::Bytes;
    static constexpr size_t maxMap=1024;
    static constexpr size_t maxBytes=7+maxMap+SimulationArchive::maxBytes+8;

    static bool validSlot(const std::string& name) {
        return name.size()<=32 && missionName(name);
    }
    static bool manualSlot(const std::string& name) {
        return validSlot(name) && missionKey(name)!="auto" && missionKey(name)!="quick";
    }
    static bool playable(const SimulationState& state) {
        const auto phase=state.model.phase();
        return (phase==Phase::Running || phase==Phase::Paused) && !state.matchId.empty() &&
            state.viewers.empty() && !state.checkpointTravel &&
            (!state.campaignWorld || state.campaign.phase()==CampaignPhase::Active);
    }
    static Id checksum(const Bytes& data,size_t length) {
        Id value=14695981039346656037ull;
        for (size_t i=0;i<length;++i) value=(value^data[i])*1099511628211ull;
        return value;
    }
    static bool encode(const SimulationState& source,const std::string& map,Bytes& output) {
        if (!playable(source) || map.empty() || map.size()>maxMap) return false;
        Bytes archive;
        if (!SimulationArchive::capture(source,archive)) return false;
        Bytes file={'R','T','S','G',1,std::uint8_t(map.size()),std::uint8_t(map.size()>>8)};
        file.insert(file.end(),map.begin(),map.end());
        file.insert(file.end(),archive.begin(),archive.end());
        const Id sum=checksum(file,file.size());
        for (int i=0;i<8;++i) file.push_back(std::uint8_t(sum>>(8*i)));
        output.swap(file);
        return true;
    }
    // Decode into a separate candidate. The caller still checks engine identity
    // and prepares presentation before replacing any live objects.
    static bool decode(const Bytes& file,const std::string& map,const SimulationState& current,
                       int owner,SimulationState& output) {
        if (map.empty() || map.size()>maxMap || file.size()>maxBytes || file.size()<15+map.size() ||
            file[0]!='R' || file[1]!='T' || file[2]!='S' || file[3]!='G' || file[4]!=1 ||
            (size_t(file[5])+(size_t(file[6])<<8))!=map.size() ||
            std::memcmp(file.data()+7,map.data(),map.size())!=0) return false;
        const size_t end=file.size()-8;
        Id sum=0;
        for (int i=0;i<8;++i) sum|=Id(file[end+i])<<(8*i);
        if (sum!=checksum(file,end)) return false;
        auto draft=std::make_unique<SimulationState>();
        if (!SimulationArchive::restore(Bytes(file.begin()+7+map.size(),file.begin()+end),
            SimulationArchive::content(current),*draft) || !playable(*draft) ||
            draft->reference!=current.reference || draft->practice!=current.practice ||
            draft->starter!=current.starter || draft->campaignWorld!=current.campaignWorld ||
            draft->participants.seatFor(owner)=="Observer" ||
            draft->participants.seatFor(owner)!=current.participants.seatFor(owner)) return false;
        output=std::move(*draft);
        return true;
    }
};
}
