#pragma once
#include <cstdint>
#include "RTSRuntime.h"
#include "RTSNavigation.h"
#include "RTSTerrain.h"
#include "RTSAI.h"
#include "RTSFormation.h"
#include "RTSConditions.h"
#include "RTSAbility.h"
#include "RTSVisibility.h"
#include "RTSGameMode.h"
#include <map>
#include <unordered_map>
#include <set>
#include <string>
#include <vector>
#include <variant>
#include <utility>

namespace rts {
using Id = std::uint64_t;
enum class Capability { Move, Gather, Build, Produce, Attack };
struct Attributes {
    int maxHealth=100, cargoCapacity=0, gatherRate=0, buildRate=0, productKey=0;
    int damage=0, cooldownTicks=0;
    double rangeCm=0;
};
struct Definition {
    int key, lifetime;
    SpatialRules spatial{};
    double speed=500;
    Attributes attributes{};

    int depositKey=0, stock=0;
    bool storage=false;
    int buildWork=0;
    double halfWidth=0;
    int productionTicks=40;

    bool supports(Capability ability) const {
        switch (ability) {
        case Capability::Move: return !spatial.stationary;
        case Capability::Gather: return attributes.gatherRate>0;
        case Capability::Build: return attributes.buildRate>0;
        case Capability::Produce: return attributes.productKey>0;
        case Capability::Attack: return attributes.damage>0;
        }
        return false;
    }
    const char* invalidAttributes() const {
        if (!std::isfinite(halfWidth) || halfWidth<0 || buildWork<0 || (buildWork>0)!=(halfWidth>0) ||
            (buildWork && (!spatial.stationary || lifetime || depositKey || storage)))
            return "Construction needs a permanent stationary non-resource type with positive work and half width";
        if (storage && (!spatial.stationary || depositKey)) return "Storage requires a stationary non-deposit type";
        if (depositKey<0 || stock<0 || (depositKey>0)!=(stock>0) || (stock && !spatial.stationary))
            return "Deposits require a stationary type, positive resource key and stock";
        const auto& a=attributes;
        if (a.maxHealth<=0) return "MaxHealth must be positive";
        if (a.cargoCapacity<0 || a.gatherRate<0 || (a.cargoCapacity>0)!=(a.gatherRate>0))
            return "CargoCapacity and GatherRate must both be positive or both zero";
        if (a.buildRate<0 || (spatial.stationary && (a.buildRate || a.gatherRate)))
            return "BuildRate must be nonnegative and workers must be mobile";
        if (a.productKey<0 || (a.productKey && (!spatial.stationary || productionTicks<=0)))
            return "Production requires a stationary facility and positive product key and duration";
        if (!std::isfinite(a.rangeCm) || a.rangeCm<0 || a.damage<0 || a.cooldownTicks<0 ||
            (a.damage>0)!=(a.rangeCm>0) || (a.damage>0)!=(a.cooldownTicks>0))
            return "Damage, RangeCm and CooldownTicks must all be positive or all zero";
        return nullptr;
    }
};

inline bool validUpgrade(const Upgrade& upgrade,const Definition* type) {
    if (!type || type->spatial.stationary || type->lifetime || upgrade.schema!=1 ||
        !missionName(upgrade.id) || upgrade.modifiers.empty()) return false;
    std::set<Stat> seen;
    for (const auto& mod:upgrade.modifiers) {
        if (mod.stat<Stat::MaxHealth || mod.stat>=Stat::Count || !seen.insert(mod.stat).second ||
            (!mod.flat && !mod.percent) || mod.flat < -1000000 || mod.flat>1000000 ||
            mod.percent < -100 || mod.percent>1000) return false;
        if ((mod.stat==Stat::Damage && !type->supports(Capability::Attack)) ||
            (mod.stat==Stat::GatherRate && !type->supports(Capability::Gather)) ||
            (mod.stat==Stat::BuildRate && !type->supports(Capability::Build))) return false;
    }
    return true;
}

struct Harvest {
    int depositKey=0, remaining=0;
    int cargoKey=0, cargo=0;
    Id source=0, destination=0;
    bool storage=false;
};
struct Construction {
    Id builder=0;
    int done=0, required=0;
    bool complete() const { return required && !builder; }
};
struct Production {
    static constexpr size_t capacity=5;
    std::vector<Id> orders{};
    int product=0, done=0, required=0;
    bool blocked=false, hasRally=false;
    Vector3 rally{};
};
struct Entity { int owner, key; Id age; int lifetime; Transform transform{}; Id discontinuity=0; Harvest harvest{}; Construction site{}; Production production{}; int health=100, maxHealth=100;
    Id attackTarget=0, nextFire=0;
    StatusList statuses{};
};
enum class Action { Spawn, Destroy, SpawnAt, Teleport, Rotate, Move, AppendMove, Stop, Gather, Deliver, Build, CancelBuild, Produce, CancelProduction, Rally, ClearRally, Attack };
struct Command { Action action; int issuer; int key; Id target; Transform transform{}; bool keepAltitude=false; Id request=0; Id source=0; };
// Gameplay orders only. Lifecycle and diagnostic commands cannot be bound by a catalog.
enum class OrderTarget { None, Point, Entity, QueueItem };
enum class OrderChannel { Group, Construction, Production };
struct OrderRule {
    Action action;
    const char* verb;
    OrderTarget target;
    OrderChannel channel;
    Capability capability;

