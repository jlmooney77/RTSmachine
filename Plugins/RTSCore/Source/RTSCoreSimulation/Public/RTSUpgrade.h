#pragma once
#include "RTSMissionState.h"
#include <array>
#include <cmath>

namespace rts {
enum class Stat { MaxHealth, Damage, Speed, GatherRate, BuildRate, Count };
struct Modifier {
    Stat stat;
    int flat=0, percent=0;
};
struct Upgrade {
    std::string id;
    int unit;
    std::vector<Modifier> modifiers;
    int schema=1;
};
struct UpgradeOrder { int player; std::string id; bool enable; };

// Sum signed effects once per stat. Rounding and clamping happen only at
// the end, so changing research order or removing a source cannot drift.
struct StatTotals {
    std::int64_t flat=0, percent=0;
    int value(double base) const {
        const double scaled=(base+flat)*std::max<std::int64_t>(0,100+percent)/100.;
        return static_cast<int>(std::clamp(std::floor(scaled),1.,1000000.));
    }
};
}
