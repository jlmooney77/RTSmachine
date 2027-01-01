#pragma once
#include "RTSMissionState.h"
#include <limits>
#include <functional>
#include "RTSSpatial.h"

namespace rts {
enum class TriggerEvent { Start, Enter, Exit, Completed, Failed, Expired };
enum class TriggerCompare { Equal, NotEqual, AtLeast, AtMost };
enum class TriggerOp { Set, Add, StartTimer, StopTimer, ResetTimer, SpawnGroup, Move, QueueMove, Stop, AdjustResource, Notify, Attack };
struct TriggerCondition {
    std::string variable;
    TriggerCompare comparison;
    std::string value;
};
struct TriggerAction {
    TriggerOp op;
    std::string target,value;
    Vector3 destination{};
    int resource=0;
    bool gameplay() const { return op>=TriggerOp::SpawnGroup; }
};
struct TriggerSpec {
    std::string id;
    TriggerEvent event=TriggerEvent::Start;
    std::string source{};
    bool once=true;
    int delay=0;
    std::vector<TriggerCondition> conditions{};
    std::vector<TriggerAction> actions{};
};
struct TriggerStatus {
    std::uint64_t fired=0,pending=0,skipped=0,errors=0;
    bool claimed=false;
};
struct TriggerTrace {
    size_t rule;
    std::uint64_t tick,due;
    std::string result;
};

class MissionTriggers {
    friend class SimulationArchive;
    using Gameplay=std::function<std::string(const std::vector<TriggerAction>&)>;
    using Tick=std::uint64_t;
    using Key=std::pair<TriggerEvent,std::string>;
    std::map<Key,std::vector<size_t>> listeners;
    std::vector<TriggerStatus> statuses;
    std::multimap<Tick,size_t> queue;
    std::vector<TriggerTrace> traces;
    Tick last=0;
    bool frozen=false;

    static bool numeric(const MissionValue& v) {
        return std::holds_alternative<std::int32_t>(v) || std::holds_alternative<FixedValue>(v);
    }
    static std::int32_t number(const MissionValue& v) {
        if (auto n=std::get_if<std::int32_t>(&v)) return *n;
        return std::get<FixedValue>(v).thousandths;
    }
    static bool matches(const TriggerCondition& c,const MissionState& state) {
        MissionValue rhs;
        if (!state.literal(c.variable,c.value,rhs)) return false;
        const auto& lhs=*state.variable(c.variable);
        switch (c.comparison) {
            case TriggerCompare::Equal: return valueText(lhs)==valueText(rhs);
            case TriggerCompare::NotEqual: return valueText(lhs)!=valueText(rhs);
            case TriggerCompare::AtLeast: return number(lhs)>=number(rhs);
            case TriggerCompare::AtMost: return number(lhs)<=number(rhs);
        }
        return false;
    }
    static bool apply(const TriggerAction& a,MissionState& state) {
        std::int32_t duration=0;
        switch (a.op) {
            case TriggerOp::Set: return state.set(a.target,a.value);
            case TriggerOp::Add: return state.set(a.target,a.value,true);
            case TriggerOp::StartTimer:
                return missionNumber(a.value,false,duration) && state.control(a.target,TimerAction::Start,duration);
            case TriggerOp::StopTimer: return state.control(a.target,TimerAction::Stop);
            case TriggerOp::ResetTimer: return state.control(a.target,TimerAction::Reset);
            default: return false;
        }
        return false;
    }
    void fail(size_t index,const std::string& reason) {
        ++statuses[index].errors;
        traces.push_back({index,last,0,reason});
    }
    void execute(size_t index,const TriggerSpec& spec,MissionState& state,const Gameplay& gameplay) {
        // Publish a complete action list or leave all fields unchanged.
        auto draft=state;
        bool external=false;
        for (size_t i=0;i<spec.actions.size();++i) {
            if (spec.actions[i].gameplay()) { external=true; continue; }
            if (!apply(spec.actions[i],draft)) {
                fail(index,"action-"+std::to_string(i+1)+"-rejected");
                return;
            }
        }
        if (external) {
            const auto error=gameplay ? gameplay(spec.actions) : "no-gameplay-context";
            if (!error.empty()) { fail(index,error); return; }
        }
        state=std::move(draft);
        ++statuses[index].fired;
        traces.push_back({index,last,0,"fired"});
    }
public:
    static constexpr size_t limit=256;
    const auto& trace() const { return traces; }
    const TriggerStatus& at(size_t index) const { return statuses.at(index); }