    bool allows(const Definition& type) const {
        return type.supports(capability) || (action==Action::Stop && type.supports(Capability::Attack));
    }
    bool validInput(Id source,Vector3 goal) const {
        return goal.valid() && ((target==OrderTarget::Entity || target==OrderTarget::QueueItem)==(source!=0));
    }
    bool valid(const Command& c) const {
        return c.action==action && c.target && validInput(c.source,c.transform.position) &&
            (action==Action::Build ? c.key>0 : c.key==0);
    }
};
inline constexpr OrderRule orderRules[]={
    {Action::Move,"Move",OrderTarget::Point,OrderChannel::Group,Capability::Move},
    {Action::AppendMove,"AppendMove",OrderTarget::Point,OrderChannel::Group,Capability::Move},
    {Action::Stop,"Stop",OrderTarget::None,OrderChannel::Group,Capability::Move},
    {Action::Gather,"Gather",OrderTarget::Entity,OrderChannel::Group,Capability::Gather},
    {Action::Deliver,"Deliver",OrderTarget::Entity,OrderChannel::Group,Capability::Gather},
    {Action::Attack,"Attack",OrderTarget::Entity,OrderChannel::Group,Capability::Attack},
    {Action::Build,"Build",OrderTarget::Point,OrderChannel::Construction,Capability::Build},
    {Action::CancelBuild,"CancelBuild",OrderTarget::None,OrderChannel::Construction,Capability::Build},
    {Action::Produce,"Produce",OrderTarget::None,OrderChannel::Production,Capability::Produce},
    {Action::CancelProduction,"CancelProduction",OrderTarget::QueueItem,OrderChannel::Production,Capability::Produce},
    {Action::Rally,"Rally",OrderTarget::Point,OrderChannel::Production,Capability::Produce},
    {Action::ClearRally,"ClearRally",OrderTarget::None,OrderChannel::Production,Capability::Produce}
};
inline const OrderRule* orderRule(Action action) {
    for (const auto& rule:orderRules) if (rule.action==action) return &rule;
    return nullptr;
}
inline const OrderRule* orderRule(const std::string& verb) {
    for (const auto& rule:orderRules) if (rule.verb==verb) return &rule;
    return nullptr;
}
inline bool supportsOrder(const Definition& type,Action action) {
    const auto* rule=orderRule(action);
    return rule && rule->allows(type);
}

enum class Result { Created, Removed, Expired, Invalid, Missing, Forbidden, Teleported, Rotated, OutsideBounds, Restricted,
    Moving, Queued, Stopped, Arrived, Blocked, RouteFull, Moved, Gathering, StockChanged, CargoFull, Depleted, SourceLost, WrongResource,
    Delivering, Delivered, StorageFull, StorageLost, EmptyCargo, Returning,
    Started, Progress, Completed, Cancelled, Occupied, Unaffordable, Busy, NoSite,
    Training, TrainingProgress, ProductionCancelled, Produced, ExitBlocked, QueueFull, UnknownOrder, RallySet, RallyCleared,
    Damaged, Healed, FullHealth, Killed, Attacking, Fired, AttackEnded, InvalidTarget,
    MatchStarted, MatchNotReady, Defeated, Victory, Draw, AttributesChanged, TreatyChanged };
struct Event { Id tick; Result result; Id id; int player; Id request=0; int subject=0, amount=0; };

struct Outcome {
    int objective=0, winner=-1, coWinner=-1;
    Id started=0, ended=0;
    std::set<int> players,defeated;
    bool missionControlled=false;
    std::string rule{};
};

enum class SpatialChange { Spawn, Travel, Teleport, Remove };
struct SpatialDelta {
    SpatialChange cause;
    Id entity;
    int owner, type;
    Vector3 from, to;
};

struct FactionAccess {
    std::set<int> entities, builds, products;
    ResearchState research{};
    AbilityBook book{};
    std::map<std::string,Upgrade> activeUpgrades;
    std::map<int,Definition> effective;
};

class Model {
    friend class CommandHistory;
    friend class SimulationArchive;
    SystemPolicy activeSystems;
    RuleBook conditions;
    std::map<int,FactionAccess> factions;
    const FactionAccess* accessFor(int player) const {
        auto it=factions.find(player);
        return it==factions.end()?nullptr:&it->second;
    }
    friend class MissionRuntime;
    friend class MissionActions;
    // Only region missions retain this tick's accepted spatial changes.
    bool traceMotion=false;
    std::vector<SpatialDelta> motion;
    void recordMotion(SpatialChange cause,Id id,const Entity& unit,Vector3 to={}) {
        if (traceMotion) motion.push_back({cause,id,unit.owner,unit.key,unit.transform.position,to});
    }
    bool waitingForRoster=false;
    std::map<int,int> catalog;
    Bounds world{};
    std::map<Id,Entity> entities;
    // Trusted effects share tick order and capacity with player commands, but
    // cannot be selected through any player action or network order.
    struct HealthChange { Id target; int amount; bool healing; };
    using Payload=std::variant<Command,HealthChange,ResearchOrder,UpgradeOrder,AbilityOrder,TreatyOrder,FormationOrder>;
    struct Entry { CommandStamp stamp; Payload payload; };
    std::vector<Entry> pending;
    Id sequence=0, applied=0;
    bool saving=false, stopped=false;
    bool acceptsInput() const {
        return ready && !stopped && !saving && !waitingForRoster && !outcomeState.ended &&
            sequence!=std::numeric_limits<Id>::max() && tick!=std::numeric_limits<Id>::max();
    }
    bool enqueue(Payload payload) {
        if (!acceptsInput()) return false;
        pending.push_back({{++sequence,tick,tick+1},std::move(payload)});
        return true;
    }
    size_t extraMembers=0;
    FormationRules formation;
    std::vector<PlayerNotice> playerNotices;
    std::map<Id,Cast> casts;
    std::map<Id,std::map<std::string,Id>> cooldowns;
    void abilityNotice(int player,Id caster,const std::string& message) {
        playerNotices.push_back({player,"Ability "+message+" #"+std::to_string(caster)});
    }
    void interrupt(Id caster) {
        const auto it=casts.find(caster);
        if (it==casts.end()) return;
        const auto& order=it->second.order;
        const auto& spec=factions.at(order.player).book.at(order.key);
        if (!spec.costs.empty()) ledger.settleJob(JobKind::Ability,caster,true);
        abilityNotice(order.player,caster,"interrupted "+spec.id);
        casts.erase(it);
    }
    std::set<Id> affected;
    void statusChanged(Id id,Entity& unit) {
        if (unit.statuses.empty()) affected.erase(id);
        else affected.insert(id);
        events.push_back({tick,Result::AttributesChanged,id,unit.owner});
    }
    void applyStatus(Id id,const Ability& spec) {
        auto& unit=entities.at(id);
        auto& list=unit.statuses;
        if (spec.cleanses()) {
            list.erase(std::remove_if(list.begin(),list.end(),[](const auto& s){return s.effect.harmful;}),list.end());
        } else {
            const auto& effect=spec.status;
            const auto key=missionKey(effect.id);
            auto it=std::lower_bound(list.begin(),list.end(),key,
                [](const auto& s,const auto& k){return missionKey(s.effect.id)<k;});
            if (it==list.end() || missionKey(it->effect.id)!=key)
                list.insert(it,ActiveStatus{effect,1,tick+effect.duration,effect.interval ? tick+effect.interval : 0});
            else {
                it->stacks=std::min(it->stacks+1,effect.maxStacks);
                it->expires=tick+effect.duration; // Refresh never delays a pending pulse.
            }
        }
        statusChanged(id,unit);
    }
    void statusTick() {
        for (auto it=affected.begin();it!=affected.end();) {
            const auto id=*it++;
            auto& unit=entities.at(id);
            auto& list=unit.statuses;
            const auto size=list.size();
            list.erase(std::remove_if(list.begin(),list.end(),[&](const auto& s){return s.expires<=tick;}),list.end());
            if (size!=list.size()) statusChanged(id,unit);
            // A lethal pulse destroys the unit and its list immediately.
            for (auto& s:list) {
                if (!s.nextPulse || tick<s.nextPulse) continue;
                s.nextPulse+=s.effect.interval;
                const int amount=s.effect.pulse*s.stacks;
                apply(HealthChange{id,std::abs(amount),amount>0});
                if (!entities.count(id)) break;
            }
        }
    }
    void clearStatuses() {
        while (!affected.empty()) {
            const auto id=*affected.begin();
            auto& unit=entities.at(id);
            unit.statuses.clear();
            statusChanged(id,unit);
        }
    }
    Diplomacy diplomacyState;
    int territoryWest=-1, territoryEast=-1;
    std::vector<Territory> zones;
    GameModeRules modeRules;
    HillScore hillScore;
    Id territoryRevision=0;
    void territoryTick() {
        if (zones.empty() || !outcomeState.started || outcomeState.ended) return;
        const bool allied=diplomacyState.between(territoryWest,territoryEast)==Relation::Allied;
        for (auto& zone:zones) {
            bool west=false,east=false;
            for (const auto& pair:entities) {
                const auto& unit=pair.second;
                if (types.at(unit.key).spatial.stationary || !zone.spec.box.contains(unit.transform.position)) continue;
                west|=unit.owner==territoryWest;
                east|=unit.owner==territoryEast;
                if (west && east) break;
            }
            const int previous=zone.owner, progress=zone.progress, claimant=zone.claimant;
            const bool contested=zone.contested;
            zone.advance(territoryWest,territoryEast,allied,west,east);
            if (previous!=zone.owner || progress!=zone.progress || claimant!=zone.claimant || contested!=zone.contested)
                territoryRevision=tick;
            if (modeRules.scores(zone.spec)) {
                const int occupant=west==east ? -1 : west ? territoryWest : territoryEast;
                if (hillScore.advance(occupant,zone)) territoryRevision=tick;
                if (hillScore.ticks==modeRules.holdTicks) {
                    outcomeState.winner=hillScore.player;
                    outcomeState.ended=tick;
                    const int loser=hillScore.player==territoryWest ? territoryEast : territoryWest;
                    outcomeState.defeated.insert(loser);
                    events.push_back({tick,Result::Defeated,0,loser});
                    events.push_back({tick,Result::Victory,0,hillScore.player});
                    ledger.finish();
                    return;
                }
            }
            if (zone.owner<0 || previous!=zone.owner || zone.contested || zone.claimant>=0) continue;
            if (++zone.elapsed<zone.spec.period) continue;
            zone.elapsed=0;
            const int key=zone.spec.resource;
            const int paid=std::min(zone.spec.amount,ledger.space(zone.owner,key));
            if (paid && ledger.credit(zone.owner,key,paid))
                playerNotices.push_back({zone.owner,"Territory "+zone.spec.id+" +"+std::to_string(paid)+
                    (key==1 ? " Metal" : " Energy")});
        }
    }
    GroundSurface surface;
    SightRules sightRules;
    std::map<int,SightView> views;
    Id sightRevision=0;
    struct Sensors {
        const Model& model;
        int player;
        std::vector<std::pair<Vector3,int>> eyes;
        bool friendly(int owner) const {
            return owner==player || (model.sightRules.share &&
                model.diplomacyState.between(player,owner)==Relation::Allied);
        }
        Sensors(const Model& m,int viewer):model(m),player(viewer) {
            for (const auto& pair:m.entities) {
                const auto& e=pair.second;
                if (!friendly(e.owner) || e.harvest.depositKey || e.site.builder) continue;
                eyes.emplace_back(e.transform.position,m.types.at(e.key).spatial.stationary ?
                    m.sightRules.building : m.sightRules.mobile);
            }
        }
        bool sees(Vector3 point) const {
            point=model.surface.project(point);
            for (const auto& eye:eyes)
                if (model.sightRules.reaches(eye.first,point,eye.second) &&
                    model.surface.clearSight(eye.first,point)) return true;
            return false;
        }
        bool knows(const Entity& e) const {
            return (!e.harvest.depositKey && friendly(e.owner)) || sees(e.transform.position);
        }
    };
    // Orders can follow movement, destruction or a treaty in the same tick.
    bool targetVisible(int player,const Entity& target) const {
        return views.empty() || (views.count(player) && Sensors(*this,player).knows(target));
    }
    void apply(TreatyOrder order) {
        if (diplomacyState.change(order))
            events.push_back({tick,Result::TreatyChanged,0,order.player});
    }
    const char* targetError(const AbilityOrder& order,const Ability& spec) const {
        const auto target=entities.find(order.target);
        if (target==entities.end() || target->second.harvest.depositKey || target->second.site.builder)
            return "invalid target";
        const auto& dest=target->second;
        if (!targetVisible(order.player,dest)) return "invalid target";
        const auto relation=diplomacyState.between(order.player,dest.owner);
        if (relation==Relation::Neutral) return "invalid target";
        if (spec.appliesStatus() || spec.cleanses()) {
            if (types.at(dest.key).spatial.stationary ||
                (relation==Relation::Allied)==spec.status.harmful) return "invalid target";
            if (spec.cleanses() && std::none_of(dest.statuses.begin(),dest.statuses.end(),
                [](const auto& s){return s.effect.harmful;})) return "nothing to cleanse";
            if (spec.appliesStatus() && dest.statuses.size()>=16 &&
                std::none_of(dest.statuses.begin(),dest.statuses.end(),[&](const auto& s){
                    return missionKey(s.effect.id)==missionKey(spec.status.id);
                })) return "status limit";
        }
        const bool healing=spec.effect==AbilityEffect::FriendlyHeal;
        if (!spec.appliesStatus() && !spec.cleanses() && (relation==Relation::Allied)!=healing) return "invalid target";
        if (healing && dest.health==dest.maxHealth) return "full health";
        if (pathLength(entities.at(order.caster).transform.position,dest.transform.position)>spec.rangeCm)
            return "out of range";
        return nullptr;
    }
    void apply(const AbilityOrder& order) {
        const auto id=order.caster;
        auto report=[&](const std::string& text){ abilityNotice(order.player,id,text); };
        const auto unit=entities.find(id);
        if (unit==entities.end() || unit->second.owner!=order.player) return report("forbidden");
        if (order.key.empty()) {
            if (!casts.count(id)) return report("idle");
            return interrupt(id);
        }
        const auto& book=factions.at(order.player).book;
        const auto it=book.find(order.key);
        if (it==book.end() || it->second.unit!=unit->second.key) return report("unavailable");
        const auto& spec=it->second;
        if (spec.passive()) return report("passive "+spec.id);
        if (casts.count(id) || jobs.count(id) || gathering.count(id) || routes.count(id) || attackers.count(id))
            return report("busy "+spec.id);
        if (cooldown(id,order.key)) return report("cooldown "+spec.id);
        if (const auto* error=targetError(order,spec)) return report(std::string(error)+" "+spec.id);
        if (!spec.costs.empty() && !ledger.reserveCosts(JobKind::Ability,id,order.player,spec.costs))
            return report("unaffordable "+spec.id);
        casts.emplace(id,Cast{order,tick+spec.castTicks-1});
        report("started "+spec.id);
    }
    void abilityTick() {
        // Earlier hits may interrupt or kill later casters. Resolve by entity ID.
        for (auto it=casts.begin();it!=casts.end();) {
            const auto id=it->first;
            const auto order=it->second.order;
            const auto& spec=factions.at(order.player).book.at(order.key);
            if (!entities.count(id) || targetError(order,spec)) interrupt(id);
            else if (tick>=it->second.finish) {
                casts.erase(it);
                if (!spec.costs.empty()) ledger.settleJob(JobKind::Ability,id,false);
                cooldowns[id][order.key]=tick+spec.cooldownTicks;
                abilityNotice(order.player,id,"completed "+spec.id);
                if (spec.appliesStatus() || spec.cleanses()) applyStatus(order.target,spec);
                else apply(HealthChange{order.target,spec.amount,spec.effect==AbilityEffect::FriendlyHeal});
            }
            it=casts.upper_bound(id);
        }
    }
    void afterDamage(Id id,Entity& entity) {
        if (!activeSystems.abilities) return;
        interrupt(id);
        const auto* access=accessFor(entity.owner);
        if (!access) return;
        for (const auto& pair:access->book) {
            const auto& spec=pair.second;
            if (!spec.passive() || spec.unit!=entity.key || cooldown(id,pair.first) ||
                100LL*entity.health>static_cast<std::int64_t>(entity.maxHealth)*spec.threshold) continue;
            cooldowns[id][pair.first]=tick+spec.cooldownTicks;
            abilityNotice(entity.owner,id,"triggered "+spec.id);
            apply(HealthChange{id,spec.amount,true});
        }
    }
    void apply(const ResearchOrder& order) {
        auto& state=factions.at(order.player).research;
        const bool idle=state.active.empty();
        if (!order.cancel && !studyAllowed(order.player,order.id))
            playerNotices.push_back({order.player,"Research requires "+conditions.studies.at(missionKey(order.id)).rule});
        else playerNotices.push_back({order.player,state.apply(ledger,order)});
        if (aiSeat>=0 && order.player==aiSeat && !order.cancel) {
            if (idle && !state.active.empty()) ++aiStats.studies;
            else ++aiStats.rejected;
        }
    }
    const Definition& stats(const Entity& entity) const {
        return *effectiveDefinition(entity.owner,entity.key);
    }
    void refreshStats(int player,int key) {
        auto& access=factions.at(player);
        std::array<StatTotals,static_cast<size_t>(Stat::Count)> sums{};
        for (const auto& pair:access.activeUpgrades) {
            if (pair.second.unit!=key) continue;
            for (const auto& mod:pair.second.modifiers) {
                auto& sum=sums.at(static_cast<size_t>(mod.stat));
                sum.flat+=mod.flat;
                sum.percent+=mod.percent;
            }
        }
        auto current=types.at(key);
        auto adjust=[&](Stat stat,auto& value) {
            const auto& sum=sums.at(static_cast<size_t>(stat));
            if (sum.flat || sum.percent) value=sum.value(value);
        };
        auto& a=current.attributes;
        adjust(Stat::MaxHealth,a.maxHealth);
        adjust(Stat::Damage,a.damage);
        adjust(Stat::Speed,current.speed);
        adjust(Stat::GatherRate,a.gatherRate);
        adjust(Stat::BuildRate,a.buildRate);
        access.effective.insert_or_assign(key,current);
        for (auto& pair:entities) {
            auto& entity=pair.second;
            if (entity.owner!=player || entity.key!=key) continue;
            if (entity.maxHealth==a.maxHealth) continue;
            events.push_back({tick,Result::AttributesChanged,pair.first,player});
            entity.maxHealth=a.maxHealth;
            entity.health=std::min(entity.health,entity.maxHealth);
        }
    }
    void apply(const UpgradeOrder& order) {
        auto& access=factions.at(order.player);
        const auto id=missionKey(order.id);
        for (const auto& completed:access.research.completed) {
            for (const auto& upgrade:access.research.tree.at(completed).upgrades) {
                if (missionKey(upgrade.id)!=id) continue;
                const bool changed=order.enable ? access.activeUpgrades.emplace(id,upgrade).second :
                    access.activeUpgrades.erase(id)!=0;
                if (changed) refreshStats(order.player,upgrade.unit);
                const char* status=!changed ? "Upgrade unchanged " :
                    order.enable ? "Upgrade enabled " : "Upgrade disabled ";
                playerNotices.push_back({order.player,status+upgrade.id});
                return;
            }
        }
        playerNotices.push_back({order.player,"Upgrade unavailable "+order.id});
    }
    void researchTick() {
        for (auto& pair:factions) {
            auto& state=pair.second.research;
            if (state.active.empty()) continue;
            const bool refund=!canPlay(pair.first);
            if (!refund && ++state.progress<state.tree.at(state.active).ticks) continue;
            const auto source=state.active;
            playerNotices.push_back({pair.first,state.finish(ledger,pair.first,refund)});
            if (state.completed.count(source))
                for (const auto& upgrade:state.tree.at(source).upgrades)
                    apply(UpgradeOrder{pair.first,upgrade.id,true});
        }
    }
    std::vector<Event> events;
    Id next=1, tick=0;
    double debt=0;
    int hz=20;
    bool ready=false, paused=false;

    Navigation navigation,airNavigation;
    NavigationRules lanes;
    std::vector<Barrier> airTerrain;
    const Navigation& planner(int key) const {
        return lanes.enabled() && key==lanes.airType ? airNavigation : navigation;
    }
    double flightLevel(int key) const { return key==lanes.airType ? lanes.altitude : 0.; }
    struct Traffic {
        int wait=0, attempts=0;
        Id blocker=0;
        Vector3 last{};
    };
    std::map<Id,Traffic> traffic;
    std::map<int,Definition> types;
    std::map<Id,Route> routes;

