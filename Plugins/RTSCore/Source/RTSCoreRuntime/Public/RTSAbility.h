#pragma once
#include "RTSEconomy.h"
#include "RTSStatus.h"
#include "RTSMissionState.h"

namespace rts {
enum class AbilityEffect { EnemyDamage, FriendlyHeal, PassiveHeal, ApplyStatus, Cleanse };
struct Ability {
    std::string id;
    int unit;
    AbilityEffect effect;
    int amount, rangeCm, castTicks, cooldownTicks;
    Amounts costs{};
    int threshold=0, schema=1;
    StatusEffect status{};
    bool appliesStatus() const { return effect==AbilityEffect::ApplyStatus; }
    bool cleanses() const { return effect==AbilityEffect::Cleanse; }
    bool passive() const { return effect==AbilityEffect::PassiveHeal; }
    bool valid(const Economy& bank) const {
        if (schema!=1 || !missionName(id) || unit<=0 || cooldownTicks<=0 ||
            !bank.validOpening(costs)) return false;
        for (const auto& cost:costs) if (cost.second<=0) return false;
        if (!appliesStatus() && !status.id.empty()) return false;
        if (appliesStatus() || cleanses())
            return amount==0 && rangeCm>0 && castTicks>0 && !threshold && (cleanses() || status.valid());
        if (amount<=0) return false;
        if (passive()) return costs.empty() && !rangeCm && !castTicks && threshold>0 && threshold<=100;
        return (effect==AbilityEffect::EnemyDamage || effect==AbilityEffect::FriendlyHeal) &&
            rangeCm>0 && castTicks>0 && !threshold;
    }
};
using AbilityBook=std::map<std::string,Ability>;
struct AbilityOrder {
    int player;
    std::uint64_t caster,target;
    std::string key;
};
struct Cast {
    AbilityOrder order;
    std::uint64_t finish;
};
}
