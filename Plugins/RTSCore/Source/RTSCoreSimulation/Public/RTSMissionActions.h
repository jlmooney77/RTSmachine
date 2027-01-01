#pragma once
#include "RTSMissionTriggers.h"
#include "RTSModel.h"

namespace rts {
struct GroupMember {
    int type=0;
    Vector3 position{};
};
struct MissionGroup {
    std::string id,slot;
    std::vector<GroupMember> members;
};
struct MissionNotice {
    int player;
    std::string text; // Empty means refresh the balance only.
};

class MissionActions {
    friend class SimulationArchive;
    using Groups=std::map<std::string,std::vector<Id>>;
    std::map<std::string,size_t> seats;
    std::map<std::string,MissionGroup> specs;
    std::map<std::string,int> roster;
    std::map<std::string,size_t> owners;
    std::set<size_t> passive;
    Groups waves;
    std::vector<MissionNotice> notices;
    size_t attempts=0;

    static Vector3 point(Vector3 origin,const MissionGroup& group,size_t index) {
        const auto& first=group.members.front().position;
        const auto& p=group.members[index].position;
        return {origin.x+(p.x-first.x),origin.y+(p.y-first.y),origin.z+(p.z-first.z)};
    }
    static bool blocked(const Model& model,Vector3 p) {
        if (!model.navigation.clear(p,p)) return true;
        const double gap=std::max(150.,model.clearance());
        for (const auto& pair:model.entities) {
            const auto& other=pair.second;
            const auto& type=model.types.at(other.key);
            const auto& q=other.transform.position;
            const double radius=type.spatial.stationary ? (type.halfWidth ? type.halfWidth : 120.) : 0.;
            if (std::abs(q.x-p.x)<=gap+radius && std::abs(q.y-p.y)<=gap+radius &&
                (radius || std::abs(q.z-p.z)<=gap)) return true;
        }
        return false;
    }
    std::string apply(const TriggerAction& a,Model& model,Groups& groups,std::vector<MissionNotice>& out,
                      const std::vector<int>& players,const std::map<std::string,Id>& bindings) const {
        const auto key=missionKey(a.target);
        if (a.op==TriggerOp::Attack) {
            if (!model.systems().combat) return "combat-disabled";
            // Only authored roster IDs can issue this order. Passive seats never gain client permissions.
            const auto attacker=bindings.find(key),victim=bindings.find(missionKey(a.value));
            if (attacker==bindings.end() || victim==bindings.end() || !model.entities.count(attacker->second) ||
                !model.entities.count(victim->second)) return "missing-combatant";
            const auto seat=owners.at(key);
            const int player=players.at(seat);
            if (model.outcome().ended || (!model.canPlay(player) &&
                !(model.outcome().missionControlled && passive.count(seat)))) return "inactive-slot";
            model.apply({Action::Attack,player,0,attacker->second,{},false,0,victim->second});
            return model.events.back().result==Result::Attacking ? "" : "attack-rejected";
        }
        if (a.op==TriggerOp::Notify || a.op==TriggerOp::AdjustResource) {
            const int player=players.at(seats.at(key));
            if (a.op==TriggerOp::Notify) out.push_back({player,a.value});
            else {
                std::int32_t amount=0;
                if (!model.canPlay(player) || !missionNumber(a.value,false,amount) ||
                    !model.economy().adjust(player,a.resource,amount)) return "balance-rejected";
                out.push_back({player,{}});
            }
            return {};
        }
        const auto spec=specs.find(key);
        if (a.op==TriggerOp::SpawnGroup) {
            const auto& group=spec->second;
            const int player=players.at(seats.at(missionKey(group.slot)));
            if (!model.canPlay(player)) return "inactive-slot";
            auto& ids=groups[key];
            for (Id id:ids) if (model.entities.count(id)) return "group-active";
            ids.clear();
            for (const auto& member:group.members) {
                if (blocked(model,member.position)) return "spawn-blocked";
                model.apply({Action::SpawnAt,player,member.type,0,{member.position,{}}});
                if (model.events.back().result!=Result::Created) return "spawn-rejected";
                ids.push_back(model.events.back().id);
            }
            return {};
        }
        std::vector<Id> ids;
        if (spec!=specs.end()) ids=groups[key];
        else ids.push_back(bindings.at(key));
        bool ordered=false;
        for (size_t i=0;i<ids.size();++i) {
            const auto it=model.entities.find(ids[i]);
            if (it==model.entities.end()) continue;
            const int player=it->second.owner;
            if (!model.canPlay(player)) return "inactive-slot";
            const auto dest=spec==specs.end() ? a.destination : point(a.destination,spec->second,i);
            const auto order=a.op==TriggerOp::Stop ? Action::Stop :
                a.op==TriggerOp::QueueMove ? Action::AppendMove : Action::Move;
            model.apply({order,player,0,ids[i],{dest,{}}});
            const auto result=model.events.back().result;
            if (result!=Result::Moving && result!=Result::Queued && result!=Result::Stopped)
                return "order-rejected";
            ordered=true;
        }
        return ordered ? "" : "no-live-target";
    }
public:
    template<class Slots>
    std::string configure(const Slots& slots,const std::vector<MissionGroup>& groups,const Model& model) {
        if (groups.size()>32) return "Maximum 32 mission groups";
        for (size_t i=0;i<slots.size();++i) {
            seats.emplace(missionKey(slots[i].id),i);
            roster.emplace(missionKey(slots[i].starter),slots[i].type);
            owners.emplace(missionKey(slots[i].starter),i);
            if (slots[i].passive) passive.insert(i);
            for (const auto& item:slots[i].additions) {
                roster.emplace(missionKey(item.id),item.type);
                owners.emplace(missionKey(item.id),i);
            }
        }
        for (const auto& group:groups) {
            const auto key=missionKey(group.id);
            if (!missionName(group.id) || seats.count(key) || roster.count(key) || !seats.count(missionKey(group.slot)) ||
                group.members.empty() || group.members.size()>16 || !specs.emplace(key,group).second)
                return "Invalid mission group: "+group.id;
            for (size_t i=0;i<group.members.size();++i) {
                const auto& member=group.members[i];
                const auto* type=model.definition(member.type);
                if (!type || !type->supports(Capability::Move) || type->lifetime || type->depositKey ||
                    !model.bounds().contains(member.position) || !type->spatial.allows(member.position))
                    return "Invalid group member: "+group.id;
                for (size_t j=0;j<i;++j) {
                    const auto& p=member.position;
                    const auto& q=group.members[j].position;
                    const double gap=std::max(150.,model.clearance());
                    if (std::abs(p.x-q.x)<=gap && std::abs(p.y-q.y)<=gap && std::abs(p.z-q.z)<=gap)
                        return "Group members overlap: "+group.id;
                }
            }
        }
        return {};
    }
    bool valid(const TriggerAction& a,const Model& model) const {
        const auto key=missionKey(a.target);
        if (a.op==TriggerOp::Attack) {
            if (!model.systems().combat) return false;
            const auto victim=missionKey(a.value);
            if (!roster.count(key) || !roster.count(victim) || owners.at(key)==owners.at(victim)) return false;
            const auto* unit=model.definition(roster.at(key));
            const auto* enemy=model.definition(roster.at(victim));
            return unit && unit->supports(Capability::Attack) && enemy && !enemy->depositKey;
        }
        if (a.op==TriggerOp::Notify)
            return seats.count(key) && a.value.size()<=160 && a.value.find_first_not_of(" ")!=std::string::npos &&
                std::none_of(a.value.begin(),a.value.end(),[](unsigned char c){return c<32 || c==127;});
        if (a.op==TriggerOp::AdjustResource) {
            std::int32_t amount=0;
            return seats.count(key) && model.economy().caps().count(a.resource) &&
                missionNumber(a.value,false,amount) && amount!=0;
        }
        const auto spec=specs.find(key);
        if (a.op==TriggerOp::SpawnGroup) return spec!=specs.end();
        if (a.op!=TriggerOp::Move && a.op!=TriggerOp::QueueMove && a.op!=TriggerOp::Stop) return false;
        auto allowed=[&](int type,Vector3 p) {
            const auto* def=model.definition(type);
            return def && def->supports(Capability::Move) && (a.op==TriggerOp::Stop ||
                (model.bounds().contains(p) && def->spatial.allows(p)));
        };
        if (spec==specs.end()) return roster.count(key) && allowed(roster.at(key),a.destination);
        const auto& group=spec->second;
        for (size_t i=0;i<group.members.size();++i)
            if (!allowed(group.members[i].type,point(a.destination,group,i))) return false;
        return true;
    }
    void beginTick() { attempts=0; notices.clear(); }
    const auto& messages() const { return notices; }
    const auto& groups() const { return waves; }
    std::string execute(const std::vector<TriggerAction>& list,Model& model,const std::vector<int>& players,
                        const std::map<std::string,Id>& bindings) {
        if (++attempts>16) return "gameplay-limit";
        Model draft=model;
        auto groups=waves;
        std::vector<MissionNotice> out;
        for (size_t i=0;i<list.size();++i) {
            if (!list[i].gameplay()) continue;
            const auto error=apply(list[i],draft,groups,out,players,bindings);
            if (!error.empty()) return "action-"+std::to_string(i+1)+"-"+error;
        }
        model=std::move(draft);
        waves=std::move(groups);
        notices.insert(notices.end(),out.begin(),out.end());
        return {};
    }
};
}