    // Ordered by worker ID so contention for the final units is deterministic.
    std::set<Id> gathering;

    void insertEntity(Id id,Entity entity) {
        entity.health=entity.maxHealth=stats(entity).attributes.maxHealth;
        recordMotion(SpatialChange::Spawn,id,entity,entity.transform.position);
        entities.emplace(id,std::move(entity));
    }

    std::set<Id> attackers;

    void clearAttack(Id id) {
        if (!attackers.erase(id)) return;
        auto& unit=entities.at(id);
        unit.attackTarget=0;
        events.push_back({tick,Result::AttackEnded,id,unit.owner});
    }

    // Weapons use center-to-center XYZ distance. Obstacles constrain locomotion.
    // Aim just inside range, trying other sides if a footprint covers that point.
    bool approachEnemy(const Entity& unit,const Entity& enemy,Route& path) const {
        const auto& spec=types.at(unit.key);
        const auto a=unit.transform.position,b=enemy.transform.position;
        const double range=spec.attributes.rangeCm;
        if (pathLength(a,b)<=range) return true;
        if (spec.spatial.stationary) return false;
        const double z=spec.spatial.restrictZ ? std::clamp(b.z,spec.spatial.lowZ,spec.spatial.highZ) : b.z;
        const double dz=std::abs(z-b.z);
        if (dz>range) return false;
        const double radius=std::sqrt(std::max(0.,(range-dz)*(range+dz)));
        const double dx=a.x-b.x,dy=a.y-b.y,length=std::hypot(dx,dy);
        auto tryPoint=[&](Vector3 point) {
            point=surface.project(point);
            if (!world.contains(point) || !spec.spatial.allows(point) || pathLength(point,b)>range) return false;
            path=planner(unit.key).plan(a,point);
            return !path.empty();
        };
        const double scale=(range/pathLength(a,b))*(1.-1.e-9);
        if (tryPoint({b.x+dx*scale,b.y+dy*scale,b.z+(a.z-b.z)*scale})) return true;
        const double d=radius*(1.-1.e-9);
        if (length && tryPoint({b.x+dx/length*d,b.y+dy/length*d,z})) return true;
        for (auto point:std::initializer_list<Vector3>{{b.x-d,b.y,z},{b.x+d,b.y,z},
                {b.x,b.y-d,z},{b.x,b.y+d,z},{b.x,b.y,z}})
            if (tryPoint(point)) return true;
        return false;
    }

    Result attack(const Command& c,Entity& unit) {
        if (!activeSystems.combat) return Result::Restricted;
        if (!supportsOrder(types.at(unit.key),Action::Attack) || unit.site.builder || unit.harvest.depositKey)
            return Result::Restricted;
        const auto enemy=entities.find(c.source);
        if (enemy==entities.end() || !targetVisible(unit.owner,enemy->second)) return Result::Missing;
        if (diplomacyState.between(unit.owner,enemy->second.owner)!=Relation::Hostile || enemy->second.harvest.depositKey) return Result::InvalidTarget;
        Route path;
        if (!approachEnemy(unit,enemy->second,path)) return Result::Blocked;
        cancel(c.target);
        unit.attackTarget=c.source;
        attackers.insert(c.target);
        if (!path.empty()) routes.emplace(c.target,std::move(path));
        return Result::Attacking;
    }

    void combatTick() {
        if (attackers.empty()) return;
        // Damage can erase later attackers and invalidate their routes.
        const std::vector<Id> order(attackers.begin(),attackers.end());
        for (Id id:order) {
            if (!attackers.count(id)) continue;
            auto& unit=entities.at(id);
            const auto target=entities.find(unit.attackTarget);
            if (target==entities.end() || !targetVisible(unit.owner,target->second) ||
                diplomacyState.between(unit.owner,target->second.owner)!=Relation::Hostile) {
                cancel(id);
                continue;
            }
            const auto a=unit.transform.position,b=target->second.transform.position;
            const auto& weapon=stats(unit).attributes;
            if (pathLength(a,b)>weapon.rangeCm) {
                const auto current=routes.find(id);
                if (current!=routes.end() && pathLength(current->second.back().position,b)<=weapon.rangeCm)
                    continue;
                Route path;
                if (!approachEnemy(unit,target->second,path)) {
                    cancel(id);
                    events.push_back({tick,Result::Blocked,id,unit.owner});
                } else routes[id]=std::move(path);
                continue;
            }
            routes.erase(id);
            if (tick<unit.nextFire) continue;
            if (pathLength(a,b)>0) faceTravel(unit.transform.rotation,{b.x-a.x,b.y-a.y,b.z-a.z});
            unit.nextFire=tick+static_cast<Id>(weapon.cooldownTicks);
            events.push_back({tick,Result::Fired,id,unit.owner});
            apply(HealthChange{unit.attackTarget,weapon.damage,false});
        }
        // Clear earlier pursuers too, before movement and snapshot publication.
        for (Id id:order)
            if (attackers.count(id) && !entities.count(entities.at(id).attackTarget)) cancel(id);
    }

    void cancel(Id id) {
        traffic.erase(id);
        interrupt(id);
        clearAttack(id);
        routes.erase(id);
        gathering.erase(id);
        auto& load=entities.at(id).harvest;
        load.source=load.destination=0;
    }

    Route approach(const Entity& worker,const Entity& target) const {
        const auto start=worker.transform.position;
        const auto goal=target.transform.position;
        if (!types.at(worker.key).spatial.allows(goal)) return {};
        auto path=navigation.plan(start,goal);
        if (path.empty()) return {};
        // Stop on the final unobstructed segment, within fork reach.
        const auto from=path.size()==1 ? start : path[path.size()-2].position;
        const double length=pathLength(from,goal);
        if (length<=250) path.back().position=from;
        else {
            const double t=250/length;
            path.back().position={goal.x+(from.x-goal.x)*t,goal.y+(from.y-goal.y)*t,goal.z+(from.z-goal.z)*t};
        }
        return path;
    }

    bool dispatchDelivery(Id id,Entity& worker) {
        double best=std::numeric_limits<double>::infinity();
        for (const auto& pair:entities) {
            const auto& depot=pair.second;
            if (!depot.harvest.storage || depot.owner!=worker.owner) continue;
            const double distance=pathLength(worker.transform.position,depot.transform.position);
            if (distance>=best) continue;
            auto path=approach(worker,depot);
            if (path.empty()) continue;
            best=distance;
            worker.harvest.destination=pair.first;
            routes[id]=std::move(path);
        }
        return worker.harvest.destination!=0;
    }

    Result unload(Id id,Entity& worker) {
        auto& load=worker.harvest;
        const auto depot=entities.find(load.destination);
        if (depot==entities.end() || depot->second.owner!=worker.owner || !depot->second.harvest.storage)
            return Result::StorageLost;
        if (routes.count(id)) return Result::Delivering;
        const int amount=std::min(load.cargo,ledger.space(worker.owner,load.cargoKey));
        if (!ledger.credit(worker.owner,load.cargoKey,amount)) return Result::StorageFull;
        load.cargo-=amount;
        const int resource=load.cargoKey;
        if (load.cargo) {
            events.push_back({tick,Result::Delivered,id,worker.owner,0,resource,amount});
            return Result::StorageFull;
        }
        const bool space=ledger.space(worker.owner,load.cargoKey)>0;
        load.destination=0;
        load.cargoKey=0;
        const auto node=entities.find(load.source);
        if (space && node!=entities.end() && node->second.harvest.remaining) {
            auto path=approach(worker,node->second);
            if (!path.empty()) {
                routes[id]=std::move(path);
                events.push_back({tick,Result::Delivered,id,worker.owner,0,resource,amount});
                return Result::Returning;
            }
        }
        return Result::Delivered;
    }

    void harvestTick() {
        for (Id id:gathering) {
            auto& worker=entities.at(id);
            auto& load=worker.harvest;
            const auto node=entities.find(load.source);
            const auto& spec=stats(worker).attributes;
            if (load.destination || node==entities.end() || routes.count(id)) continue;
            auto& stock=node->second.harvest;
            if (stock.remaining) {
                const int amount=std::min({spec.gatherRate,spec.cargoCapacity-load.cargo,stock.remaining});
                stock.remaining-=amount;
                load.cargoKey=stock.depositKey;
                load.cargo+=amount;
                events.push_back({tick,Result::StockChanged,node->first,node->second.owner});
                events.push_back({tick,Result::StockChanged,id,worker.owner});
            }
        }
        // Depletion also stops earlier workers still in transit on this tick.
        for (auto it=gathering.begin();it!=gathering.end();) {
            const Id id=*it++;
            auto& worker=entities.at(id);
            auto& load=worker.harvest;
            if (load.destination) {
                const int resource=load.cargoKey, cargo=load.cargo;
                const auto result=unload(id,worker);
                if (result==Result::Delivering) continue;
                events.push_back({tick,Result::StockChanged,id,worker.owner});
                if (result==Result::Delivered) events.push_back({tick,result,id,worker.owner,0,resource,cargo});
                else events.push_back({tick,result,id,worker.owner});
                if (result!=Result::Returning) cancel(id);
                continue;
            }
            const auto node=entities.find(load.source);
            Result outcome=Result::SourceLost;
            if (node!=entities.end()) {
                if (!node->second.harvest.remaining) outcome=Result::Depleted;
                else if (worker.harvest.cargo==types.at(worker.key).attributes.cargoCapacity) outcome=Result::CargoFull;
                else continue;
            }
            events.push_back({tick,Result::StockChanged,id,worker.owner});
            events.push_back({tick,outcome,id,worker.owner});
            if (load.cargo && outcome!=Result::SourceLost && ledger.space(worker.owner,load.cargoKey) &&
                dispatchDelivery(id,worker)) {
                events.push_back({tick,Result::Delivering,id,worker.owner});
            } else {
                if (load.cargo && outcome!=Result::SourceLost && ledger.find(worker.owner) &&
                    !ledger.space(worker.owner,load.cargoKey))
                    events.push_back({tick,Result::StorageFull,id,worker.owner});
                cancel(id);
            }
        }
    }

