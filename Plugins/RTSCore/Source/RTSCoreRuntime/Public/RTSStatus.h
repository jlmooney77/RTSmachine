#pragma once
#include "RTSMissionState.h"
#include "RTSUpgrade.h"

namespace rts {
// Positive pulses heal, negative pulses damage. All stacks share an expiry.
struct StatusEffect {
    std::string id{};
    int duration=0, maxStacks=1, interval=0, pulse=0;
    int speedPercent=0, protection=0;
    bool harmful=false;
    int schema=1;
    bool valid() const {
        if (schema!=1 || !missionName(id) || duration<=0 || maxStacks<1 || maxStacks>32 ||
            interval<0 || interval>=duration || (pulse!=0)!=(interval!=0) ||
            pulse < -1000000 || pulse>1000000 || speedPercent < -100 || speedPercent>1000 ||
            protection<0 || protection>100 || (!pulse && !speedPercent && !protection)) return false;
        return harmful ? pulse<=0 && speedPercent<=0 && !protection : pulse>=0 && speedPercent>=0;
    }
};
struct ActiveStatus {
    StatusEffect effect;
    int stacks;
    std::uint64_t expires,nextPulse;
};
using StatusList=std::vector<ActiveStatus>;
inline int protectionPercent(const StatusList& list) {
    int total=0;
    for (const auto& item:list) total+=item.stacks*item.effect.protection;
    return std::min(100,total);
}
inline double statusSpeed(const StatusList& list,double speed) {
    StatTotals total;
    for (const auto& item:list) total.percent+=item.stacks*item.effect.speedPercent;
    return total.percent ? total.value(speed) : speed;
}
}
