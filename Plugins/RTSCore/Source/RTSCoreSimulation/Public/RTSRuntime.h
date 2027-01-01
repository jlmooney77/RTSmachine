#pragma once
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <string>
#include <type_traits>

namespace rts {
// Frozen when Model::configure succeeds. Core simulation services are always active.
struct SystemPolicy {
    bool combat=true, abilities=true, ai=true;
    bool valid() const { return combat || (!abilities && !ai); }
    unsigned mask() const { return unsigned(combat) | (unsigned(abilities)<<1) | (unsigned(ai)<<2); }
    bool standard() const { return mask()==7; }
};

struct RuntimeVersion {
    int simulation=1, protocol=5, content=1;
    // One byte per component. Keep the sign bit clear for Unreal custom versions.
    constexpr int wire() const { return (protocol<<16)|(simulation<<8)|content; }
    // Simulation archives and command histories keep their v1 framing.
    constexpr int archiveWire() const { return (1<<16)|(simulation<<8)|content; }
    const char* mismatch(const RuntimeVersion& other) const {
        if (protocol!=other.protocol) return "protocol";
        if (simulation!=other.simulation) return "simulation";
        if (content!=other.content) return "content";
        return nullptr;
    }
};
inline constexpr RuntimeVersion runtimeVersion{};
static_assert(runtimeVersion.protocol>0 && runtimeVersion.protocol<128 &&
    runtimeVersion.simulation>0 && runtimeVersion.simulation<256 &&
    runtimeVersion.content>0 && runtimeVersion.content<256);

enum class Phase { Uninitialized, Initializing, WaitingForPlayers, Running, Paused, Saving, Completed, Shutdown };
inline const char* phaseName(Phase phase) {
    switch (phase) {
        case Phase::Uninitialized:return "Uninitialized";
        case Phase::Initializing:return "Initializing";
        case Phase::WaitingForPlayers:return "WaitingForPlayers";
        case Phase::Running:return "Running";
        case Phase::Paused:return "Paused";
        case Phase::Saving:return "Saving";
        case Phase::Completed:return "Completed";
        case Phase::Shutdown:return "Shutdown";
    }
    return "Invalid";
}

// Match-scoped keys. Keep the upper range free for authored passive seats.
class Participants {
    friend class SimulationArchive;
    int nextPlayer=1;
    std::map<int,std::string> seats;
public:
    int allocate() {
        if (nextPlayer>=0x40000000) return -1;
        return nextPlayer++;
    }
    bool assign(int owner,const std::string& seat) {
        if (owner<0 || seat.empty()) return false;
        for (const auto& row:seats) if (row.second==seat) return row.first==owner;
        return seats.emplace(owner,seat).second;
    }
    const std::string& seatFor(int owner) const {
        static const std::string observer="Observer";
        const auto it=seats.find(owner);
        return it==seats.end() ? observer : it->second;
    }
};

struct CommandStamp {
    std::uint64_t sequence=0, admitted=0, execution=0;
};

// Fixed little-endian bytes, length-prefixed strings, no struct padding.
class StateDigest {
    std::uint64_t value=14695981039346656037ULL;
    void byte(unsigned char b) { value=(value^b)*1099511628211ULL; }
public:
    template<class T,typename std::enable_if<std::is_integral<T>::value || std::is_enum<T>::value,int>::type=0>
    void add(T n) {
        auto bits=static_cast<std::uint64_t>(n);
        for (int i=0;i<8;++i,bits>>=8) byte(static_cast<unsigned char>(bits));
    }
    void add(double n) {
        std::uint64_t bits=0;
        static_assert(sizeof(bits)==sizeof(n));
        if (n!=0) std::memcpy(&bits,&n,sizeof(bits));
        add(bits);
    }
    void add(const std::string& s) {
        add(s.size());
        for (unsigned char c:s) byte(c);
    }
    template<class... T> void fields(const T&... values) { (add(values),...); }
    std::uint64_t result() const { return value; }
};
}