    // Explicit movement and rallies yield to same-owner traffic. Gathering,
    // pursuit and building already have their own approach and arrival semantics.
    // This index lives only during advanceRoutes. Keep the linear path for small orders.
    struct TrafficGrid {
        using Entry=std::pair<Id,const Entity*>;
        std::unordered_multimap<Id,Entry> cells;
        static int cell(double v) {
            // Saturate coordinates outside normal map sizes before integer conversion.
            return int(std::floor(std::clamp(v/256.,-1.e8,1.e8)));
        }
        static Id key(int x,int y) {
            return (Id(std::uint32_t(x))<<32)|std::uint32_t(y);
        }
        static Id bucket(Vector3 p) { return key(cell(p.x),cell(p.y)); }
        void relocate(Id id,Vector3 from,const Entity& unit) {
            const Id old=bucket(from),now=bucket(unit.transform.position);
            if (old==now) return;
            const auto range=cells.equal_range(old);
            for (auto it=range.first;it!=range.second;++it) {
                if (it->second.first!=id) continue;
                auto node=cells.extract(it);
                node.key()=now;
                cells.insert(std::move(node));
                return;
            }
        }
        template<class Visit>
        bool visit(Vector3 start,Vector3 end,double pad,Visit consider) const {
            if (cells.empty() || !end.valid()) return false;
            const int x0=cell(std::min(start.x,end.x)-pad),x1=cell(std::max(start.x,end.x)+pad);
            const int y0=cell(std::min(start.y,end.y)-pad),y1=cell(std::max(start.y,end.y)+pad);
            // Very long sweeps can cross more cells than there are units.
            if (x1-x0>8 || y1-y0>8) return false;
            for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
                const auto range=cells.equal_range(key(x,y));
                for (auto it=range.first;it!=range.second;++it)
                    consider(it->second.first,*it->second.second);
            }
            return true;
        }
    };
    bool yieldToTraffic(Id id,const Entity& unit,Vector3 end,Route& path,const TrafficGrid& grid) {
        if (!lanes.enabled() || jobs.count(id) || attackers.count(id) || gathering.count(id)) return false;
        const auto start=unit.transform.position;
        Id blocker=0;
        Vector3 center{};
        auto consider=[&](Id candidate,const Entity& other) {
            if ((blocker && candidate>=blocker) || candidate==id || other.owner!=unit.owner) return;
            const auto point=other.transform.position;
            if (point.z!=start.z) return;
            const auto area=footprint(point,lanes.spacing);
            if (!area.intersects(start,end) || types.at(other.key).spatial.stationary) return;
            // Allow already overlapping spawns to separate.
            if (area.intersects(start,start) && pathLength(end,point)>pathLength(start,point)) return;
            blocker=candidate;
            center=point;
        };
        // A conservative margin includes rounded boundary contacts. The lowest
        // matching ID wins regardless of hash table or cell traversal order.
        if (!grid.visit(start,end,lanes.spacing*2.,consider)) {
            for (const auto& pair:entities) {
                consider(pair.first,pair.second);
                if (blocker) break;
            }
        }
        if (blocker) {
            const auto box=footprint(center,lanes.spacing);
            auto& state=traffic[id];
            // A file of units already moving toward the same exit should drain
            // through the opening. Replan only after the blocker stalls.
            if (formation.enabled() && routes.count(blocker)) {
                const auto a=path.back().position,b=routes.at(blocker).back().position;
                const double alignment=(a.x-start.x)*(b.x-center.x)+(a.y-start.y)*(b.y-center.y);
                if (alignment>0 && (state.blocker!=blocker || pathLength(state.last,center)>0)) {
                    state.blocker=blocker;
                    state.last=center;
                    state.wait=0;
                    return true;
                }
            }
            if (++state.wait>=lanes.yieldTicks) {
                state.wait=0;
                if (++state.attempts>8) {
                    path.clear();
                    events.push_back({tick,Result::Blocked,id,unit.owner});
                } else if (planner(unit.key).bypass(world,start,box,path)) {
                    playerNotices.push_back({unit.owner,"Traffic detour #"+std::to_string(id)});
                }
            }
            return true;
        }
        if (auto it=traffic.find(id);it!=traffic.end()) it->second.wait=0;
        return false;
    }
    void advanceRoutes() {
        TrafficGrid grid;
        if (lanes.enabled() && routes.size()>=16) {
            grid.cells.reserve(entities.size());
            for (const auto& pair:entities)
                if (!types.at(pair.second.key).spatial.stationary)
                    grid.cells.emplace(TrafficGrid::bucket(pair.second.transform.position),TrafficGrid::Entry{pair.first,&pair.second});
        }
        for (auto it=routes.begin();it!=routes.end();) {
            const Id id=it->first;
            auto& e=entities.at(id);
            auto& p=e.transform.position;
            const auto initial=p;
            auto& path=it->second;
            double remaining=statusSpeed(e.statuses,stats(e).speed)/hz;
            bool moved=false;
            while (!path.empty() && remaining>0) {
                const auto goal=path.front();
                const auto b=surface.project(goal.position);
                // Ground speed is measured in XY. Every substep follows the same triangulation.
                const double length=surface.enabled() ? std::hypot(b.x-p.x,b.y-p.y) : pathLength(p,b);
                if (length>0) {
                    const Vector3 delta{b.x-p.x,b.y-p.y,b.z-p.z};
                    const double fraction=std::min(1.,remaining/length);
                    if (yieldToTraffic(id,e,{p.x+fraction*delta.x,p.y+fraction*delta.y,p.z+fraction*delta.z},path,grid)) break;
                    faceTravel(e.transform.rotation,delta);
                    moved=true;
                    if (length>remaining) {
                        const double t=remaining/length;
                        const auto end=surface.project({p.x+t*delta.x,p.y+t*delta.y,p.z+t*delta.z});
                        recordMotion(SpatialChange::Travel,id,e,end);
                        p=end;
                        break;
                    }
                }
                if (length>0) recordMotion(SpatialChange::Travel,id,e,b);
                p=b;
                remaining-=length;
                path.pop_front();
                if (goal.destination) traffic.erase(id);
                if (goal.destination) events.push_back({tick,Result::Arrived,id,e.owner});
            }
            // Later movers must see the position reached earlier in this same tick.
            if (moved && !grid.cells.empty()) grid.relocate(id,initial,e);
            if (moved) events.push_back({tick,Result::Moved,id,e.owner});
            if (path.empty()) { traffic.erase(id); it=routes.erase(it); }
            else ++it;
        }
    }

    Economy ledger;
    std::map<Id,Id> jobs; // worker -> site
    std::vector<Barrier> terrain;
    size_t mapObstacles=0;
    double buildingClearance=0;

    static Barrier footprint(Vector3 point,double radius) {
        return {point.x-radius,point.y-radius,point.x+radius,point.y+radius};
    }
    static bool overlaps(Barrier a,Barrier b) {
        return a.x0<=b.x1 && a.x1>=b.x0 && a.y0<=b.y1 && a.y1>=b.y0;
    }
    bool insideBuilding(Vector3 point) const {
        const auto& blocks=navigation.barriers();
        for (size_t i=terrain.size();i<blocks.size();++i)
            if (navigation.expanded(blocks[i]).intersects(point,point)) return true;
        return false;
    }
    Result placement(int player,Id worker,int key,Vector3 point,Route& route) const {
        const auto found=entities.find(worker);
        const auto* spec=definition(key);
        if (found==entities.end()) return Result::Missing;
        const auto& unit=found->second;
        if (unit.owner!=player) return Result::Forbidden;
        if (!spec || !spec->buildWork || !ledger.price(key) || !point.valid()) return Result::Invalid;
        if (const auto* access=accessFor(player); access && !access->builds.count(key)) return Result::Restricted;
        const auto& builder=types.at(unit.key);
        if (!supportsOrder(builder,Action::Build) || !builder.spatial.allows(point) ||
            !spec->spatial.allows(point)) return Result::Restricted;
        if (jobs.count(worker)) return Result::Busy;
        if (surface.enabled() && !world.contains(point)) return Result::OutsideBounds;
        point=surface.project(point);
        const auto box=footprint(point,spec->halfWidth);
        if (!box.valid() || !world.contains({box.x0,box.y0,point.z}) ||
            !world.contains({box.x1,box.y1,point.z})) return Result::OutsideBounds;
        if (!surface.buildable(box)) return Result::Blocked;
        const auto count=std::max(navigation.barriers().size(),airNavigation.barriers().size());
        if (count+jobs.size()>=(lanes.enabled()?31u:32u)) return Result::Blocked;
        const auto exclusion=navigation.expanded(box);
        for (auto b:terrain) if (overlaps(exclusion,b)) return Result::Occupied;
        for (const auto& pair:entities) {
            const auto& other=pair.second;
            const auto& type=types.at(other.key);
            const double radius=type.spatial.stationary ? (type.halfWidth ? type.halfWidth : 120.) : 0.;
            if (overlaps(exclusion,footprint(other.transform.position,radius))) return Result::Occupied;
        }
        if (!ledger.affordable(player,key)) return Result::Unaffordable;
        // Choose the shortest reachable side before the footprint becomes solid.
        const auto start=unit.transform.position;
        const double d=spec->halfWidth+std::max(buildingClearance,150.)+1;
        double best=std::numeric_limits<double>::infinity();
        for (Vector3 side:std::initializer_list<Vector3>{{point.x-d,point.y,point.z},{point.x+d,point.y,point.z},
                {point.x,point.y-d,point.z},{point.x,point.y+d,point.z}}) {
            side=surface.project(side);
            if (!world.contains(side) || !navigation.clear(side,point)) continue;
            auto path=navigation.plan(start,side);
            if (path.empty()) continue;
            double length=0;
            auto previous=start;
            for (const auto& step:path) {
                length+=pathLength(previous,step.position);
                previous=step.position;
            }
            if (length<best) { best=length; route=std::move(path); }
        }
        return route.empty() ? Result::Blocked : Result::Started;
    }

    void abandon(Id worker) {
        const Id site=jobs.at(worker);
        ledger.settleJob(JobKind::Construction,site,true);
        events.push_back({tick,Result::Cancelled,site,entities.at(site).owner});
        jobs.erase(worker);
        routes.erase(worker);
        recordMotion(SpatialChange::Remove,site,entities.at(site));
        entities.erase(site);
    }

    void rebuildNavigation() {
        auto blocks=terrain;
        for (const auto& pair:entities) {
            const auto& e=pair.second;
            if (e.site.complete()) blocks.push_back(footprint(e.transform.position,types.at(e.key).halfWidth));
        }
        navigation.setup(world,blocks,buildingClearance);
        if (lanes.enabled()) {
            auto sky=airTerrain;
            sky.insert(sky.end(),blocks.begin()+terrain.size(),blocks.end());
            airNavigation.setup(world,sky,buildingClearance);
        }
        // Keep user destinations, replacing only routes cut by a new footprint.
        for (auto it=routes.begin();it!=routes.end();) {
            const Id id=it->first;
            auto& path=(it++)->second;
            const auto& unit=entities.at(id);
            auto previous=unit.transform.position;
            bool clear=true;
            for (const auto& step:path) {
                if (!planner(unit.key).clear(previous,step.position)) { clear=false; break; }
                previous=step.position;
            }
            if (clear) continue;
            previous=unit.transform.position;
            Route replacement;
            for (const auto& step:path) if (step.destination) {
                auto leg=planner(unit.key).plan(previous,step.position);
                if (leg.empty() || replacement.size()+leg.size()>256) { replacement.clear(); break; }
                replacement.insert(replacement.end(),leg.begin(),leg.end());
                previous=step.position;
            }
            if (!replacement.empty()) path=std::move(replacement);
            else {
                if (jobs.count(id)) abandon(id);
                cancel(id);
                events.push_back({tick,Result::Blocked,id,unit.owner});
            }
        }
    }

    void buildTick() {
        bool changed=false;
        for (auto it=jobs.begin();it!=jobs.end();) {
            const auto worker=it->first, id=it->second;
            ++it;
            if (routes.count(worker)) continue;
            auto& site=entities.at(id);
            auto& work=site.site;
            const auto rate=stats(entities.at(worker)).attributes.buildRate;
            if (work.done<work.required) {
                work.done+=std::min(rate,work.required-work.done);
                events.push_back({tick,Result::Progress,id,site.owner});
            }
            if (work.done!=work.required) continue;
            const auto area=navigation.expanded(footprint(site.transform.position,types.at(site.key).halfWidth));
            bool occupied=false;
            for (const auto& pair:entities) {
                const auto p=pair.second.transform.position;
                if (pair.first!=id && area.intersects(p,p)) { occupied=true; break; }
            }
            if (occupied) continue; // Allow passing units to leave before closing the route.
            ledger.settleJob(JobKind::Construction,id,false);
            work.builder=0;
            site.age=0;
            activate(site);
            jobs.erase(worker);
            changed=true;
            events.push_back({tick,Result::Completed,id,site.owner,0,site.key,1});
        }
        if (changed) rebuildNavigation();
    }
    std::set<Id> producing;
    Id nextOrder=1;

