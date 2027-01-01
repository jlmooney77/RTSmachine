#pragma once
#include "RTSReference.h"
#include "RTSMissionState.h"
#include "RTSMissionRegions.h"
#include "RTSMissionActions.h"
#include <limits>
#include <string>
#include <algorithm>

namespace rts {
struct MissionPlacement {
    std::string id;
    int type=0;
    Vector3 position{};
    int stock=0;
};

struct MissionSlot {
    std::string id;
    std::string starter;
    int type=0;
    Vector3 position{};
    bool passive=false;
    Vector3 camera{};
    Amounts resources{};
    std::vector<MissionPlacement> additions{};
};

enum class ObjectiveKind { Deliver, Construct, Produce };
struct ObjectiveSpec {
    std::string id, title, slot;
    ObjectiveKind kind=ObjectiveKind::Deliver;
    int key=1, target=1, limit=0;
    bool optional=false;
    std::vector<std::string> requiresIds{};
    Audience visibility=Audience::Public;
    bool marked=false;
    Vector3 marker{};
};
enum class ObjectivePhase { Locked, Active, Completed, Failed };
struct ObjectiveProgress {
    ObjectivePhase phase=ObjectivePhase::Locked;
    int count=0;
    Id started=0, changed=0;
    bool blocked=false;
};
enum class OutcomeWhen { VariableEquals, TimerExpired, ObjectiveCompleted, ObjectiveFailed,
                         AllRequiredCompleted, AnyRequiredFailed, EntityLost };
enum class MissionResult { Victory, Defeat, Draw };
struct OutcomeRule {
    std::string id;
    int priority;
    OutcomeWhen when;
    MissionResult result;
    std::string source{},value{},winner{};
};
struct MissionDefinition {
    static constexpr int version=1;
    std::string id, title, description, map;
    int schema=version;
    std::vector<MissionSlot> slots;
    bool headquartersMatch=false;
    bool allowObservers=true;
    std::vector<VariableSpec> variables{};
    std::vector<TimerSpec> timers{};
    std::vector<ObjectiveSpec> objectives{};
    std::vector<RegionSpec> regions{};
    std::vector<TriggerSpec> triggers{};
    std::vector<MissionGroup> groups{};
    std::vector<OutcomeRule> outcomes{};
};

struct ScenarioSeat {
    std::string slot,start;
    Vector3 position,camera;
    bool passive=false;
};

// Rebase the roster, preserving local offsets. Region and script coordinates remain world space.
inline std::string composeScenario(const MissionDefinition& source,const std::string& level,
        const std::vector<ScenarioSeat>& seats,const std::map<int,int>& bindings,MissionDefinition& output) {
    if (source.schema!=2 || seats.empty() || seats.size()!=source.slots.size() || seats.size()>8 ||
        level.empty() || level.front()!='/' || bindings.size()>256) return "Invalid scenario roster or level";
    MissionDefinition draft=source;
    draft.map=level;
    std::set<std::string> starts;
    std::set<int> used;
    auto resolve=[&](int& key) {
        const auto it=bindings.find(key);
        if (it!=bindings.end()) { used.insert(key); key=it->second; }
    };
    for (auto& slot:draft.slots) {
        const auto row=std::find_if(seats.begin(),seats.end(),[&](const auto& seat){
            return missionKey(seat.slot)==missionKey(slot.id);
        });
        if (row==seats.end() || !missionName(row->start) || !starts.insert(missionKey(row->start)).second ||
            !row->position.valid() || !row->camera.valid()) return "Missing or duplicate start for "+slot.id;
        for (auto& item:slot.additions) {
            resolve(item.type);
            auto& p=item.position;
            p={row->position.x+(p.x-slot.position.x),row->position.y+(p.y-slot.position.y),
               row->position.z+(p.z-slot.position.z)};
        }
        resolve(slot.type);
        slot.position=row->position;
        slot.camera=row->camera;
        slot.passive=row->passive;
    }
    for (auto& goal:draft.objectives) if (goal.kind!=ObjectiveKind::Deliver) resolve(goal.key);
    for (auto& region:draft.regions) if (region.type) resolve(region.type);
    for (auto& group:draft.groups) for (auto& member:group.members) resolve(member.type);
    if (used.size()!=bindings.size()) return "Unused scenario type binding";
    output=std::move(draft);
    return {};
}

// Compile dependencies once. Keep author order for display and indices for tick processing.
class MissionObjectives {
    friend class SimulationArchive;
    struct Node {
        size_t seat=0;
        std::vector<size_t> dependencies{};
        ObjectiveProgress progress{};
    };
    std::vector<Node> nodes;
    std::vector<size_t> order;
    Id last=0;
public:
    std::string configure(const MissionDefinition& d,const Model& model) {
        const auto& specs=d.objectives;
        if (specs.size()>64 || (!specs.empty() && d.schema!=2)) return "Expected at most 64 objectives in schema 2";
        MissionObjectives draft;
        draft.nodes.resize(specs.size());
        std::map<std::string,size_t> ids;
        for (size_t i=0;i<specs.size();++i) {
            const auto& o=specs[i];
            if (!missionName(o.id) || !ids.emplace(missionKey(o.id),i).second ||
                o.title.find_first_not_of(" \t\r\n")==std::string::npos || o.target<=0 || o.limit<0 ||
                o.key<=0 || o.requiresIds.size()>specs.size()) return "Invalid objective: "+o.id;
            size_t seat=0;
            while (seat<d.slots.size() && missionKey(d.slots[seat].id)!=missionKey(o.slot)) ++seat;
            if (seat==d.slots.size()) return "Unknown objective slot: "+o.id;
            if (o.visibility!=Audience::Public && o.visibility!=Audience::Owner && o.visibility!=Audience::Server)
                return "Invalid objective visibility: "+o.id;
            if (o.marked && (!o.marker.valid() || !model.bounds().contains(o.marker)))
                return "Invalid objective marker: "+o.id;
            draft.nodes[i].seat=seat;
            const auto* type=model.definition(o.key);
            bool valid=false;
            if (o.kind==ObjectiveKind::Deliver) valid=model.economy().caps().count(o.key)>0;
            if (o.kind==ObjectiveKind::Construct) valid=type && type->buildWork>0;
            if (o.kind==ObjectiveKind::Produce && type)
                for (const auto& pair:model.definitions())
                    if (model.definition(pair.first)->attributes.productKey==o.key) valid=true;
            if (!valid) return "Invalid objective target: "+o.id;
        }
        for (size_t i=0;i<specs.size();++i) {
            auto& deps=draft.nodes[i].dependencies;
            for (const auto& name:specs[i].requiresIds) {
                auto it=ids.find(missionKey(name));
                if (it==ids.end() || std::find(deps.begin(),deps.end(),it->second)!=deps.end() ||
                    (!specs[i].optional && specs[it->second].optional))
                    return "Invalid objective prerequisite: "+specs[i].id+" -> "+name;
                deps.push_back(it->second);
            }
        }
        std::set<size_t> sorted;
        while (sorted.size()<specs.size()) {
            const auto before=sorted.size();
            for (size_t i=0;i<specs.size();++i) {
                if (sorted.count(i)) continue;
                const auto& deps=draft.nodes[i].dependencies;
                if (std::all_of(deps.begin(),deps.end(),[&](size_t j){return sorted.count(j);})) {
                    sorted.insert(i);
                    draft.order.push_back(i);
                }
            }
            if (sorted.size()==before) return "Objective dependency cycle";
        }
        *this=std::move(draft);
        return {};
    }
    const ObjectiveProgress& at(size_t index) const { return nodes.at(index).progress; }
    void advance(Id tick,const std::vector<ObjectiveSpec>& specs,const std::vector<int>& owners,
                 const std::vector<Event>& events) {
        if (tick<=last || nodes.empty()) return;
        last=tick;
        for (auto i:order) {
            auto& p=nodes[i].progress;
            const auto& o=specs[i];
            if (p.phase==ObjectivePhase::Locked) {
                bool ready=true;
                for (auto j:nodes[i].dependencies) {
                    const auto phase=at(j).phase;
                    if (phase!=ObjectivePhase::Completed) ready=false;
                    if (phase==ObjectivePhase::Failed) p.blocked=true;
                }
                if (!ready && !p.blocked) continue;
                p.changed=tick;
                p.phase=p.blocked ? ObjectivePhase::Failed : ObjectivePhase::Active;
                if (!p.blocked) p.started=tick;
                continue; // Only work on subsequent ticks can satisfy a newly unlocked goal.
            }
            if (p.phase!=ObjectivePhase::Active) continue;
            const auto result=o.kind==ObjectiveKind::Deliver ? Result::Delivered :
                o.kind==ObjectiveKind::Construct ? Result::Completed : Result::Produced;
            for (auto it=events.rbegin();it!=events.rend() && it->tick==tick;++it) {
                if (it->result!=result || it->player!=owners[nodes[i].seat] || it->subject!=o.key || it->amount<=0) continue;
                p.count+=std::min(o.target-p.count,it->amount);
                p.changed=tick;
            }
            if (p.count==o.target) p.phase=ObjectivePhase::Completed;
            else if (o.limit && tick-p.started>=static_cast<Id>(o.limit)) {
                p.phase=ObjectivePhase::Failed;
                p.changed=tick;
            }
        }
    }
};

inline std::string prepareState(const MissionDefinition& d,MissionState& state) {
    if (d.variables.empty() && d.timers.empty()) return {};
    if (d.schema!=2) return "Variables and timers require schema 2";
    std::set<std::string> seats,objects;
    for (const auto& slot:d.slots) {
        seats.insert(missionKey(slot.id));
        objects.insert(missionKey(slot.starter));
        for (const auto& item:slot.additions) objects.insert(missionKey(item.id));
    }
    return state.configure(d.variables,d.timers,seats,objects);
}

inline std::string validateMission(const MissionDefinition& d,const Model& model,const std::string& map,
                                   MissionState* initial=nullptr,MissionObjectives* goals=nullptr,
                                   MissionRegions* regions=nullptr,MissionTriggers* triggers=nullptr,MissionActions* gameplay=nullptr) {
    if (d.schema!=MissionDefinition::version && d.schema!=2) return "Unsupported mission schema";
    if (!missionName(d.id)) return "Invalid mission ID";
    if (d.title.find_first_not_of(" \t\r\n")==std::string::npos) return "Missing mission title";
    if (map.empty() || map.front()!='/' || d.map!=map) return "Mission map mismatch";
    if (d.slots.empty() || d.slots.size()>8) return "Expected 1 to 8 player slots";
    if (d.headquartersMatch && (d.schema!=2 || d.slots.size()!=2)) return "Headquarters requires two roster slots";
    const int baseType=d.headquartersMatch ? d.slots.front().type : 0;
    size_t humans=0,blocks=model.mapObstacleCount();
    std::vector<std::pair<Vector3,double>> occupied;
    auto place=[&](int key,Vector3 pos,int stock) -> std::string {
        const auto* type=model.definition(key);
        if (!type || type->lifetime || stock<0 || (stock && !type->depositKey)) return "Invalid type or stock";
        if (!pos.valid() || !model.bounds().contains(pos) || !type->spatial.allows(pos)) return "Invalid position";
        const double radius=key==baseType && d.headquartersMatch && !type->buildWork ? 145. :
            type->buildWork ? type->halfWidth : type->spatial.stationary ? 120. : 0.;
        const bool obstacle=type->buildWork || (key==baseType && d.headquartersMatch);
        if (obstacle && ++blocks>32) return "Navigation barrier limit";
        if (!model.bounds().contains({pos.x-radius,pos.y-radius,pos.z}) ||
            !model.bounds().contains({pos.x+radius,pos.y+radius,pos.z})) return "Footprint outside map";
        for (size_t i=0;i<model.mapObstacleCount();++i) {
            const auto& b=model.barriers()[i];
            const double pad=radius+model.clearance();
            if (pos.x>=b.x0-pad && pos.x<=b.x1+pad && pos.y>=b.y0-pad && pos.y<=b.y1+pad)
                return "Terrain overlap";
        }
        // Buildings occupy XY columns. Mobile units can share XY at different altitudes.
        for (const auto& other:occupied) {
            const auto& q=other.first;
            const double gap=radius+other.second+model.clearance();
            if (std::abs(pos.x-q.x)<=gap && std::abs(pos.y-q.y)<=gap &&
                (radius || other.second || std::abs(pos.z-q.z)<=gap)) return "Placement overlap";
        }
        occupied.emplace_back(pos,radius);
        return {};
    };
    std::set<std::string> names;
    for (const auto& slot:d.slots) {
        for (const auto* name:{&slot.id,&slot.starter}) {
            if (!missionName(*name)) return "Invalid slot or starter ID";
            if (!names.insert(missionKey(*name)).second) return "Duplicate mission object ID: "+*name;
        }
        const auto* type=model.definition(slot.type);
        if (!type || type->depositKey || type->lifetime) return "Invalid starter type: "+slot.starter;
        if (!slot.position.valid() || !model.bounds().contains(slot.position) || !type->spatial.allows(slot.position))
            return "Invalid starter position: "+slot.starter;
        if (d.schema==1) {
            if (slot.passive || !slot.additions.empty() || !slot.resources.empty() || !d.allowObservers ||
                slot.camera.x || slot.camera.y || slot.camera.z) return "Roster fields require schema 2";
            continue;
        }
        if (!slot.passive) ++humans;
        if (!slot.camera.valid() || !model.bounds().contains(slot.camera)) return "Invalid camera: "+slot.id;
        if (!model.economy().validOpening(slot.resources)) return "Invalid balance: "+slot.id;
        if (d.headquartersMatch && (slot.type!=baseType || !type->spatial.stationary ||
            (baseType!=headquarters && !type->buildWork))) return "Expected headquarters starter";
        if (slot.additions.size()>127) return "Roster exceeds 128 placements";
        const auto problem=place(slot.type,slot.position,0);
        if (!problem.empty()) return problem+": "+slot.starter;
        for (const auto& item:slot.additions) {
            if (!missionName(item.id) || !names.insert(missionKey(item.id)).second) return "Invalid or repeated placement: "+item.id;
            if (d.headquartersMatch && item.type==baseType) return "Duplicate headquarters";
            const auto error=place(item.type,item.position,item.stock);
            if (!error.empty()) return error+": "+item.id;
        }
    }
    if (d.schema==2 && !humans) return "At least one human required";
    MissionRegions volumes;
    if (!d.regions.empty()) {
        if (d.schema!=2) return "Mission regions require schema 2";
        std::vector<std::string> seats;
        for (const auto& slot:d.slots) seats.push_back(slot.id);
        const auto problem=volumes.configure(d.regions,model,seats);
        if (!problem.empty()) return problem;
    }
    MissionObjectives graph;
    const auto issue=graph.configure(d,model);
    if (!issue.empty()) return issue;
    MissionState checked;
    const auto error=prepareState(d,checked);
    if (!error.empty()) return error;
    for (const auto& region:d.regions) {
        if (region.markerVariable.empty()) continue;
        const auto* value=checked.variable(region.markerVariable);
        if (!value || !std::holds_alternative<std::int32_t>(*value))
            return "Expected integer marker variable for region: "+region.id;
    }
    if (!d.outcomes.empty() && (d.schema!=2 || d.headquartersMatch || d.outcomes.size()>64))
        return "Expected at most 64 outcome rules in schema 2 without headquarters mode";
    std::set<std::string> outcomeIds;
    for (const auto& rule:d.outcomes) {
        const auto key=missionKey(rule.source);
        bool valid=false;
        switch (rule.when) {
            case OutcomeWhen::VariableEquals: {
                MissionValue value;
                valid=checked.literal(rule.source,rule.value,value);
                break;
            }
            case OutcomeWhen::TimerExpired: valid=checked.timer(key)!=nullptr; break;
            case OutcomeWhen::ObjectiveCompleted:
            case OutcomeWhen::ObjectiveFailed:
                for (const auto& goal:d.objectives) valid|=missionKey(goal.id)==key;
                break;
            case OutcomeWhen::AllRequiredCompleted:
            case OutcomeWhen::AnyRequiredFailed:
                for (const auto& goal:d.objectives) valid|=!goal.optional && key.empty();
                break;
            case OutcomeWhen::EntityLost:
                for (const auto& slot:d.slots) {
                    valid|=missionKey(slot.starter)==key;
                    for (const auto& item:slot.additions) valid|=missionKey(item.id)==key;
                }
                break;
        }
        bool target=false;
        if (rule.result==MissionResult::Victory) {
            for (const auto& slot:d.slots) target|=!slot.passive && missionKey(slot.id)==missionKey(rule.winner);
        } else target=(rule.result==MissionResult::Defeat || rule.result==MissionResult::Draw) && rule.winner.empty();
        if (!missionName(rule.id) || !outcomeIds.insert(missionKey(rule.id)).second || !valid || !target ||
            (rule.when!=OutcomeWhen::VariableEquals && !rule.value.empty())) return "Invalid outcome rule: "+rule.id;
    }
    MissionActions actions;
    if (!d.groups.empty() || !d.triggers.empty()) {
        if (d.schema!=2) return "Mission actions require schema 2";
        const auto invalid=actions.configure(d.slots,d.groups,model);
        if (!invalid.empty()) return invalid;
    }
    if (!d.triggers.empty()) {
        MissionTriggers rules;
        std::set<std::string> regionIds,objectiveIds;
        for (const auto& region:d.regions) regionIds.insert(missionKey(region.id));
        for (const auto& goal:d.objectives) objectiveIds.insert(missionKey(goal.id));
        const auto invalid=rules.configure(d.triggers,checked,regionIds,objectiveIds,
            [&](const TriggerAction& a){ return actions.valid(a,model); });
        if (!invalid.empty()) return invalid;
        if (triggers) *triggers=std::move(rules);
    }
    if (gameplay) *gameplay=std::move(actions);
    if (initial) *initial=std::move(checked);
    if (regions) *regions=std::move(volumes);
    if (goals) *goals=std::move(graph);
    return {};
}

class MissionRuntime {
    friend class SimulationArchive;
    MissionDefinition data;
    Id epoch=0;
    std::vector<int> players;
    std::map<std::string,Id> bindings;
    bool deployed=false;
    MissionState fields;
    MissionTriggers rules;
    MissionActions gameplay;
    std::vector<RegionCrossing> deferred;
    MissionObjectives objectives;
    MissionRegions volumes;