    std::string configure(const std::vector<TriggerSpec>& rules,const MissionState& state,
                          const std::set<std::string>& regions,const std::set<std::string>& objectives,
                          const std::function<bool(const TriggerAction&)>& validateGameplay={}) {
        if (rules.size()>64) return "Maximum 64 mission triggers";
        MissionTriggers draft;
        draft.statuses.resize(rules.size());
        std::set<std::string> ids;
        for (size_t i=0;i<rules.size();++i) {
            const auto& rule=rules[i];
            const auto prefix="Trigger "+rule.id+": ";
            if (!missionName(rule.id) || !ids.insert(missionKey(rule.id)).second)
                return prefix+"invalid or duplicate ID";
            if (rule.delay<0 || rule.conditions.size()>8 || rule.actions.empty() || rule.actions.size()>8)
                return prefix+"expected nonnegative delay, 0-8 conditions and 1-8 actions";
            const auto key=missionKey(rule.source);
            bool valid=false;
            switch (rule.event) {
                case TriggerEvent::Start: valid=key.empty(); break;
                case TriggerEvent::Enter: case TriggerEvent::Exit: valid=regions.count(key)!=0; break;
                case TriggerEvent::Completed: case TriggerEvent::Failed: valid=objectives.count(key)!=0; break;
                case TriggerEvent::Expired: valid=state.timer(key)!=nullptr; break;
            }
            if (!valid) return prefix+"invalid event source "+rule.source;
            for (const auto& c:rule.conditions) {
                MissionValue value;
                if (!state.literal(c.variable,c.value,value) ||
                    (c.comparison!=TriggerCompare::Equal && c.comparison!=TriggerCompare::NotEqual &&
                     (!(c.comparison==TriggerCompare::AtLeast || c.comparison==TriggerCompare::AtMost) || !numeric(value))))
                    return prefix+"invalid condition on "+c.variable;
            }
            for (const auto& a:rule.actions) {
                MissionValue value;
                std::int32_t duration=0;
                valid=false;
                switch (a.op) {
                    case TriggerOp::Set: case TriggerOp::Add:
                        valid=state.literal(a.target,a.value,value) && (a.op==TriggerOp::Set || numeric(value));
                        break;
                    case TriggerOp::StartTimer:
                        valid=state.timer(a.target) && missionNumber(a.value,false,duration) && duration>0;
                        break;
                    case TriggerOp::StopTimer: case TriggerOp::ResetTimer:
                        valid=state.timer(a.target) && a.value.empty();
                        break;
                    default: valid=validateGameplay && validateGameplay(a); break;
                }
                if (!valid) return prefix+"invalid action on "+a.target;
            }
            draft.listeners[{rule.event,key}].push_back(i);
        }
        *this=std::move(draft);
        return {};
    }

    void finish(Tick tick) {
        frozen=true;
        for (const auto& job:queue) {
            --statuses[job.second].pending;
            traces.push_back({job.second,tick,job.first,"cancelled"});
        }
        queue.clear();
    }

    // The producer stops at the first exhausted budget. No recursive dispatch.
    template<class Producer>
    bool advance(Tick tick,bool terminal,const std::vector<TriggerSpec>& rules,MissionState& state,Producer produce,const Gameplay& gameplay={}) {
        if (frozen || tick<=last || rules.empty()) return false;
        last=tick;
        traces.clear();
        if (terminal) {
            finish(tick);
            return true;
        }
        while (!queue.empty() && queue.begin()->first<=tick) {
            const size_t index=queue.begin()->second;
            queue.erase(queue.begin());
            --statuses[index].pending;
            execute(index,rules[index],state,gameplay);
        }
        size_t budget=limit;
        produce([&](TriggerEvent event,const std::string& source) {
            const auto it=listeners.find({event,missionKey(source)});
            if (it==listeners.end()) return true;
            for (auto index:it->second) {
                const auto& rule=rules[index];
                auto& status=statuses[index];
                if (rule.once && status.claimed) continue;
                if (!budget) { fail(index,"tick-limit"); return false; }
                --budget;
                if (!std::all_of(rule.conditions.begin(),rule.conditions.end(),
                    [&](const TriggerCondition& c){ return matches(c,state); })) {
                    ++status.skipped;
                    traces.push_back({index,tick,0,"skipped"});
                    continue;
                }
                if (rule.delay) {
                    if (queue.size()>=limit) { fail(index,"queue-full"); continue; }
                    const auto delay=static_cast<Tick>(rule.delay);
                    if (tick>std::numeric_limits<Tick>::max()-delay) { fail(index,"delay-overflow"); continue; }
                    queue.emplace(tick+delay,index);
                    ++status.pending;
                    traces.push_back({index,tick,tick+delay,"scheduled"});
                } else execute(index,rule,state,gameplay);
                status.claimed=true;
            }
            return true;
        });
        return true;
    }
};
}
