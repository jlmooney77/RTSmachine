#pragma once
#include "RTSMission.h"
#include "RTSCampaign.h"
#include "RTSSharedPlayback.h"
#include "RTSIntelligence.h"
#include <memory>

namespace rts {
// Detached authority state at a tick boundary. Connection and presentation
// objects are intentionally outside the simulation.
struct SimulationState {
    std::string matchId;
    Participants participants;
    Model model;
    MissionRuntime mission;
    CampaignRuntime campaign,pendingCampaign;
    bool campaignWorld=false,checkpointTravel=false,practice=false,reference=false;
    int firstOwner=-1,joinIndex=0,starter=1;
    Intelligence intelligence;
    std::string sharedToken;
    SharedPlayback shared;
    double clock=0;
    std::vector<int> viewers;
};

class SimulationArchive {
    friend class CommandHistory;
public:
    using Bytes=std::vector<std::uint8_t>;
    static_assert(sizeof(size_t)==8 && sizeof(int)==4 && sizeof(Id)==8);
    static constexpr unsigned schema=1,terrainSchema=2;
    // Preserve the original wire layout for all-enabled scenarios.
    static constexpr unsigned policySchema=3,policyTerrainSchema=4;
    static unsigned versionFor(const Model& model) {
        const unsigned base=model.systems().standard() ? schema : policySchema;
        return base+(model.ground().enabled()?1u:0u)+(model.ruleBook().empty()?0u:8u)+(model.usesCatalogAI()?16u:0u)
            +(model.economy().rates().empty()?0u:32u);
    }
    static unsigned versionFor(const SimulationState& state) {
        const bool extended=!state.campaign.definition().resources.empty() ||
            !state.pendingCampaign.definition().resources.empty();
        return versionFor(state.model)+(extended?4u:0u);
    }
    static constexpr size_t maxBytes=32*1024*1024;
private:
    bool keyed=false;
    Bytes buffer;
    const Bytes* input=nullptr;
    size_t pos=0,items=1000000;
    bool ok=true;

    static Id digest(const Bytes& data,size_t size) {
        Id hash=14695981039346656037ull;
        for (size_t i=0;i<size;++i) hash=(hash^data[i])*1099511628211ull;
        return hash;
    }
    template<class... T> void fields(T&... values) { (io(values),...); }
    template<class T> std::enable_if_t<std::is_integral_v<T>> io(T& value) {
        static_assert(sizeof(T)==1 || sizeof(T)==4 || sizeof(T)==8);
        if (!ok) return;
        if (input) {
            if (sizeof(T)>input->size()-pos) { ok=false; return; }
            Id bits=0;
            for (size_t i=0;i<sizeof(T);++i) bits|=Id((*input)[pos++])<<(8*i);
            if constexpr (std::is_same_v<T,bool>) ok=bits<=1;
            value=static_cast<T>(bits);
        } else {
            if (sizeof(T)>maxBytes-buffer.size()) { ok=false; return; }
            for (size_t i=0;i<sizeof(T);++i) buffer.push_back(std::uint8_t(Id(value)>>(8*i)));
        }
    }
    void io(double& value) {
        static_assert(sizeof(double)==8 && std::numeric_limits<double>::is_iec559);
        Id bits=0;
        if (!input) std::memcpy(&bits,&value,8);
        io(bits);
        if (input) std::memcpy(&value,&bits,8);
        if (!std::isfinite(value)) ok=false;
    }
    void io(std::string& value) {
        if (!ok || value.size()>65535) { ok=false; return; }
        auto length=std::uint32_t(value.size());
        io(length);
        if (!ok || length>65535) { ok=false; return; }
        if (input) {
            if (length>input->size()-pos) { ok=false; return; }
            value.assign(reinterpret_cast<const char*>(input->data()+pos),length);
            pos+=length;
        } else if (length<=maxBytes-buffer.size()) buffer.insert(buffer.end(),value.begin(),value.end());
        else ok=false;
    }
    template<class E> void enumeration(E& value,E last) {
        int n=int(value);
        io(n);
        if (n<0 || n>int(last)) ok=false;
        if (ok && input) value=static_cast<E>(n);
    }
    template<class A,class B> void io(std::pair<A,B>& pair) { fields(pair.first,pair.second); }
    template<class T,size_t N> void io(std::array<T,N>& values) { for (auto& item:values) io(item); }
    template<size_t I=0,class V> void select(V& value,unsigned index) {
        if constexpr (I<std::variant_size_v<V>) {
            if (index==I) value.template emplace<I>();
            else select<I+1>(value,index);
        } else ok=false;
    }
    template<class... T> void io(std::variant<T...>& value) {
        unsigned index=unsigned(value.index());
        io(index);
        if (input) select(value,index);
        if (ok) std::visit([this](auto& item){ this->io(item); },value);
    }
    template<class C> size_t count(C& values) {
        if (values.size()>items) ok=false;
        auto n=std::uint32_t(values.size());
        io(n);
        if (!ok || n>items || (input && n>input->size()-pos)) { ok=false; return 0; }
        items-=n;
        if (input) values.clear();
        return n;
    }
    template<class C> void list(C& values) {
        const auto n=count(values);
        for (size_t i=0;ok && i<n;++i) {
            if (input) {
                if constexpr (std::is_same_v<typename C::value_type,OpeningCamera>)
                    values.emplace_back("",CameraShot{});
                else values.emplace_back();
            }
            io(values[i]);
        }
    }
    template<class T> void io(std::vector<T>& values) { list(values); }
    template<class T> void io(std::deque<T>& values) { list(values); }
    template<class T> void io(std::set<T>& values) {
        const auto n=count(values);
        if (input) {
            for (size_t i=0;ok && i<n;++i) {
                T key{};
                io(key);
                if (!values.empty() && !(*values.rbegin()<key)) ok=false;
                if (ok) values.emplace_hint(values.end(),std::move(key));
            }
        } else for (auto key:values) io(key);
    }
    template<class C> void dictionary(C& values,bool repeated) {
        const auto n=count(values);
        if (input) {
            for (size_t i=0;ok && i<n;++i) {
                typename C::key_type key{};
                typename C::mapped_type value{};
                fields(key,value);
                if (!values.empty() && (key<values.rbegin()->first ||
                    (!repeated && key==values.rbegin()->first))) ok=false;
                if (ok) values.emplace_hint(values.end(),std::move(key),std::move(value));
            }
        } else for (auto& item:values) {
            auto key=item.first;
            fields(key,item.second);
        }
    }
    template<class K,class V> void io(std::map<K,V>& values) { dictionary(values,false); }
    template<class K,class V> void io(std::multimap<K,V>& values) { dictionary(values,true); }