    Vector3 exitPoint(const Entity& factory) const {
        auto point=factory.transform.position;
        if (lanes.enabled()) point.z=flightLevel(factory.production.product);
        point.x+=types.at(factory.key).halfWidth+std::max(160.,buildingClearance)+40.;
        return surface.project(point);
    }
    void activate(Entity& factory) {
        const auto& type=types.at(factory.key);
        if (!type.supports(Capability::Produce)) return;
        factory.production.product=type.attributes.productKey;
        factory.production.required=type.productionTicks;
    }
    void releaseOrders(Id id,const Entity& factory) {
        for (Id order:factory.production.orders) {
            ledger.settleJob(JobKind::Production,order,true);
            events.push_back({tick,Result::ProductionCancelled,id,factory.owner});
        }
        producing.erase(id);
    }
    Result productionCommand(const Command& c,Entity& factory) {
        auto& q=factory.production;
        if (!q.product || !supportsOrder(types.at(factory.key),c.action)) return Result::Restricted;
        if (const auto* access=accessFor(factory.owner); access && c.action==Action::Produce &&
            (!access->products.count(q.product) || access->research.locked(q.product))) return Result::Restricted;
        if (c.action==Action::CancelProduction) {
            auto item=std::find(q.orders.begin(),q.orders.end(),c.source);
            if (item==q.orders.end()) return Result::UnknownOrder;
            if (!ledger.settleJob(JobKind::Production,*item,true)) return Result::Invalid;
            if (item==q.orders.begin()) { q.done=0; q.blocked=false; }
            q.orders.erase(item);
            if (q.orders.empty()) producing.erase(c.target);
            return Result::ProductionCancelled;
        }
        if (c.action==Action::ClearRally) {
            q.hasRally=false;
            q.rally={};
            return Result::RallyCleared;
        }
        const auto& policy=types.at(q.product).spatial;
        const auto exit=exitPoint(factory);
        if (!world.contains(exit)) return Result::OutsideBounds;
        if (!policy.allows(exit)) return Result::Restricted;
        if (c.action==Action::Rally) {
            auto goal=c.transform.position;
            if (!goal.valid()) return Result::Invalid;
            if (!world.contains(goal)) return Result::OutsideBounds;
            goal=surface.project(goal);
            if (lanes.enabled()) goal.z=flightLevel(q.product);
            if (!policy.allows(goal)) return Result::Restricted;
            if (planner(q.product).plan(exit,goal).empty()) return Result::Blocked;
            q.hasRally=true;
            q.rally=goal;
            return Result::RallySet;
        }
        const auto gate=conditions.production.find(q.product);
        if (gate!=conditions.production.end() && !meets(c.issuer,gate->second)) {
            playerNotices.push_back({c.issuer,"Production requires "+gate->second});
            return Result::Restricted;
        }
        if (q.orders.size()>=Production::capacity) return Result::QueueFull;
        if (!nextOrder || !ledger.price(q.product)) return Result::Invalid;
        if (!ledger.reserveJob(JobKind::Production,nextOrder,factory.owner,q.product)) return Result::Unaffordable;
        q.orders.push_back(nextOrder++);
        producing.insert(c.target);
        return Result::Training;
    }
    bool canDeploy(const Entity& factory,Vector3 point,Route& path) const {
        if (!next || !planner(factory.production.product).clear(point,point)) return false;
        const auto area=footprint(point,std::max(150.,buildingClearance));
        for (const auto& pair:entities) {
            const auto& other=pair.second;
            const auto& type=types.at(other.key);
            const double radius=type.spatial.stationary ? (type.halfWidth ? type.halfWidth : 120.) : 0.;
            if (&other!=&factory && overlaps(area,footprint(other.transform.position,radius))) return false;
        }
        if (!factory.production.hasRally) return true;
        path=planner(factory.production.product).plan(point,factory.production.rally);
        return !path.empty();
    }
    void productionTick() {
        // Resolve contested exits in factory ID order, at most one unit per factory.
        for (auto it=producing.begin();it!=producing.end();) {
            const Id id=*it++;
            auto& factory=entities.at(id);
            auto& q=factory.production;
            if (q.done<q.required) {
                ++q.done;
                events.push_back({tick,Result::TrainingProgress,id,factory.owner});
            }
            if (q.done<q.required) continue;
            const auto point=exitPoint(factory);
            Route path;
            if (!canDeploy(factory,point,path)) {
                if (!q.blocked) events.push_back({tick,Result::ExitBlocked,id,factory.owner});
                q.blocked=true;
                continue;
            }
            if (!ledger.settleJob(JobKind::Production,q.orders.front(),false)) continue;
            const Id unit=next++;
            insertEntity(unit,Entity{factory.owner,q.product,0,catalog.at(q.product),{point,{}}});
            if (!path.empty()) routes.emplace(unit,std::move(path));
            q.orders.erase(q.orders.begin());
            q.blocked=false;
            q.done=0;
            if (q.orders.empty()) producing.erase(id);
            events.push_back({tick,Result::Created,unit,factory.owner});
            events.push_back({tick,Result::Produced,id,factory.owner,0,q.product,1});
        }
    }
    Outcome outcomeState;
    int expectedPlayers=0;
    bool startRequested=false;

    bool validObjective(int key) const {
        const auto* type=definition(key);
        return key==0 || (type && type->spatial.stationary && !type->depositKey);
    }

    void resolveOutcome() {
        auto& state=outcomeState;
        if (state.missionControlled) return;
        if (!state.started && !startRequested && !expectedPlayers) return;
        // Decide from one final tick state before removing any defeated assets.
        std::set<int> owners,survivors;
        for (const auto& pair:entities) {
            const auto& unit=pair.second;
            if (unit.harvest.depositKey) continue;
            owners.insert(unit.owner);
            if (!unit.site.builder && (!state.objective || unit.key==state.objective))
                survivors.insert(unit.owner);
        }
        if (!state.started) {
            if (owners!=survivors || survivors.size()<2 ||
                (expectedPlayers && survivors.size()!=static_cast<size_t>(expectedPlayers))) {
                if (startRequested) events.push_back({tick,Result::MatchNotReady,0,-1});
                startRequested=false;
                return;
            }
            state.started=tick;
            state.players=survivors;
            startRequested=false;
            events.push_back({tick,Result::MatchStarted,0,-1});
            return;
        }
        // HQ loss on the ratification tick takes priority over a treaty.
        if (diplomacyState.agreement()==static_cast<int>(Relation::JointVictory) &&
            survivors.size()==2 && survivors.count(diplomacyState.west) && survivors.count(diplomacyState.east)) {
            state.ended=tick;
            state.winner=diplomacyState.west;
            state.coWinner=diplomacyState.east;
            ledger.finish();
            for (int player:survivors) events.push_back({tick,Result::Victory,0,player});
            return;
        }
        if (!conditions.victory.empty() && survivors.size()>1) {
            std::set<int> qualified;
            for (int player:survivors)
                if (meets(player,conditions.victory)) qualified.insert(player);
            if (!qualified.empty()) {
                state.rule=conditions.victory;
                state.ended=tick;
                state.winner=qualified.size()==1 ? *qualified.begin() : -1;
                ledger.finish();
                events.push_back({tick,state.winner<0 ? Result::Draw : Result::Victory,0,state.winner});
                return;
            }
        }
        if (state.players.size()-state.defeated.size()==survivors.size()) return;
        for (int player:state.players) {
            if (survivors.count(player) || !state.defeated.insert(player).second) continue;
            events.push_back({tick,Result::Defeated,0,player});
            std::vector<Id> lost;
            for (const auto& pair:entities)
                if (pair.second.owner==player && !pair.second.harvest.depositKey) lost.push_back(pair.first);
            for (Id id:lost)
                if (entities.count(id)) apply(Command{Action::Destroy,player,0,id});
        }
        // Losing a headquarters can indirectly remove another unit's target.
        const std::vector<Id> pursuing(attackers.begin(),attackers.end());
        for (Id id:pursuing)
            if (!entities.count(entities.at(id).attackTarget)) cancel(id);
        if (survivors.size()>1) return;
        state.ended=tick;
        state.winner=survivors.empty() ? -1 : *survivors.begin();
        ledger.finish();
        events.push_back({tick,state.winner<0 ? Result::Draw : Result::Victory,0,state.winner});
    }