    // Build a fresh first tick off to the side. No balances or entities escape on failure.
    bool deploy(Model& model,const std::vector<int>& owners) {
        if (model.time() || model.queued() || !model.state().empty()) return false;
        Model draft=model;
        draft.waitingForRoster=false;
        draft.traceMotion=!data.regions.empty();
        if (draft.catalogAI) {
            if (!data.headquartersMatch || owners.size()!=2 || data.slots[0].passive || !data.slots[1].passive)
                return false;
            draft.aiSeat=owners[1];
            draft.views.clear();
            for (int owner:owners) draft.views.try_emplace(owner);
        }
        std::vector<MissionPlacement> placements;
        for (size_t i=0;i<data.slots.size();++i) {
            const auto& slot=data.slots[i];
            if (!draft.openCatalogPlayer(owners[i],slot.resources)) return false;
            const auto first=placements.size();
            placements.push_back({slot.starter,slot.type,slot.position});
            placements.insert(placements.end(),slot.additions.begin(),slot.additions.end());
            for (size_t j=first;j<placements.size();++j) {
                const auto& item=placements[j];
                if (!draft.submit({Action::SpawnAt,owners[i],item.type,0,{item.position,{}}})) return false;
            }
        }
        if (data.headquartersMatch && !draft.startMatch(data.slots.front().type)) return false;
        draft.runTick();
        if (draft.entities.size()!=placements.size() || (data.headquartersMatch && !draft.outcome().started)) return false;
        // Initial spawn commands are the only commands on this tick. Bind their actual IDs in creation order.
        size_t index=0;
        for (auto& pair:draft.entities) {
            const auto& item=placements[index++];
            bindings.emplace(missionKey(item.id),pair.first);
            auto& unit=pair.second;
            if (item.stock) unit.harvest.remaining=item.stock;
            const int work=draft.definition(unit.key)->buildWork;
            if (work) unit.site={0,work,work};
            if (data.headquartersMatch && !work && unit.key==data.slots.front().type)
                draft.terrain.push_back(Model::footprint(item.position,145));
        }
        draft.rebuildNavigation();
        if (!data.outcomes.empty()) {
            auto& result=draft.outcomeState;
            result.missionControlled=true;
            result.started=draft.time();
            for (size_t i=0;i<owners.size();++i)
                if (!data.slots[i].passive) result.players.insert(owners[i]);
            draft.events.push_back({draft.time(),Result::MatchStarted,0,-1});
        }
        model=std::move(draft);
        deployed=true;
        return true;
    }
public:
    // Evaluate once after trigger commits. Equal priorities preserve authored order.
    bool resolveMissionOutcome(Model& model,const std::vector<Expiration>& expired) {
        auto& state=model.outcomeState;
        if (!deployed || data.outcomes.empty() || !state.missionControlled || state.ended) return false;
        const auto tick=elapsed(model.time());
        const OutcomeRule* best=nullptr;
        for (const auto& rule:data.outcomes) {
            if (best && best->priority>=rule.priority) continue;
            const auto key=missionKey(rule.source);
            bool hit=false;
            switch (rule.when) {
                case OutcomeWhen::VariableEquals: {
                    MissionValue rhs;
                    hit=fields.literal(key,rule.value,rhs) && valueText(*fields.variable(key))==valueText(rhs);
                    break;
                }
                case OutcomeWhen::TimerExpired:
                    for (const auto& e:expired) hit|=e.tick==tick && missionKey(e.id)==key;
                    break;
                case OutcomeWhen::EntityLost: hit=!model.state().count(resolve(key)); break;
                case OutcomeWhen::ObjectiveCompleted:
                case OutcomeWhen::ObjectiveFailed:
                    for (size_t i=0;i<data.objectives.size();++i)
                        if (missionKey(data.objectives[i].id)==key)
                            hit=objective(i).phase==(rule.when==OutcomeWhen::ObjectiveCompleted ?
                                ObjectivePhase::Completed : ObjectivePhase::Failed);
                    break;
                case OutcomeWhen::AllRequiredCompleted:
                case OutcomeWhen::AnyRequiredFailed: {
                    const bool all=rule.when==OutcomeWhen::AllRequiredCompleted;
                    hit=all;
                    for (size_t i=0;i<data.objectives.size();++i)
                        if (!data.objectives[i].optional && (all ? objective(i).phase!=ObjectivePhase::Completed :
                            objective(i).phase==ObjectivePhase::Failed)) { hit=!all; break; }
                    break;
                }
            }
            if (hit) best=&rule;
        }
        if (!best) return false;
        state.rule=best->id;
        state.ended=model.time();
        if (best->result==MissionResult::Victory)
            for (size_t i=0;i<data.slots.size();++i)
                if (missionKey(data.slots[i].id)==missionKey(best->winner)) state.winner=owner(i);
        if (best->result!=MissionResult::Draw) {
            for (int player:state.players) if (player!=state.winner) {
                state.defeated.insert(player);
                model.events.push_back({state.ended,Result::Defeated,0,player});
            }
        }
        if (best->result!=MissionResult::Defeat)
            model.events.push_back({state.ended,state.winner<0 ? Result::Draw : Result::Victory,0,state.winner});
        model.ledger.finish();
        fields.freeze();
        rules.finish(tick);
        deferred.clear();
        return true;
    }
    const MissionTriggers& triggers() const { return rules; }
    const MissionActions& actions() const { return gameplay; }
    bool advanceTriggers(Model& model,const std::vector<Expiration>& expired) {
        if (!deployed || data.triggers.empty()) return false;
        const auto tick=elapsed(model.time());
        const auto before=model.motion.size();
        const bool advanced=rules.advance(tick,model.outcome().ended!=0,data.triggers,fields,[&](auto dispatch) {
            gameplay.beginTick();
            for (const auto& e:deferred)
                if (!dispatch(e.entered?TriggerEvent::Enter:TriggerEvent::Exit,data.regions[e.region].id)) return;
            if (tick==1 && !dispatch(TriggerEvent::Start,"")) return;
            for (const auto& e:volumes.events())
                if (e.tick==tick && !dispatch(e.entered?TriggerEvent::Enter:TriggerEvent::Exit,data.regions[e.region].id)) return;
            for (size_t i=0;i<data.objectives.size();++i) {
                const auto& p=objectives.at(i);
                if (p.changed!=tick) continue;
                if (p.phase==ObjectivePhase::Completed && !dispatch(TriggerEvent::Completed,data.objectives[i].id)) return;
                if (p.phase==ObjectivePhase::Failed && !dispatch(TriggerEvent::Failed,data.objectives[i].id)) return;
            }
            for (const auto& e:expired)
                if (e.tick==tick && !dispatch(TriggerEvent::Expired,e.id)) return;
        },[&](const std::vector<TriggerAction>& list){return gameplay.execute(list,model,players,bindings);});
        if (advanced) {
            deferred.clear();
            if (model.motion.size()>before) {
                const auto offset=volumes.events().size();
                volumes.append(players,model.motion,before);
                deferred.assign(volumes.events().begin()+offset,volumes.events().end());
            }
        }
        return advanced;
    }
    const MissionRegions& regions() const { return volumes; }
    bool advanceRegions(const Model& model) {
        return deployed && volumes.advance(elapsed(model.time()),players,model.motion);
    }
    const ObjectiveProgress& objective(size_t i) const { return objectives.at(i); }
    void advanceObjectives(const Model& model) {
        if (deployed) objectives.advance(elapsed(model.time()),data.objectives,players,model.events);
    }
    // Shared by live authority ticks and detached command-history verification.
    struct TickSummary {
        bool regions=false,triggers=false,finished=false;
        size_t beforeTriggers=0;
        std::vector<Expiration> expired;
    };
    TickSummary advanceTick(Model& model) {
        TickSummary result;
        if (waiting()) return result;
        result.regions=!data.regions.empty() && advanceRegions(model);
        result.beforeTriggers=regions().events().size();
        if (!data.objectives.empty()) advanceObjectives(model);
        if (!fields.empty() || !data.triggers.empty() || !data.outcomes.empty()) {
            result.expired=fields.advance(elapsed(model.time()),model.outcome().ended!=0);
            result.triggers=advanceTriggers(model,result.expired);
            result.finished=resolveMissionOutcome(model,result.expired);
        }
        return result;
    }
    bool active() const { return !data.id.empty(); }
    const MissionDefinition& definition() const { return data; }
    MissionState& state() { return fields; }
    const MissionState& state() const { return fields; }
    // Project current state only. Never dispatch events or grant rewards on reads.
    template<class GoalVisitor,class FieldVisitor>
    void visitView(int player,GoalVisitor goal,FieldVisitor field) const {
        if (!deployed) return;
        std::string seat;
        for (size_t i=0;i<data.slots.size();++i)
            if (!data.slots[i].passive && player>=0 && owner(i)==player) seat=data.slots[i].id;
        for (size_t i=0;i<data.objectives.size();++i) {
            const auto& spec=data.objectives[i];
            if (spec.visibility!=Audience::Public &&
                !(spec.visibility==Audience::Owner && missionKey(spec.slot)==missionKey(seat))) continue;
            const auto& progress=objective(i);
            goal(spec,progress,spec.marked && progress.phase==ObjectivePhase::Active);
        }
        fields.visit(true,"",seat,false,field);
        fields.visit(false,"",seat,false,field);
    }
    size_t occupied() const {
        return players.size()-std::count(players.begin(),players.end(),-1);
    }
    bool waiting() const { return active() && data.schema==2 && !deployed; }
    int owner(size_t index) const { return index<players.size() ? players[index] : -1; }
    const auto& namedEntities() const { return bindings; }
    Id resolve(const std::string& name) const {
        const auto it=bindings.find(missionKey(name));
        return it==bindings.end() ? 0 : it->second;
    }
    Id elapsed(Id now) const { return active() && now>=epoch ? now-epoch : 0; }
    std::string initialize(const MissionDefinition& input,Model& model,const std::string& map) {
        if (active()) return "Mission already initialized";
        MissionState initial;
        const auto problem=validateMission(input,model,map,&initial,&objectives,&volumes,&rules,&gameplay);
        if (!problem.empty()) return problem;
        if (input.schema==2) {
            if (!model.ready || model.time() || model.queued() || model.waitingForRoster ||
                model.economy().caps().empty() || model.expectedPlayers || model.startRequested) return "Roster requires a fresh configured model";
            model.waitingForRoster=true;
            for (const auto& slot:input.slots)
                players.push_back(slot.passive ? std::numeric_limits<int>::max()-static_cast<int>(players.size()) : -1);
        }
        fields=std::move(initial);
        data=input;
        epoch=model.time();
        return {};
    }
    const MissionSlot* admit(int player,Model& model,const std::string& seat={}) {
        if (!active() || player<0 || occupied()>=data.slots.size() || model.outcome().started ||
            std::find(players.begin(),players.end(),player)!=players.end()) return nullptr;
        if (data.schema==2) {
            size_t index=0;
            for (;index<players.size();++index)
                if (players[index]==-1 && (seat.empty() || missionKey(data.slots[index].id)==missionKey(seat))) break;
            if (index==players.size()) return nullptr;
            auto owners=players;
            owners[index]=player;
            if (std::find(owners.begin(),owners.end(),-1)==owners.end() && !deploy(model,owners)) return nullptr;
            players.swap(owners);
            return &data.slots[index];
        }
        const auto& slot=data.slots[players.size()];
        if (!model.submit({Action::SpawnAt,player,slot.type,0,{slot.position,{}}})) return nullptr;
        players.push_back(player);
        return &slot;
    }
};
}