    // Schema 1 field order. Never encode compiler layout or navigation caches.
    void io(Action& x) { enumeration(x,Action::Attack); }
    void io(Result& x) { enumeration(x,Result::TreatyChanged); }
    void io(SpatialChange& x) { enumeration(x,SpatialChange::Remove); }
    void io(Conversion& x) { fields(x.input,x.units,x.output,x.yield,x.provider,x.revision); }
    void io(TradeResult& x) { enumeration(x,TradeResult::StorageFull); }
    void io(JobKind& x) { enumeration(x,JobKind::Ability); }
    void io(AbilityEffect& x) { enumeration(x,AbilityEffect::Cleanse); }
    void io(Shape& x) { enumeration(x,Shape::Free); }
    void io(VictoryMode& x) { enumeration(x,VictoryMode::Hill); }
    void io(Stat& x) { enumeration(x,Stat::BuildRate); }
    void io(ObjectiveKind& x) { enumeration(x,ObjectiveKind::Produce); }
    void io(ObjectivePhase& x) { enumeration(x,ObjectivePhase::Failed); }
    void io(OutcomeWhen& x) { enumeration(x,OutcomeWhen::EntityLost); }
    void io(MissionResult& x) { enumeration(x,MissionResult::Draw); }
    void io(ValueKind& x) { enumeration(x,ValueKind::Player); }
    void io(Audience& x) { enumeration(x,Audience::Server); }
    void io(TimerPhase& x) { enumeration(x,TimerPhase::Expired); }
    void io(TriggerEvent& x) { enumeration(x,TriggerEvent::Expired); }
    void io(TriggerCompare& x) { enumeration(x,TriggerCompare::AtMost); }
    void io(TriggerOp& x) { enumeration(x,TriggerOp::Attack); }
    void io(CampaignPhase& x) { enumeration(x,CampaignPhase::Aborted); }
    void io(Relation& x) { enumeration(x,Relation::JointVictory); }
    void io(Participants& x) { fields(x.nextPlayer,x.seats); }
    void io(CommandStamp& x) { fields(x.sequence,x.admitted,x.execution); }
    void io(Vector3& x) { fields(x.x,x.y,x.z); }
    void io(Quaternion& x) { fields(x.x,x.y,x.z,x.w); }
    void io(Transform& x) { fields(x.position,x.rotation); }
    void io(Bounds& x) { fields(x.lower,x.upper); }
    void io(SpatialRules& x) { fields(x.spawn,x.stationary,x.restrictZ,x.lowZ,x.highZ); }
    void io(Attributes& x) {
        fields(x.maxHealth,x.cargoCapacity,x.gatherRate,x.buildRate,x.productKey,x.damage,x.cooldownTicks,
            x.rangeCm);
    }
    void io(Definition& x) {
        fields(x.key,x.lifetime,x.spatial,x.speed,x.attributes,x.depositKey,x.stock,x.storage,x.buildWork,
            x.halfWidth,x.productionTicks);
    }
    void io(Harvest& x) { fields(x.depositKey,x.remaining,x.cargoKey,x.cargo,x.source,x.destination,x.storage); }
    void io(Construction& x) { fields(x.builder,x.done,x.required); }
    void io(Production& x) { fields(x.orders,x.product,x.done,x.required,x.blocked,x.hasRally,x.rally); }
    void io(Entity& x) {
        fields(x.owner,x.key,x.age,x.lifetime,x.transform,x.discontinuity,x.harvest,x.site,x.production,x.health,
            x.maxHealth,x.attackTarget,x.nextFire,x.statuses);
    }
    void io(Command& x) { fields(x.action,x.issuer,x.key,x.target,x.transform,x.keepAltitude,x.request,x.source); }
    void io(Event& x) { fields(x.tick,x.result,x.id,x.player,x.request,x.subject,x.amount); }
    void io(Outcome& x) {
        fields(x.objective,x.winner,x.coWinner,x.started,x.ended,x.players,x.defeated,x.missionControlled,
            x.rule);
    }
    void io(SpatialDelta& x) { fields(x.cause,x.entity,x.owner,x.type,x.from,x.to); }
    void io(FactionAccess& x) {
        fields(x.entities,x.builds,x.products,x.research,x.book,x.activeUpgrades,x.effective);
    }
    void io(Model::HealthChange& x) { fields(x.target,x.amount,x.healing); }
    void io(Model::Entry& x) { fields(x.stamp,x.payload); }
    void io(Model::Traffic& x) { fields(x.wait,x.attempts,x.blocker,x.last); }
    void io(Model& x) {
        fields(x.factions,x.traceMotion,x.motion,x.waitingForRoster,x.catalog,x.world,x.entities,x.pending,
            x.sequence,x.applied,x.extraMembers,x.formation,x.playerNotices,x.casts,x.cooldowns,x.affected,
            x.diplomacyState,x.territoryWest,x.territoryEast,x.zones,x.modeRules,x.hillScore,
            x.territoryRevision,x.sightRules,x.views,x.sightRevision,x.events,x.next,x.tick,x.debt,x.hz,
            x.ready,x.paused,x.navigation,x.airNavigation,x.lanes,x.airTerrain,x.traffic,x.types,x.routes,
            x.gathering,x.attackers,x.ledger,x.jobs,x.terrain,x.mapObstacles,x.buildingClearance,x.producing,
            x.nextOrder,x.outcomeState,x.expectedPlayers,x.startRequested,x.aiSeat,x.aiProfile,x.aiPlanner,
            x.aiStats);
    }
    void io(Wallet& x) { fields(x.available,x.held,x.reservations,x.lastRequest); }
    void io(Receipt& x) { fields(x.player,x.type,x.request,x.result); }
    void io(Economy::Order& x) { fields(x.player,x.type,x.request,x.refund,x.stamp); }
    void io(Economy& x) { fields(x.initial,x.limits,x.prices,x.accounts,x.holds,x.finished,x.orders,x.results); }
    void io(AIProfile& x) {
        fields(x.id,x.interval,x.budget,x.engagement,x.posts,x.wave,x.factory,x.outpost,x.rally,
            x.research);
    }
    void io(AIStats& x) {
        fields(x.decisions,x.moves,x.attacks,x.rejected,x.lastTick,x.gathers,x.builds,x.studies,x.training,
            x.attacking);
    }
    void io(AIPlanner& x) { fields(x.post,x.cursor); }
    void io(Ability& x) {
        fields(x.id,x.unit,x.effect,x.amount,x.rangeCm,x.castTicks,x.cooldownTicks,x.costs,x.threshold,x.schema,
            x.status);
    }
    void io(AbilityOrder& x) { fields(x.player,x.caster,x.target,x.key); }
    void io(Cast& x) { fields(x.order,x.finish); }
    void io(FormationRules& x) { fields(x.shape,x.spacing); }
    void io(FormationOrder& x) { fields(x.player,x.members,x.goal,x.shape,x.append,x.request); }
    void io(RuleTest& x) {
        enumeration(x.fact,MatchFact::Researched);
        fields(x.key,x.minimum,x.technology,x.negate);
    }
    void io(MatchRule& x) { fields(x.any,x.tests); }
    void io(Study& x) { fields(x.resource,x.cost,x.ticks,x.rule); }
    void io(RuleBook& x) { fields(x.rules,x.production,x.studies,x.victory); }
    void io(Technology& x) { fields(x.id,x.costs,x.ticks,x.prerequisites,x.unlocks,x.schema,x.upgrades); }
    void io(ResearchOrder& x) { fields(x.player,x.id,x.cancel); }
    void io(PlayerNotice& x) { fields(x.player,x.text); }
    void io(ResearchState& x) { fields(x.tree,x.completed,x.active,x.progress); }
    void io(SightWall& x) { fields(x.footprint,x.top); }
    void io(SightRules& x) { fields(x.mobile,x.building,x.memory,x.share,x.walls); }
    void io(Sighting& x) { fields(x.key,x.own,x.point,x.seen); }
    void io(SightView& x) { fields(x.revision,x.ground,x.live,x.contacts); }
    void io(GameModeRules& x) { fields(x.id,x.kind,x.hill,x.holdTicks); }
    void io(HillScore& x) { fields(x.player,x.ticks); }
    void io(GroundSurface& x) {
        fields(x.columns,x.rows,x.cell,x.walkGrade,x.buildGrade,x.vision,x.x0,x.y0,x.heights);
    }
    void io(Barrier& x) { fields(x.x0,x.y0,x.x1,x.y1); }
    void io(NavigationRules& x) { fields(x.airType,x.altitude,x.spacing,x.yieldTicks,x.ground,x.air); }
    void io(RoutePoint& x) { fields(x.position,x.destination); }
    void io(Navigation& x) { fields(x.blocks,x.margin); }
    void io(StatusEffect& x) {
        fields(x.id,x.duration,x.maxStacks,x.interval,x.pulse,x.speedPercent,x.protection,x.harmful,
            x.schema);
    }
    void io(ActiveStatus& x) { fields(x.effect,x.stacks,x.expires,x.nextPulse); }
    void io(Modifier& x) { fields(x.stat,x.flat,x.percent); }
    void io(Upgrade& x) { fields(x.id,x.unit,x.modifiers,x.schema); }
    void io(UpgradeOrder& x) { fields(x.player,x.id,x.enable); }
    void io(TeamRules& x) { fields(x.west,x.east,x.initial,x.sharedVictory); }
    void io(TreatyOrder& x) { fields(x.player,x.offer); }
    void io(Diplomacy& x) { fields(x.teams,x.west,x.east,x.westOffer,x.eastOffer,x.practice); }
    void io(TerritorySpec& x) { fields(x.id,x.box,x.captureTicks,x.period,x.resource,x.amount); }
    void io(Territory& x) { fields(x.spec,x.owner,x.claimant,x.progress,x.contested,x.elapsed); }
    void io(MissionPlacement& x) { fields(x.id,x.type,x.position,x.stock); }
    void io(MissionSlot& x) { fields(x.id,x.starter,x.type,x.position,x.passive,x.camera,x.resources,x.additions); }
    void io(ObjectiveSpec& x) {
        fields(x.id,x.title,x.slot,x.kind,x.key,x.target,x.limit,x.optional,x.requiresIds,x.visibility,x.marked,
            x.marker);
    }
    void io(ObjectiveProgress& x) { fields(x.phase,x.count,x.started,x.changed,x.blocked); }
    void io(OutcomeRule& x) { fields(x.id,x.priority,x.when,x.result,x.source,x.value,x.winner); }
    void io(MissionDefinition& x) {
        fields(x.id,x.title,x.description,x.map,x.schema,x.slots,x.headquartersMatch,x.allowObservers,x.variables,
            x.timers,x.objectives,x.regions,x.triggers,x.groups,x.outcomes);
    }
    void io(MissionObjectives::Node& x) { fields(x.seat,x.dependencies,x.progress); }
    void io(MissionObjectives& x) { fields(x.nodes,x.order,x.last); }
    void io(MissionRuntime& x) {
        fields(x.data,x.epoch,x.players,x.bindings,x.deployed,x.fields,x.rules,x.gameplay,x.deferred,x.objectives,
            x.volumes);
    }
    void io(GroupMember& x) { fields(x.type,x.position); }
    void io(MissionGroup& x) { fields(x.id,x.slot,x.members); }
    void io(MissionNotice& x) { fields(x.player,x.text); }
    void io(MissionActions& x) { fields(x.seats,x.specs,x.roster,x.owners,x.passive,x.waves,x.notices,x.attempts); }
    void io(StateField& x) { fields(x.id,x.visibility,x.slot); }
    void io(VariableSpec& x) { fields(x.field,x.kind,x.initial); }
    void io(TimerSpec& x) { fields(x.field,x.duration,x.repeat,x.autoStart); }
    void io(FixedValue& x) { fields(x.thousandths); }
    void io(EntityRef& x) { fields(x.key); }
    void io(PlayerRef& x) { fields(x.key); }
    void io(Countdown& x) { fields(x.phase,x.remaining,x.period,x.fires); }
    void io(MissionState::Variable& x) { fields(x.spec,x.value); }
    void io(MissionState::Timer& x) { fields(x.spec,x.clock); }
    void io(MissionState& x) { fields(x.variables,x.timers,x.slots,x.entities,x.lastTick,x.frozen); }
    void io(TriggerCondition& x) { fields(x.variable,x.comparison,x.value); }
    void io(TriggerAction& x) { fields(x.op,x.target,x.value,x.destination,x.resource); }
    void io(TriggerSpec& x) { fields(x.id,x.event,x.source,x.once,x.delay,x.conditions,x.actions); }
    void io(TriggerStatus& x) { fields(x.fired,x.pending,x.skipped,x.errors,x.claimed); }
    void io(TriggerTrace& x) { fields(x.rule,x.tick,x.due,x.result); }
    void io(MissionTriggers& x) { fields(x.listeners,x.statuses,x.queue,x.traces,x.last,x.frozen); }
    void io(RegionSpec& x) { fields(x.id,x.box,x.slot,x.type,x.markerVariable,x.markerValue); }
    void io(RegionCrossing& x) { fields(x.tick,x.entity,x.region,x.entered,x.cause,x.owner,x.type); }
    void io(RegionOccupancy& x) { fields(x.members,x.entries,x.exits); }
    void io(MissionRegions::Volume& x) { fields(x.spec,x.seat,x.occupancy); }
    void io(MissionRegions& x) { fields(x.volumes,x.changes,x.lastTick); }
    void io(CampaignLink& x) { fields(x.source,x.rule,x.target,x.choice,x.label); }
    void io(DialogueCue& x) { fields(x.start,x.end,x.speaker,x.line); }
    void io(CameraShot& x) { fields(x.seconds,x.yaw,x.pitch,x.distance,x.fov); }
    void io(OpeningCamera& x) { fields(x.mission,x.shots,x.sequenceId,x.dialogue,x.shared); }
    void io(MissionBrief& x) { fields(x.mission,x.title,x.orders,x.victory,x.defeat,x.draw); }
    void io(CampaignResource& x) { fields(x.label,x.initial,x.limit,x.carry); }
    void io(CampaignDefinition& x) {
        fields(x.schema,x.id,x.title,x.description,x.entry,x.missions,x.links,x.revision,x.metalCap,x.energyCap,
            x.seats,x.cameras,x.briefings);
        if (keyed) io(x.resources);
    }
    void io(CampaignGrant& x) { fields(x.metal,x.energy); if (keyed) io(x.extra); }
    void io(CampaignResult& x) { fields(x.mission,x.rule,x.tick,x.winner,x.grants,x.choice); }
    void io(CampaignRuntime& x) { fields(x.data,x.state,x.index,x.destination,x.records); }
    void io(SharedPlayback& x) { fields(x.count,x.ready,x.votes,x.deadline,x.startTime,x.length); }
    void io(Intelligence& x) { fields(x.reportCargo,x.reportStatuses); }
    void io(SimulationState& x) {
        fields(x.matchId,x.participants,x.model,x.mission,x.campaign,x.pendingCampaign,x.campaignWorld,
            x.checkpointTravel,x.practice,x.reference,x.firstOwner,x.joinIndex,x.starter,x.intelligence,
            x.sharedToken,x.shared,x.clock,x.viewers);
    }