    int aiSeat=-1;
    AIProfile aiProfile;
    bool catalogAI=false;
    AIPlanner aiPlanner;
    AIStats aiStats;
    AIObservation observeAI() const {
        AIObservation result;
        const auto* view=sight(aiSeat);
        if (!view) return result;
        for (Id id:view->live) {
            const auto& e=entities.at(id);
            if (e.harvest.depositKey) continue;
            if (e.owner==aiSeat) {
                const auto& spec=types.at(e.key);
                if ((catalogAI || e.key==5) && !spec.spatial.stationary && spec.supports(Capability::Attack) &&
                    !casts.count(id) && !jobs.count(id) && !gathering.count(id))
                    result.units.push_back({id,e.transform.position,routes.count(id)!=0,e.attackTarget!=0});
            } else if (diplomacyState.between(aiSeat,e.owner)==Relation::Hostile)
                result.contacts.push_back({id,e.transform.position,e.key==outcomeState.objective});
        }
        return result;
    }
    // Read only our own economy and the live sight frame. Reserve at most one
    // purchase per decision so pending orders cannot double-spend a balance.
    void planBase(int& budget,size_t soldiers) {
        const auto& tech=*research(aiSeat);
        const auto& funds=ledger.find(aiSeat)->available;
        Id factory=0,depot=0;
        bool building=false,expanded=false;
        std::vector<Id> workers,nodes;
        std::set<int> assigned;
        for (Id id:sight(aiSeat)->live) {
            const auto& e=entities.at(id);
            if (e.harvest.depositKey) {
                if (e.harvest.remaining && ledger.space(aiSeat,e.harvest.depositKey)) nodes.push_back(id);
                continue;
            }
            if (e.owner!=aiSeat) continue;
            if (e.key==4) {
                building=true;
                if (e.site.complete() && !factory) factory=id;
                soldiers+=e.production.orders.size();
            } else if (e.key==11) expanded=true;
            else if (e.harvest.storage) depot=id;
            else if (e.key==3 && !jobs.count(id) && !casts.count(id)) {
                workers.push_back(id);
                if (gathering.count(id) &&
                    sight(aiSeat)->live.count(e.harvest.source))
                    assigned.insert(entities.at(e.harvest.source).harvest.depositKey);
            }
        }
        auto issue=[&](Command order) {
            --budget;
            if (!submit(order)) ++aiStats.rejected;
        };
        bool purchased=false;
        if (tech.active.empty()) for (const auto& name:aiProfile.research) {
            const auto key=missionKey(name);
            if (tech.completed.count(key)) continue;
            const auto& cost=tech.tree.at(key).costs;
            if (std::all_of(cost.begin(),cost.end(),[&](const auto& item){
                    return funds.at(item.first)>=item.second;
                })) {
                --budget;
                purchased=requestResearch(aiSeat,name);
                if (!purchased) ++aiStats.rejected;
            }
            break;
        }
        if (budget && !purchased && factory && !tech.locked(5) && ledger.affordable(aiSeat,5) &&
            soldiers<static_cast<size_t>(aiProfile.wave) && entities.at(factory).production.orders.empty()) {
            issue({Action::Produce,aiSeat,0,factory});
            purchased=true;
        }
        // A busy miner can be reassigned when a builder is lost. Prefer idle workers.
        if (budget && !purchased && (!building || !expanded)) {
            const int key=building ? 11 : 4;
            const auto point=building ? aiProfile.outpost : aiProfile.factory;
            if (ledger.affordable(aiSeat,key) && !workers.empty()) {
                const auto idle=std::find_if(workers.begin(),workers.end(),[&](Id id){
                    return !gathering.count(id) && !routes.count(id);
                });
                const Id builder=idle==workers.end() ? workers.front() : *idle;
                issue({Action::Build,aiSeat,key,builder,{point,{}}});
                workers.erase(std::find(workers.begin(),workers.end(),builder));
            }
        }
        for (Id id:workers) {
            if (!budget) break;
            if (gathering.count(id) || routes.count(id)) continue;
            const auto& worker=entities.at(id);
            if (worker.harvest.cargo) {
                if (depot && ledger.space(aiSeat,worker.harvest.cargoKey))
                    issue({Action::Deliver,aiSeat,0,id,{},false,0,depot});
                continue;
            }
            Id best=0;
            double distance=0;
            bool covered=false;
            for (Id node:nodes) {
                const auto& e=entities.at(node);
                const bool taken=assigned.count(e.harvest.depositKey)!=0;
                const double d=pathLength(worker.transform.position,e.transform.position);
                if (!best || (covered && !taken) || (covered==taken && d<distance)) {
                    best=node;
                    distance=d;
                    covered=taken;
                }
            }
            if (best && depot) {
                issue({Action::Gather,aiSeat,0,id,{},false,0,best});
                assigned.insert(entities.at(best).harvest.depositKey);
            }
        }
    }
    // Catalog planners consume only live contacts and their own accounts. Keep
    // orders disjoint when a single type can harvest, build and fight.
    void planCatalog(AIObservation view) {
        const auto& live=sight(aiSeat)->live;
        const auto& funds=ledger.find(aiSeat)->available;
        const auto* tech=research(aiSeat);
        const auto* access=accessFor(aiSeat);
        int budget=aiProfile.budget;
        std::set<Id> working;
        std::set<int> covered,needed;
        std::vector<Id> workers,nodes,stores,plants;
        size_t force=0;
        for (Id id:live) {
            const auto& e=entities.at(id);
            const auto& spec=types.at(e.key);
            if (e.harvest.depositKey) {
                if (e.harvest.remaining && ledger.space(aiSeat,e.harvest.depositKey)) nodes.push_back(id);
                continue;
            }
            if (e.owner!=aiSeat || e.site.builder) continue;
            if (e.harvest.storage) stores.push_back(id);
            if (supportsOrder(spec,Action::Produce)) {
                plants.push_back(id);
                force+=e.production.orders.size();
            }
            if (gathering.count(id)) {
                if (live.count(e.harvest.source)) covered.insert(entities.at(e.harvest.source).harvest.depositKey);
                continue;
            }
            if (jobs.count(id) || casts.count(id)) continue;
            if (supportsOrder(spec,Action::Attack) && !spec.spatial.stationary) ++force;
            if (!routes.count(id) && !e.attackTarget && !spec.spatial.stationary &&
                (supportsOrder(spec,Action::Gather) || supportsOrder(spec,Action::Build))) workers.push_back(id);
        }
        auto issue=[&](Command order) {
            working.insert(order.target);
            --budget;
            if (!submit(order)) ++aiStats.rejected;
        };
        auto affordable=[&](const Amounts& cost) {
            bool ok=true;
            for (const auto& item:cost) if (funds.at(item.first)<item.second) {
                needed.insert(item.first);
                ok=false;
            }
            return ok;
        };
        if (aiProfile.strategic()) {
            bool purchased=false;
            if (tech && tech->active.empty()) for (const auto& name:aiProfile.research) {
                const auto key=missionKey(name);
                if (tech->completed.count(key)) continue;
                const auto& study=tech->tree.at(key);
                if (affordable(study.costs) && tech->eligible(study) && studyAllowed(aiSeat,key)) {
                    --budget;
                    purchased=requestResearch(aiSeat,key);
                    if (!purchased) ++aiStats.rejected;
                }
                break;
            }
            if (!purchased && force<static_cast<size_t>(aiProfile.wave)) for (Id id:plants) {
                const auto& plant=entities.at(id);
                const int key=plant.production.product;
                const auto* cost=ledger.price(key);
                const auto gate=conditions.production.find(key);
                if (!cost || !plant.production.orders.empty() || !affordable(*cost) ||
                    (access && (!access->products.count(key) || tech->locked(key))) ||
                    (gate!=conditions.production.end() && !meets(aiSeat,gate->second)) ||
                    !world.contains(exitPoint(plant)) || !types.at(key).spatial.allows(exitPoint(plant))) continue;
                issue({Action::Produce,aiSeat,0,id});
                purchased=true;
                break;
            }
            if (!purchased && plants.empty()) {
                for (const auto& row:types) {
                    const auto* cost=ledger.price(row.first);
                    if (!row.second.buildWork || !supportsOrder(row.second,Action::Produce) ||
                        !cost || !affordable(*cost)) continue;
                    for (Id id:workers) {
                        if (preview(aiSeat,id,row.first,aiProfile.factory)!=Result::Started) continue;
                        issue({Action::Build,aiSeat,row.first,id,{aiProfile.factory,{}}});
                        purchased=true;
                        break;
                    }
                    if (purchased) break;
                }
            }
            for (Id id:workers) {
                if (budget<=1 || stores.empty()) break;
                const auto& worker=entities.at(id);
                const auto& spec=types.at(worker.key);
                if (working.count(id) || !supportsOrder(spec,Action::Gather)) continue;
                const bool loaded=worker.harvest.cargo>0;
                if (loaded && !ledger.space(aiSeat,worker.harvest.cargoKey)) continue;
                Id best=0;
                double distance=0;
                bool urgent=false;
                for (Id target:loaded ? stores : nodes) {
                    const auto& e=entities.at(target);
                    const int key=e.harvest.depositKey;
                    if (!loaded && covered.count(key)) continue;
                    const bool priority=needed.count(key)!=0;
                    const double d=pathLength(worker.transform.position,e.transform.position);
                    if (best && (priority!=urgent ? !priority : d>=distance)) continue;
                    if (!spec.spatial.allows(e.transform.position) || approach(worker,e).empty()) continue;
                    best=target;
                    distance=d;
                    urgent=priority;
                }
                if (!best) continue;
                issue({loaded ? Action::Deliver : Action::Gather,aiSeat,0,id,{},false,0,best});
                if (!loaded) covered.insert(entities.at(best).harvest.depositKey);
            }
        }
        auto& units=view.units;
        units.erase(std::remove_if(units.begin(),units.end(),[&](const AIUnit& u){return working.count(u.id);}),units.end());
        auto orders=aiProfile;
        orders.budget=budget;
        if (orders.strategic()) {
            if (units.empty()) aiStats.attacking=false;
            if (units.size()>=static_cast<size_t>(orders.wave)) aiStats.attacking=true;
            if (!aiStats.attacking) orders.posts.front()=orders.rally;
        }
        for (const auto& intent:aiPlanner.decide(orders,view)) {
            const auto& unit=entities.at(intent.unit);
            if (intent.target) {
                Route path;
                if (!approachEnemy(unit,entities.at(intent.target),path)) continue;
            } else if (!types.at(unit.key).spatial.allows(intent.destination) ||
                       planner(unit.key).plan(unit.transform.position,intent.destination).empty()) continue;
            issue({intent.target ? Action::Attack : Action::Move,aiSeat,0,intent.unit,
                {intent.destination,{}},false,0,intent.target});
        }
    }
    void planAI() {
        if (aiSeat<0 || (catalogAI && tick==outcomeState.started) || !outcomeState.started || !canPlay(aiSeat) ||
            (tick-outcomeState.started)%aiProfile.interval) return;
        ++aiStats.decisions;
        aiStats.lastTick=tick;
        if (catalogAI) return planCatalog(observeAI());
        const auto view=observeAI();
        auto orders=aiProfile;
        if (aiProfile.strategic()) {
            if (view.units.empty()) aiStats.attacking=false;
            if (view.units.size()>=static_cast<size_t>(aiProfile.wave)) aiStats.attacking=true;
            if (!aiStats.attacking) orders.posts.front()=aiProfile.rally;
            // Always leave a tactical slot even under economic pressure.
            int remaining=orders.budget-1;
            planBase(remaining,view.units.size());
            orders.budget=remaining+1;
        }
        for (const auto& intent:aiPlanner.decide(orders,view)) {
            Command order{intent.target ? Action::Attack : Action::Move,aiSeat,0,intent.unit};
            order.source=intent.target;
            order.transform.position=intent.destination;
            if (!submit(order)) ++aiStats.rejected;
        }
    }
    void runTick() {
        ++tick;
        motion.clear();
        ledger.settle();
        for (auto it=entities.begin();it!=entities.end();) {
            auto& e=it->second;
            ++e.age;
            if (e.lifetime && e.age>=static_cast<Id>(e.lifetime)) {
                events.push_back({tick,Result::Expired,it->first,e.owner});
                if (jobs.count(it->first)) abandon(it->first);
                cancel(it->first);
                releaseOrders(it->first,e);
                recordMotion(SpatialChange::Remove,it->first,e);
                affected.erase(it->first);
                cooldowns.erase(it->first);
                it=entities.erase(it);
            } else ++it;
        }
        if (activeSystems.abilities) statusTick();
        for (const auto& entry:pending) std::visit([this](const auto& c){ apply(c); },entry.payload);
        applied=sequence;
        pending.clear();
        extraMembers=0;
        buildTick();
        productionTick();
        harvestTick();
        if (activeSystems.combat) combatTick();
        advanceRoutes();
        if (activeSystems.abilities) abilityTick();
        resolveOutcome();
        // Resolve destruction and agreed victories before the last hill point.
        if (modeRules.kind==VictoryMode::Hill) territoryTick();
        if (outcomeState.ended) {
            while (!casts.empty()) interrupt(casts.begin()->first);
            clearStatuses();
        }
        researchTick();
        if (modeRules.kind!=VictoryMode::Hill) territoryTick();
        for (auto& pair:views)
            if (pair.second.update(entities,Sensors(*this,pair.first),tick,sightRules.memory))
                sightRevision=tick;
        // Decide from the completed visibility frame. Normal orders execute
        // on the following tick with fresh ownership, sight and route checks.
        if (activeSystems.ai) planAI();
    }
    void apply(HealthChange change) {
        const auto found=entities.find(change.target);
        if (found==entities.end()) {
            events.push_back({tick,Result::Missing,change.target,-1});
            return;
        }
        auto& e=found->second;
        auto report=[&](Result result){ events.push_back({tick,result,change.target,e.owner}); };
        if (change.healing) {
            const int restored=std::min(change.amount,e.maxHealth-e.health);
            e.health+=restored;
            return report(restored ? Result::Healed : Result::FullHealth);
        }
        const int reduction=protectionPercent(e.statuses);
        if (reduction==100) return;
        change.amount-=static_cast<int>(static_cast<std::int64_t>(change.amount)*reduction/100);
        if (change.amount<e.health) {
            e.health-=change.amount;
            report(Result::Damaged);
            return afterDamage(change.target,e);
        }
        // Killed is informational. Removed or Cancelled performs cleanup once.
        report(Result::Killed);
        apply(Command{Action::Destroy,e.owner,0,change.target});
    }
    bool enqueueHealth(HealthChange change) {
        if (!change.healing && !activeSystems.combat) return false;
        if (!ready || waitingForRoster || outcomeState.ended || !change.target || change.amount<=0 || queued()>=commandLimit) return false;
        return enqueue(change);
    }
    void apply(const FormationOrder& order) {
        auto reject=[&](Result reason,Id id) {
            events.push_back({tick,reason,id,order.player,order.request});
        };
        std::vector<Vector3> starts;
        for (Id id:order.members) {
            auto it=entities.find(id);
            if (it==entities.end()) return reject(Result::Missing,id);
            const auto& e=it->second;
            if (e.owner!=order.player) return reject(Result::Forbidden,id);
            if (types.at(e.key).spatial.stationary) return reject(Result::Restricted,id);
            if (jobs.count(id)) return reject(Result::Busy,id);
            const bool append=order.append && !e.attackTarget && routes.count(id);
            starts.push_back(append ? routes.at(id).back().position : e.transform.position);
        }
        auto slots=formationSlots(starts,order.goal,order.shape,formation.spacing);
        std::vector<Route> legs;
        for (size_t i=0;i<slots.size();++i) {
            const Id id=order.members[i];
            const auto& e=entities.at(id);
            if (!world.contains(slots[i])) return reject(Result::OutsideBounds,id);
            auto leg=planner(e.key).plan(starts[i],slots[i]);
            if (leg.empty()) return reject(Result::Blocked,id);
            if (order.append && !e.attackTarget && routes.count(id) && routes.at(id).size()+leg.size()>256)
                return reject(Result::RouteFull,id);
            legs.push_back(std::move(leg));
        }
        // Commit only after every slot is reachable. Each member follows its own
        // obstacle path through narrow gaps and keeps its final slot.
        for (size_t i=0;i<legs.size();++i) {
            const Id id=order.members[i];
            auto& e=entities.at(id);
            const bool append=order.append && !e.attackTarget && routes.count(id);
            if (append) {
                auto& path=routes.at(id);
                path.insert(path.end(),legs[i].begin(),legs[i].end());
                gathering.erase(id);
                e.harvest.source=e.harvest.destination=0;
                interrupt(id);
            } else {
                cancel(id);
                routes.emplace(id,std::move(legs[i]));
            }
            events.push_back({tick,append ? Result::Queued : Result::Moving,id,order.player,order.request});
        }
        playerNotices.push_back({order.player,std::string("Formation ")+shapeName(order.shape)+
            " slots="+std::to_string(slots.size())+" spacing="+std::to_string(formation.spacing)});
    }
    void apply(Command c) {
        auto report=[&](Result r, Id id){
            if (r==Result::Moving || r==Result::Queued || r==Result::Gathering || r==Result::Delivering)
                interrupt(id);
            if (aiSeat>=0 && c.issuer==aiSeat && (c.action==Action::Attack || c.action==Action::Move ||
                c.action==Action::Build || c.action==Action::Produce || c.action==Action::Gather || c.action==Action::Deliver)) {
                if (r==Result::Moving) ++aiStats.moves;
                else if (r==Result::Attacking) ++aiStats.attacks;
                else if (r==Result::Gathering || r==Result::Delivering) ++aiStats.gathers;
                else if (r==Result::Started) ++aiStats.builds;
                else if (r==Result::Training) ++aiStats.training;
                else ++aiStats.rejected;
            }
            events.push_back({tick,r,id,c.issuer,c.request});
        };
        if (c.issuer<0) return report(Result::Invalid,c.target);
        if (c.action==Action::Spawn || c.action==Action::SpawnAt) {
            if (c.target || !catalog.count(c.key) || !next) return report(Result::Invalid,c.target);
            if (const auto* access=accessFor(c.issuer); access && !types.at(c.key).depositKey &&
                (!access->entities.count(c.key) || access->research.locked(c.key))) return report(Result::Restricted,0);
            const auto& policy=types.at(c.key).spatial;
            Transform pose=c.action==Action::Spawn ? Transform{policy.spawn,{}} : c.transform;
            if (!pose.position.valid() || !pose.rotation.normalize()) return report(Result::Invalid,0);
            if (!world.contains(pose.position)) return report(Result::OutsideBounds,0);
            if (surface.enabled()) {
                pose.position=surface.project(pose.position);
                if (!navigation.clear(pose.position,pose.position)) return report(Result::Blocked,0);
                const double radius=types.at(c.key).halfWidth;
                if (radius>0 && !surface.buildable(footprint(pose.position,radius))) return report(Result::Blocked,0);
            }
            if (lanes.enabled() && !policy.stationary) {
                pose.position.z=flightLevel(c.key);
                if (!planner(c.key).clear(pose.position,pose.position)) return report(Result::Blocked,0);
            }
            if (!policy.allows(pose.position)) return report(Result::Restricted,0);
            if (insideBuilding(pose.position)) return report(Result::Occupied,0);
            const Id id=next++;
            const auto& type=types.at(c.key);
            insertEntity(id,Entity{c.issuer,c.key,0,catalog.at(c.key),pose,0,{type.depositKey,type.stock,0,0,0,0,type.storage}});
            activate(entities.at(id));
            return report(Result::Created,id);
        }
        const auto* rule=orderRule(c.action);
        if (rule && !rule->valid(c)) return report(Result::Invalid,c.target);
        if (c.action==Action::Build) {
            Route path;
            const auto result=placement(c.issuer,c.target,c.key,c.transform.position,path);
            if (result!=Result::Started) return report(result,c.target);
            c.transform.position=surface.project(c.transform.position);
            if (!next || !ledger.reserveJob(JobKind::Construction,next,c.issuer,c.key)) return report(Result::Unaffordable,c.target);
            const Id id=next++;
            cancel(c.target);
            jobs.emplace(c.target,id);
            routes.emplace(c.target,std::move(path));
            insertEntity(id,Entity{c.issuer,c.key,0,0,{c.transform.position,{}},0,{},
                {c.target,0,types.at(c.key).buildWork}});
            return report(Result::Started,id);
        }
        if (!rule && (c.key || !c.target || (c.action!=Action::Destroy &&
            c.action!=Action::Teleport && c.action!=Action::Rotate)))
            return report(Result::Invalid,c.target);
        auto it=entities.find(c.target);
        if (it==entities.end()) return report(Result::Missing,c.target);
        auto& entity=it->second;
        if (entity.owner!=c.issuer) return report(Result::Forbidden,c.target);
        if (rule && rule->channel==OrderChannel::Production) return report(productionCommand(c,entity),c.target);
        if (c.action==Action::CancelBuild) {
            if (!jobs.count(c.target)) return report(Result::NoSite,c.target);
            abandon(c.target);
            return report(Result::Stopped,c.target);
        }
        if (jobs.count(c.target)) {
            if (c.action!=Action::Stop && c.action!=Action::Destroy) return report(Result::Busy,c.target);
            abandon(c.target);
        }
        if (entity.site.builder && c.action==Action::Destroy) {
            abandon(entity.site.builder);
            return;
        }
        if (c.action==Action::Attack) return report(attack(c,entity),c.target);
        if (c.action==Action::Stop && attackers.count(c.target)) {
            cancel(c.target);
            return report(Result::Stopped,c.target);
        }
        const auto& policy=types.at(entity.key).spatial;
        if (c.action!=Action::Destroy && !types.at(entity.key).supports(Capability::Move)) return report(Result::Restricted,c.target);
        if (c.action==Action::Gather || c.action==Action::Deliver) {
            const auto& type=types.at(entity.key);
            if (!supportsOrder(type,c.action)) return report(Result::Restricted,c.target);
            const auto node=entities.find(c.source);
            if (node==entities.end() || !targetVisible(c.issuer,node->second)) return report(Result::Missing,c.target);
            const auto& stock=node->second.harvest;
            auto& load=entity.harvest;
            if (c.action==Action::Deliver) {
                if (!stock.storage) return report(Result::Invalid,c.target);
                if (node->second.owner!=c.issuer) return report(Result::Forbidden,c.target);
                if (!load.cargo) return report(Result::EmptyCargo,c.target);
                if (!ledger.space(c.issuer,load.cargoKey)) return report(Result::StorageFull,c.target);
                if (!policy.allows(node->second.transform.position)) return report(Result::Restricted,c.target);
                auto path=approach(entity,node->second);
                if (path.empty()) return report(Result::Blocked,c.target);
                routes[c.target]=std::move(path);
                clearAttack(c.target);
                gathering.insert(c.target);
                load.source=0;
                load.destination=c.source;
                return report(Result::Delivering,c.target);
            }
            if (!stock.depositKey) return report(Result::Invalid,c.target);
            if (!stock.remaining) return report(Result::Depleted,c.target);
            if (load.cargo>=type.attributes.cargoCapacity) return report(Result::CargoFull,c.target);
            if (load.cargo && load.cargoKey!=stock.depositKey) return report(Result::WrongResource,c.target);
            const auto goal=node->second.transform.position;
            if (!policy.allows(goal)) return report(Result::Restricted,c.target);
            auto path=approach(entity,node->second);
            if (path.empty()) return report(Result::Blocked,c.target);
            routes[c.target]=std::move(path);
            clearAttack(c.target);
            gathering.insert(c.target);
            load.destination=0;
            load.source=c.source;
            return report(Result::Gathering,c.target);
        }
        if (c.action==Action::Stop) {
            cancel(c.target);
            return report(Result::Stopped,c.target);
        }
        if (c.action==Action::Move || c.action==Action::AppendMove) {
            const auto current=routes.find(c.target);
            const bool append=c.action==Action::AppendMove && !entity.attackTarget && current!=routes.end();
            const Vector3 start=append ? current->second.back().position : entity.transform.position;
            auto goal=c.transform.position;
            if (c.keepAltitude) goal.z=start.z;
            if (!goal.valid()) return report(Result::Invalid,c.target);
            if (!world.contains(goal)) return report(Result::OutsideBounds,c.target);
            goal=surface.project(goal);
            if (lanes.enabled()) goal.z=flightLevel(entity.key);
            if (!policy.allows(goal)) return report(Result::Restricted,c.target);
            auto path=planner(entity.key).plan(start,goal);
            if (path.empty()) return report(Result::Blocked,c.target);
            if (append) {
                auto& queue=current->second;
                if (queue.size()+path.size()>256) return report(Result::RouteFull,c.target);
                queue.insert(queue.end(),path.begin(),path.end());
            } else { traffic.erase(c.target); routes[c.target]=std::move(path); }
            clearAttack(c.target);
            gathering.erase(c.target);
            entity.harvest.source=entity.harvest.destination=0;
            return report(append ? Result::Queued : Result::Moving,c.target);
        }
        if (c.action==Action::Teleport) {
            auto p=c.transform.position;
            if (!p.valid()) return report(Result::Invalid,c.target);
            if (!world.contains(p)) return report(Result::OutsideBounds,c.target);
            if (surface.enabled()) {
                p=surface.project(p);
                const double radius=types.at(entity.key).halfWidth;
                if (!navigation.clear(p,p) || (radius>0 && !surface.buildable(footprint(p,radius))))
                    return report(Result::Blocked,c.target);
            }
            if (!policy.allows(p)) return report(Result::Restricted,c.target);
            if (lanes.enabled() && !planner(entity.key).clear(p,p)) return report(Result::Blocked,c.target);
            if (insideBuilding(p)) return report(Result::Occupied,c.target);
            cancel(c.target);
            recordMotion(SpatialChange::Teleport,c.target,entity,p);
            entity.transform.position=p;
            entity.discontinuity=tick;
            return report(Result::Teleported,c.target);
        }
        if (c.action==Action::Rotate) {
            if (!c.transform.rotation.normalize()) return report(Result::Invalid,c.target);
            entity.transform.rotation=c.transform.rotation;
            return report(Result::Rotated,c.target);
        }
        cancel(c.target);
        releaseOrders(c.target,entity);
        const bool building=entity.site.complete();
        recordMotion(SpatialChange::Remove,c.target,entity);
        affected.erase(c.target);
        cooldowns.erase(c.target);
        entities.erase(it);
        if (building) rebuildNavigation();
        report(Result::Removed,c.target);
    }
public:
    const SystemPolicy& systems() const { return activeSystems; }
    const AIProfile& computerProfile() const { return aiProfile; }
    const AIStats& computerStats() const { return aiStats; }
    bool usesCatalogAI() const { return catalogAI; }
    bool bindCatalogAI(const AIProfile& profile,const SightRules& vision) {
        if (!ready || tick || !activeSystems.ai || !activeSystems.combat || aiSeat>=0 || catalogAI ||
            !entities.empty() || !pending.empty() || !profile.valid(world) || !vision.valid() || vision.share ||
            (surface.enabled() && (surface.vision!=vision.mobile || surface.vision!=vision.building))) return false;
        for (const auto& name:profile.research) if (!conditions.studies.count(missionKey(name))) return false;
        bool fighter=false;
        for (const auto& row:types) {
            const auto& type=row.second;
            if (type.spatial.stationary || !supportsOrder(type,Action::Attack)) continue;
            auto legal=[&](Vector3 pos){return type.spatial.allows(pos) && clearFor(row.first,pos);};
            if (std::all_of(profile.posts.begin(),profile.posts.end(),legal) &&
                (!profile.strategic() || legal(profile.rally))) fighter=true;
        }
        if (!fighter) return false;
        aiProfile=profile;
        catalogAI=true;
        sightRules=vision;
        return true;
    }
    bool bindAI(const AIProfile& profile,int player) {
        if (catalogAI) return false;
        if (!activeSystems.ai || !ready || aiSeat>=0 || player<0 || !entities.empty() || !pending.empty() ||
            outcomeState.started || outcomeState.missionControlled || !accessFor(player) ||
            !sight(player) || !profile.valid(world) || !accessFor(player)->entities.count(5) ||
            !types.count(5) || !types.at(5).supports(Capability::Attack) || types.at(5).spatial.stationary) return false;
        for (const auto& point:profile.posts)
            if (!types.at(5).spatial.allows(point) || !clearFor(5,point)) return false;
        if (profile.strategic()) {
            const auto& access=*accessFor(player);
            if (!access.entities.count(3) || !access.builds.count(4) || !access.builds.count(11) ||
                !access.products.count(5) || !ledger.find(player) || !clearFor(5,profile.rally) ||
                !clearFor(4,profile.factory) || !clearFor(11,profile.outpost)) return false;
            if (!profile.supportsTree(access.research.tree)) return false;
        }
        aiProfile=profile;
        aiSeat=player;
        return true;
    }
    const FormationRules& formationRules() const { return formation; }
    bool bindFormation(FormationRules rules) {
        if (!ready || formation.enabled() || !rules.valid(lanes) || !entities.empty() ||
            !pending.empty() || outcomeState.started || outcomeState.missionControlled) return false;
        formation=rules;
        return true;
    }
    bool submitFormation(FormationOrder order) {
        const size_t count=order.members.size();
        if (order.shape==Shape::Default) order.shape=formation.shape;
        if (!formation.enabled() || order.shape<Shape::Line || order.shape>Shape::Column ||
            !canPlay(order.player) || order.player<0 || !world.contains(order.goal) ||
            count<2 || count>64 || pending.size()+extraMembers+count>commandLimit) return false;
        Id previous=0;
        for (Id id:order.members) {
            if (id<=previous || !entities.count(id) || entities.at(id).owner!=order.player) return false;
            previous=id;
        }
        if (!enqueue(std::move(order))) return false;
        extraMembers+=count-1;
        return true;
    }
    bool clearFor(int key,Vector3 point) const { return planner(key).clear(point,point); }
    const NavigationRules& navigationRules() const { return lanes; }
    bool bindNavigation(const NavigationRules& rules) {
        if (!ready || surface.enabled() || lanes.enabled() || !rules.valid(world) || !types.count(rules.airType) ||
            types.at(rules.airType).spatial.stationary || !entities.empty() || !pending.empty() ||
            outcomeState.started || outcomeState.missionControlled) return false;
        auto ground=terrain,sky=terrain;
        ground.insert(ground.end(),rules.ground.begin(),rules.ground.end());
        sky.insert(sky.end(),rules.air.begin(),rules.air.end());
        Navigation floorGraph,skyGraph;
        if (std::max(ground.size(),sky.size())>31 || !floorGraph.setup(world,ground,buildingClearance) ||
            !skyGraph.setup(world,sky,buildingClearance)) return false;
        for (const auto& pair:types) {
            const auto& policy=pair.second.spatial;
            if (!policy.stationary && !policy.allows({0,0,pair.first==rules.airType ? double(rules.altitude) : 0.}))
                return false;
        }
        lanes=rules;
        for (auto& pair:types) {
            auto& policy=pair.second.spatial;
            if (policy.stationary) continue;
            policy.restrictZ=true;
            policy.spawn.z=policy.lowZ=policy.highZ=flightLevel(pair.first);
        }
        navigation=std::move(floorGraph);
        airNavigation=std::move(skyGraph);
        terrain=std::move(ground);
        airTerrain=std::move(sky);
        mapObstacles=terrain.size();
        return true;
    }
    bool bindTerritories(const std::vector<TerritorySpec>& specs,int west,int east) {
        if (!ready || !zones.empty() || outcomeState.started || outcomeState.missionControlled ||
            west<0 || east<0 || west==east || !accessFor(west) || !accessFor(east) ||
            specs.empty() || !validTerritories(specs,world)) return false;
        for (const auto& spec:specs)
            for (int player:{west,east})
                if (!ledger.find(player) || !ledger.find(player)->available.count(spec.resource)) return false;
        territoryWest=west;
        territoryEast=east;
        for (const auto& spec:specs) zones.push_back({spec});
        return true;
    }
    const auto& territories() const { return zones; }
    Id territoryChanged() const { return territoryRevision; }
    const GroundSurface& ground() const { return surface; }
    bool bindSurface(const GroundSurface& field,int seats) {
        if (!ready || tick || !entities.empty() || !pending.empty() || lanes.enabled() ||
            !views.empty() || seats<1 || seats>64 || !field.valid(world)) return false;
        const auto range=std::minmax_element(field.heights.begin(),field.heights.end());
        for (const auto& item:types) {
            const auto& policy=item.second.spatial;
            if (policy.restrictZ && (*range.first<policy.lowZ || *range.second>policy.highZ)) return false;
        }
        auto blocks=terrain;
        const auto steep=field.exclusions();
        blocks.insert(blocks.end(),steep.begin(),steep.end());
        Navigation graph;
        if (!graph.setup(world,blocks,buildingClearance)) return false;
        terrain=std::move(blocks);
        mapObstacles=terrain.size();
        navigation=std::move(graph);
        surface=field;
        sightRules={field.vision,field.vision,0,false};
        for (int seat=1;seat<=seats;++seat) views.try_emplace(seat);
        return true;
    }
    bool bindSight(const SightRules& rules,int west,int east) {
        if (!ready || !views.empty() || outcomeState.started || outcomeState.missionControlled ||
            west<0 || east<0 || west==east || !rules.valid() ||
            !accessFor(west) || !accessFor(east) || (rules.share &&
            (diplomacyState.west!=west || diplomacyState.east!=east))) return false;
        sightRules=rules;
        views.try_emplace(west);
        views.try_emplace(east);
        return true;
    }
    const auto& sightViews() const { return views; }
    Id sightChanged() const { return sightRevision; }
    const SightView* sight(int player) const {
        const auto it=views.find(player);
        return it==views.end() ? nullptr : &it->second;
    }
    const Diplomacy& diplomacy() const { return diplomacyState; }
    bool bindTeams(const TeamRules& rules,int west,int east,bool practice=false) {
        if (!ready || diplomacyState.enabled() || outcomeState.started || outcomeState.missionControlled ||
            west<0 || east<0 || west==east || !rules.valid() || !accessFor(west) || !accessFor(east)) return false;
        diplomacyState={rules,west,east,rules.initial,rules.initial,practice};
        return true;
    }
    bool requestTreaty(int player,int offer) {
        if (!outcomeState.started || !canPlay(player) || !diplomacyState.accepts(player,offer) ||
            queued()>=commandLimit) return false;
        return enqueue(TreatyOrder{player,offer});
    }
    const GameModeRules& gameMode() const { return modeRules; }
    const HillScore& score() const { return hillScore; }
    bool bindGameMode(const GameModeRules& rules) {
        if (!ready || modeRules.enabled() || !rules.valid() || expectedPlayers!=2 ||
            !outcomeState.objective || outcomeState.started || outcomeState.missionControlled ||
            !entities.empty() || !pending.empty()) return false;
        if (rules.kind==VictoryMode::Hill && std::none_of(zones.begin(),zones.end(),
            [&](const Territory& zone){return rules.scores(zone.spec);})) return false;
        modeRules=rules;
        if (rules.kind==VictoryMode::Elimination) outcomeState.objective=0;
        return true;
    }
    const Outcome& outcome() const { return outcomeState; }
    bool canPlay(int player) const {
        return !waitingForRoster && !outcomeState.ended && (!outcomeState.started ||
            (outcomeState.players.count(player) && !outcomeState.defeated.count(player)));
    }
    bool startMatch(int key) {
        if (!acceptsInput() || expectedPlayers || startRequested || outcomeState.started || !validObjective(key))
            return false;
        outcomeState.objective=key;
        startRequested=true;
        return true;
    }
    const RuleBook& ruleBook() const { return conditions; }
    std::string bindRules(const RuleBook& book) {
        if (!ready || tick || !entities.empty() || !pending.empty() || !factions.empty() || !conditions.empty())
            return "Rules must be bound before play";
        const auto error=book.validate(types,ledger);
        if (error.empty()) conditions=book;
        return error;
    }
    bool openCatalogPlayer(int player,const Amounts& balances={}) {
        if (conditions.studies.empty()) return ledger.open(player,balances);
        FactionAccess access;
        for (const auto& row:types) {
            access.entities.insert(row.first);
            if (row.second.buildWork) access.builds.insert(row.first);
            if (row.second.attributes.productKey) access.products.insert(row.second.attributes.productKey);
        }
        for (const auto& row:conditions.studies) {
            const auto& study=row.second;
            access.research.tree.emplace(row.first,Technology{row.first,{{study.resource,study.cost}},study.ticks});
        }
        return openFaction(player,balances,std::move(access));
    }
    bool meets(int player,const std::string& id) const {
        const auto found=conditions.rules.find(missionKey(id));
        if (found==conditions.rules.end() || player<0) return false;
        return found->second.evaluate([&](const RuleTest& test)->Id {
            switch (test.fact) {
            case MatchFact::Tick: return tick;
            case MatchFact::Available: {
                const auto* wallet=ledger.find(player);
                return wallet ? wallet->available.at(test.key) : 0;
            }
            case MatchFact::Owned: {
                int count=0;
                for (const auto& pair:entities) {
                    const auto& e=pair.second;
                    if (e.owner==player && e.key==test.key && !e.site.builder && ++count>=test.minimum) break;
                }
                return count;
            }
            case MatchFact::Researched: {
                const auto* tree=research(player);
                return tree && tree->completed.count(test.technology);
            }
            }
            return 0;
        });
    }
    bool studyAllowed(int player,const std::string& id) const {
        const auto row=conditions.studies.find(missionKey(id));
        return row==conditions.studies.end() || row->second.rule.empty() || meets(player,row->second.rule);
    }
    bool openFaction(int player,const Amounts& resources,FactionAccess access) {
        if (!acceptsInput() || outcomeState.started || factions.count(player) || !ledger.open(player,resources)) return false;
        factions.emplace(player,std::move(access));
        return true;
    }
    Result preview(int player,Id worker,int key,Vector3 point) const {
        if (!canPlay(player)) return Result::Forbidden;
        Route path;
        return placement(player,worker,key,point,path);
    }
    const Economy& economy() const { return ledger; }
    double clearance() const { return buildingClearance; }
    size_t mapObstacleCount() const { return mapObstacles; }
    Economy& economy() { return ledger; }
    bool configure(int rate,const std::vector<Definition>& defs,Bounds limits={},
                   const std::vector<Barrier>& obstacles={},double clearance=0,
                   int players=0,int objective=0,SystemPolicy policy={}) {
        if (!policy.valid()) return false;
        if (players<0 || players==1 || ready || !limits.valid() || rate<1 || rate>120 || defs.empty()) return false;
        std::map<int,int> proposed;
        std::map<int,Definition> checked;
        for (const auto& d:defs) {
            if (d.invalidAttributes() || !std::isfinite(d.speed) || d.speed<=0 || !d.spatial.valid(limits) || d.key<=0 || d.lifetime<0 || !proposed.emplace(d.key,d.lifetime).second)
                return false;
            checked.emplace(d.key,d);
        }
        for (const auto& d:defs) {
            if (!d.supports(Capability::Produce)) continue;
            const auto product=checked.find(d.attributes.productKey);
            if (product==checked.end() || !product->second.supports(Capability::Move)) return false;
        }
        if (!navigation.setup(limits,obstacles,clearance)) return false;
        terrain=obstacles;
        mapObstacles=terrain.size();
        buildingClearance=clearance;
        types=std::move(checked);
        if (!validObjective(objective)) return false;
        expectedPlayers=players;
        outcomeState.objective=objective;
        world=limits;
        catalog=std::move(proposed);
        hz=rate;
        activeSystems=policy;
        ready=true; return true;
    }
    const auto& barriers() const { return navigation.barriers(); }
    const Route* route(Id id) const {
        const auto it=routes.find(id);
        return it==routes.end() ? nullptr : &it->second;
    }
    const Bounds& bounds() const { return world; }
    std::vector<Id> nearby(Vector3 center,double radius,DistanceMode mode=DistanceMode::XYZ) const {
        std::vector<Id> hits;
        if (!center.valid() || !std::isfinite(radius) || radius<0) return hits;
        for (const auto& pair:entities) {
            const auto p=pair.second.transform.position;
            const double dz=mode==DistanceMode::XY ? 0 : p.z-center.z;
            if (std::hypot(std::hypot(p.x-center.x,p.y-center.y),dz)<=radius)
                hits.push_back(pair.first);
        }
        return hits;
    }
    static constexpr size_t commandLimit=1024;
    bool damage(Id target,int amount) { return enqueueHealth({target,amount,false}); }
    bool heal(Id target,int amount) { return enqueueHealth({target,amount,true}); }
    const Definition* effectiveDefinition(int player,int key) const {
        if (const auto* access=accessFor(player)) {
            auto it=access->effective.find(key);
            if (it!=access->effective.end()) return &it->second;
        }
        return definition(key);
    }
    bool upgradeActive(int player,const std::string& id) const {
        const auto* access=accessFor(player);
        return access && access->activeUpgrades.count(missionKey(id));
    }
    bool requestUpgrade(int player,const std::string& id,bool enable) {
        if (!accessFor(player) || !canPlay(player) || !missionName(id) || queued()>=commandLimit)
            return false;
        return enqueue(UpgradeOrder{player,id,enable});
    }
    const AbilityBook* abilities(int player) const {
        if (!activeSystems.abilities) return nullptr;
        const auto* a=accessFor(player);
        return a ? &a->book : nullptr;
    }
    Id cooldown(Id id,const std::string& key) const {
        const auto unit=cooldowns.find(id);
        if (unit==cooldowns.end()) return 0;
        const auto it=unit->second.find(missionKey(key));
        return it!=unit->second.end() && it->second>tick ? it->second-tick : 0;
    }
    const Cast* casting(Id id) const {
        auto it=casts.find(id);
        return it==casts.end()?nullptr:&it->second;
    }
    bool requestAbility(int player,Id caster,const std::string& name,Id target) {
        const auto* book=abilities(player);
        if (!book || book->empty() || !caster || !canPlay(player) || queued()>=commandLimit ||
            (name.empty() ? target!=0 : !missionName(name) || !target)) return false;
        return enqueue(AbilityOrder{player,caster,target,missionKey(name)});
    }
    const ResearchState* research(int player) const {
        const auto* access=accessFor(player);
        return access ? &access->research : nullptr;
    }
    auto drainNotices() { return std::exchange(playerNotices,std::vector<PlayerNotice>{}); }
    bool requestResearch(int player,const std::string& id,bool cancel=false) {
        const auto* state=research(player);
        if (!state || state->tree.empty() || !canPlay(player) || queued()>=commandLimit ||
            (cancel ? !id.empty() : !missionName(id))) return false;
        return enqueue(ResearchOrder{player,id,cancel});
    }
    bool submit(Command c) {
        if (c.action==Action::Attack && !activeSystems.combat) return false;
        if (!ready || !canPlay(c.issuer) || queued()>=commandLimit) return false;
        return enqueue(c);
    }
    int rate() const { return hz; }
    bool isPaused() const { return paused; }
    Phase phase() const {
        if (stopped) return Phase::Shutdown;
        if (!ready) return Phase::Uninitialized;
        if (saving) return Phase::Saving;
        if (outcomeState.ended) return Phase::Completed;
        if (waitingForRoster) return Phase::WaitingForPlayers;
        return paused ? Phase::Paused : Phase::Running;
    }
    bool setPaused(bool value) {
        if (!ready || saving || stopped || outcomeState.ended) return false;
        paused=value;
        return true;
    }
    bool beginCapture() {
        if (phase()!=Phase::Running && phase()!=Phase::Paused) return false;
        saving=true;
        return true;
    }
    bool endCapture() {
        if (!saving) return false;
        saving=false;
        return true;
    }
    bool shutdown() {
        if (!ready || stopped || saving) return false;
        stopped=true;
        return true;
    }
    Id lastSequence() const { return sequence; }
    Id processedSequence() const { return applied; }
    Id nextEntityId() const { return next; }
    CommandStamp commandStamp(size_t index) const {
        return index<pending.size() ? pending[index].stamp : CommandStamp{};
    }
    bool submitTrade(int player,int type,Id request,bool refund) {
        if (!acceptsInput() || !ledger.submit(player,type,request,refund)) return false;
        ledger.orders.back().stamp={++sequence,tick,tick+1};
        return true;
    }
    Id diagnosticHash() const;
    size_t queued() const { return pending.size()+extraMembers; }
    const Definition* definition(int key) const {
        const auto it=types.find(key);
        return it==types.end() ? nullptr : &it->second;
    }
    const auto& definitions() const { return catalog; }
    bool step() {
        if (phase()!=Phase::Paused || tick==std::numeric_limits<Id>::max()) return false;
        runTick();
        return true;
    }
    void advance(double seconds) { advance(seconds,[]{}); }
    template<class AfterTick>
    void advance(double seconds,AfterTick afterTick) { advance(seconds,afterTick,[]{}); }
    template<class AfterTick,class BeforeTick>
    void advance(double seconds,AfterTick afterTick,BeforeTick beforeTick) {
        if (phase()!=Phase::Running || !(seconds>0) || !std::isfinite(seconds)) return;
        debt+=seconds*hz;
        for (int i=0;i<8 && phase()==Phase::Running && tick!=std::numeric_limits<Id>::max() && debt>=1;++i) {
            debt-=1;
            beforeTick();
            runTick();
            afterTick();
        }
    }
    auto drain() { return std::exchange(events,std::vector<Event>{}); }
    Id time() const { return tick; }
    const auto& state() const { return entities; }
};
}

#include "RTSModelDigest.inl"
