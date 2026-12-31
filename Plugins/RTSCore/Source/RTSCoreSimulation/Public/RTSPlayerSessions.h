#pragma once
#include "RTSRuntime.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace rts {
// Server-only admission state. Session IDs identify a particular binding,
// never confer authority and never enter simulation archives.
class PlayerSessions {
public:
    struct Entry {
        int owner;
        std::string seat;
        std::string session;
        bool connected=false;
        std::uint64_t lastRequest=0;
    };
private:
    std::map<std::string,Entry> roster;
public:
    static bool validKey(const std::string& key) {
        return key.size()==64 && key.find_first_not_of("0123456789ABCDEF")==std::string::npos &&
            key.find_first_not_of('0')!=std::string::npos;
    }
    bool configure(const std::vector<std::string>& keys,const std::vector<std::string>& seats) {
        if (!roster.empty() || keys.empty() || keys.size()>64 || keys.size()!=seats.size()) return false;
        std::map<std::string,Entry> candidate;
        for (size_t i=0;i<keys.size();++i) {
            if (!validKey(keys[i]) || seats[i].empty() || seats[i]=="Observer") return false;
            for (size_t j=0;j<i;++j) if (seats[i]==seats[j]) return false;
            if (!candidate.emplace(keys[i],Entry{int(i+1),seats[i],{},false}).second) return false;
        }
        roster.swap(candidate);
        return true;
    }
    const Entry* lookup(const std::string& key) const {
        const auto it=roster.find(key);
        return it==roster.end() ? nullptr : &it->second;
    }
    // Caller verifies a fresh challenge on the owning connection first.
    const Entry* bindVerified(const std::string& key,const std::string& session) {
        auto it=roster.find(key);
        if (it==roster.end() || session.empty() || !it->second.session.empty()) return nullptr;
        for (const auto& pair:roster) if (pair.second.session==session) return nullptr;
        auto& entry=it->second;
        entry.session=session;
        entry.connected=true;
        return &entry;
    }
    // Rebinding never allocates a new participant. A stale logout cannot
    // release the replacement connection or change its request watermark.
    const Entry* reconnectVerified(const std::string& key,const std::string& session,
                                   const Participants& participants) {
        auto it=roster.find(key);
        if (it==roster.end() || session.empty()) return nullptr;
        auto& entry=it->second;
        if (entry.connected || entry.session.empty() || participants.seatFor(entry.owner)!=entry.seat)
            return nullptr;
        for (const auto& pair:roster) if (pair.second.session==session) return nullptr;
        entry.session=session;
        entry.connected=true;
        return &entry;
    }
    bool disconnect(const std::string& key,const std::string& session,std::uint64_t lastRequest=0) {
        auto it=roster.find(key);
        if (it==roster.end() || !it->second.connected || it->second.session!=session) return false;
        if (lastRequest>it->second.lastRequest) it->second.lastRequest=lastRequest;
        it->second.connected=false;
        return true;
    }
};
}