    static bool valid(const SimulationState& state) {
        const auto& m=state.model;
        const auto& policy=m.systems();
        if (!m.conditions.empty() && !m.conditions.validate(m.types,m.ledger).empty()) return false;
        if (m.catalogAI && (!policy.ai || !m.aiProfile.valid(m.world) || !m.sightRules.valid() ||
            !state.mission.data.headquartersMatch || state.mission.data.slots.size()!=2 ||
            !state.mission.data.slots[1].passive || m.aiSeat!=state.mission.owner(1) ||
            !m.sight(m.aiSeat) || !m.ledger.find(m.aiSeat))) return false;
        if (!policy.valid() || (!policy.ai && (m.aiSeat>=0 || m.aiProfile.enabled())) ||
            (!policy.combat && !m.attackers.empty()) ||
            (!policy.abilities && (!m.casts.empty() || !m.cooldowns.empty() || !m.affected.empty()))) return false;
        if (!m.ready || m.saving || m.stopped || !m.world.valid() || m.hz<=0 || m.hz>120 || m.debt<0 ||
            !m.next || m.applied>m.sequence || m.types.size()!=m.catalog.size() || m.types.empty()) return false;
        if (m.surface.enabled() && (!m.surface.valid(m.world) || m.lanes.enabled() || m.views.empty() ||
            m.sightRules.mobile!=m.surface.vision || m.sightRules.building!=m.surface.vision)) return false;
        if (m.terrain.size()!=m.mapObstacles || m.navigation.margin!=m.buildingClearance ||
            m.navigation.blocks.size()>32 || m.airNavigation.blocks.size()>32 ||
            (m.lanes.enabled() && !m.lanes.valid(m.world))) return false;
        for (const auto& row:m.types) {
            const auto& type=row.second;
            if (row.first!=type.key || !m.catalog.count(type.key) || m.catalog.at(type.key)!=type.lifetime ||
                type.invalidAttributes() || type.speed<=0 || !type.spatial.valid(m.world)) return false;
        }
        for (const auto& row:m.entities) {
            const auto& e=row.second;
            if ((!policy.combat && (e.attackTarget || e.nextFire)) ||
                (!policy.abilities && !e.statuses.empty())) return false;
            for (const auto& status:e.statuses)
                if (!status.effect.valid() || status.stacks<1 || status.stacks>status.effect.maxStacks) return false;
            if (!row.first || row.first>=m.next || !m.types.count(e.key) || !m.world.contains(e.transform.position) ||
                e.health<=0 || e.health>e.maxHealth || e.production.orders.size()>Production::capacity ||
                (e.site.builder && !m.entities.count(e.site.builder)) ||
                (!e.statuses.empty())!=bool(m.affected.count(row.first))) return false;
        }
        for (const auto* ids:{&m.gathering,&m.attackers,&m.affected,&m.producing})
            for (auto id:*ids) if (!m.entities.count(id)) return false;
        for (const auto& job:m.jobs)
            if (!m.entities.count(job.first) || !m.entities.count(job.second) ||
                m.entities.at(job.second).site.builder!=job.first) return false;
        for (const auto& path:m.routes) {
            if (!m.entities.count(path.first)) return false;
            for (const auto& point:path.second) if (!m.world.contains(point.position)) return false;
        }
        for (const auto& cast:m.casts) {
            const auto& order=cast.second.order;
            if (!m.entities.count(cast.first) || order.caster!=cast.first || !m.factions.count(order.player) ||
                !m.factions.at(order.player).book.count(order.key)) return false;
        }
        if (m.pending.size()>Model::commandLimit || m.ledger.orders.size()>1024) return false;
        std::set<Id> stamps;
        size_t extra=0;
        Id previous=m.applied;
        for (const auto& entry:m.pending) {
            const auto* order=std::get_if<Command>(&entry.payload);
            const auto* health=std::get_if<Model::HealthChange>(&entry.payload);
            if ((!policy.combat && ((order && order->action==Action::Attack) || (health && !health->healing))) ||
                (!policy.abilities && std::holds_alternative<AbilityOrder>(entry.payload))) return false;
            const auto& stamp=entry.stamp;
            if (stamp.sequence<=previous || stamp.sequence>m.sequence || stamp.admitted!=m.tick ||
                stamp.execution!=m.tick+1) return false;
            if (const auto* group=std::get_if<FormationOrder>(&entry.payload)) {
                if (group->members.size()<2 || group->members.size()>64) return false;
                extra+=group->members.size()-1;
            }
            stamps.insert(stamp.sequence);
            previous=stamp.sequence;
        }
        if (extra!=m.extraMembers || m.queued()>Model::commandLimit) return false;
        previous=m.applied;
        for (const auto& order:m.ledger.orders) {
            const auto& stamp=order.stamp;
            // Direct economy requests do not consume a model sequence number.
            if (!stamp.sequence) continue;
            if (stamp.sequence<=previous || stamp.sequence>m.sequence || stamp.admitted!=m.tick ||
                stamp.execution!=m.tick+1 || !stamps.insert(stamp.sequence).second) return false;
            previous=stamp.sequence;
        }
        for (const auto& account:m.ledger.accounts) {
            const auto& wallet=account.second;
            for (const auto& limit:m.ledger.limits) {
                const int key=limit.first;
                if (!wallet.available.count(key) || !wallet.held.count(key) || wallet.available.at(key)<0 ||
                    wallet.held.at(key)<0 || wallet.available.at(key)>limit.second-wallet.held.at(key)) return false;
            }
            for (const auto& price:m.ledger.prices)
                if (!wallet.reservations.count(price.first) || wallet.reservations.at(price.first)<0) return false;
        }
        for (const auto& order:m.ledger.orders)
            if (!m.ledger.accounts.count(order.player) ||
                (!m.ledger.prices.count(order.type) && (order.refund || !m.ledger.conversions.count(order.type)))) return false;
        for (const auto& row:m.factions) {
            const auto& research=row.second.research;
            if (!research.active.empty() && !research.tree.count(research.active)) return false;
        }
        const auto& mission=state.mission;
        if (mission.waiting()!=m.waitingForRoster || mission.players.size()>mission.data.slots.size() ||
            (mission.data.schema==2 && mission.players.size()!=mission.data.slots.size()) ||
            mission.fields.variables.size()!=mission.data.variables.size() ||
            mission.fields.timers.size()!=mission.data.timers.size() ||
            mission.volumes.volumes.size()!=mission.data.regions.size()) return false;
        for (const auto& row:mission.fields.variables)
            if (row.second.value.index()!=size_t(row.second.spec.kind)) return false;
        for (const auto& row:mission.fields.timers) {
            const auto& timer=row.second.clock;
            if (timer.period<=0 || timer.remaining<0 || timer.remaining>timer.period ||
                (timer.phase==TimerPhase::Running && !timer.remaining)) return false;
        }
        const auto& objectives=mission.objectives;
        for (auto i:objectives.order) if (i>=objectives.nodes.size()) return false;
        for (const auto& node:objectives.nodes)
            for (auto i:node.dependencies) if (i>=objectives.nodes.size()) return false;
        const auto& rules=mission.rules;
        if (rules.statuses.size()!=mission.data.triggers.size() ||
            objectives.nodes.size()!=mission.data.objectives.size()) return false;
        for (const auto& listener:rules.listeners)
            for (auto i:listener.second) if (i>=rules.statuses.size()) return false;
        for (const auto& trigger:rules.queue) if (trigger.second>=rules.statuses.size()) return false;
        for (const auto& binding:mission.bindings) if (!binding.second || binding.second>=m.next) return false;
        for (const auto* run:{&state.campaign,&state.pendingCampaign}) {
            if (run->state!=CampaignPhase::Empty && run->index>=run->data.missions.size()) return false;
            for (const auto& record:run->records)
                if (!validGrants(run->data,record.grants)) return false;
        }
        const auto& playback=state.shared;
        if (state.clock<0 || playback.count<0 || playback.count>8 ||
            size_t(playback.count)!=state.viewers.size()) return false;
        for (int seat:playback.ready) if (seat<0 || seat>=playback.count) return false;
        for (int seat:playback.votes) if (!playback.ready.count(seat)) return false;
        std::set<std::string> names;
        for (const auto& seat:state.participants.seats)
            if (seat.first<0 || seat.second.empty() || !names.insert(seat.second).second) return false;
        return state.participants.nextPlayer>0;
    }
    static Id fingerprint(SimulationState& state) {
        SimulationArchive a;
        a.keyed=((versionFor(state)-1)&4u)!=0;
        auto& m=state.model;
        a.fields(m.hz,m.world,m.types,m.terrain,m.airTerrain,m.diplomacyState.teams,m.buildingClearance,m.lanes,m.formation,
            m.ledger.initial,m.ledger.limits,m.ledger.prices,m.sightRules,m.modeRules,m.aiProfile,
            state.intelligence,state.mission.data,state.campaign.data,state.pendingCampaign.data);
        if (!m.ledger.conversions.empty()) a.io(m.ledger.conversions);
        if (m.catalogAI) a.io(m.catalogAI);
        if (!m.conditions.empty()) a.io(m.conditions);
        if (!m.systems().standard()) a.fields(m.activeSystems.combat,m.activeSystems.abilities,m.activeSystems.ai);
        if (m.surface.enabled()) a.io(m.surface);
        for (auto& zone:m.zones) a.io(zone.spec);
        for (auto& pair:m.factions) {
            auto player=pair.first;
            auto& f=pair.second;
            a.fields(player,f.entities,f.builds,f.products,f.research.tree,f.book);
        }
        return a.ok ? digest(a.buffer,a.buffer.size()) : 0;
    }
public:
    // Use the current build's independently prepared scenario as the trust anchor.
    static Id content(const SimulationState& state) {
        auto copy=std::make_unique<SimulationState>(state);
        return fingerprint(*copy);
    }
    static bool capture(const SimulationState& state,Bytes& output) {
        if (!valid(state)) return false;
        auto copy=std::make_unique<SimulationState>(state);
        SimulationArchive a;
        unsigned magic=0x53535452,version=versionFor(*copy),wire=runtimeVersion.archiveWire();
        Id signature=fingerprint(*copy);
        if (!signature) return false;
        const bool rules=((version-1)&8u)!=0;
        a.keyed=((version-1)&4u)!=0;
        a.fields(magic,version,wire,signature,*copy);
        if (!copy->model.ledger.conversions.empty()) { a.io(copy->model.ledger.conversions); version-=32; }
        if (copy->model.catalogAI) version-=16;
        if (rules) { a.io(copy->model.conditions); version-=8; }
        if (a.keyed) version-=4;
        auto& policy=copy->model.activeSystems;
        if (version>=policySchema) a.fields(policy.combat,policy.abilities,policy.ai);
        if (version==terrainSchema || version==policyTerrainSchema) a.io(copy->model.surface);
        Id checksum=digest(a.buffer,a.buffer.size());
        a.io(checksum);
        if (!a.ok) return false;
        output.swap(a.buffer);
        return true;
    }
    static bool restore(const Bytes& bytes,Id expected,SimulationState& output) {
        if (!expected || bytes.size()<28 || bytes.size()>maxBytes) return false;
        SimulationArchive a;
        a.input=&bytes;
        a.pos=bytes.size()-8;
        Id checksum=0,signature=0;
        a.io(checksum);
        if (checksum!=digest(bytes,bytes.size()-8)) return false;
        a.pos=0;
        unsigned magic=0,version=0,wire=0;
        a.fields(magic,version,wire,signature);
        if (magic!=0x53535452 || (version<schema || version>policyTerrainSchema+60) || wire!=runtimeVersion.archiveWire() || signature!=expected) return false;
        auto draft=std::make_unique<SimulationState>();
        const unsigned extension=version>32 ? 32u : 0u;
        version-=extension;
        const unsigned ai=version>16 ? 16u : 0u;
        version-=ai;
        draft->model.catalogAI=ai!=0;
        const bool rules=version>8;
        a.keyed=((version-1)&4u)!=0;
        a.io(*draft);
        if (extension) a.io(draft->model.ledger.conversions);
        if (rules) { a.io(draft->model.conditions); version-=8; }
        if (a.keyed) version-=4;
        auto& policy=draft->model.activeSystems;
        if (version>=policySchema) a.fields(policy.combat,policy.abilities,policy.ai);
        if (version==terrainSchema || version==policyTerrainSchema) a.io(draft->model.surface);
        if (version+extension+ai+(a.keyed?4u:0u)+(rules?8u:0u)!=versionFor(*draft)) return false;
        if (!a.ok || a.pos!=bytes.size()-8 || !valid(*draft) || fingerprint(*draft)!=expected) return false;
        auto& m=draft->model;
        for (auto* graph:{&m.navigation,&m.airNavigation})
            if (!graph->setup(m.world,graph->blocks,graph->margin)) return false;
        output=std::move(*draft);
        return true;
    }
};
}
