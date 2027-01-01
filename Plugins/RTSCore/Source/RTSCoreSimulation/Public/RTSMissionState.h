#pragma once
#include <algorithm>
#include <cstdint>
#include <utility>
#include <map>
#include <set>
#include <string>
#include <variant>
#include <vector>

namespace rts {
inline bool missionName(const std::string& id) {
    const auto letter=[](char c){ return (c>='a' && c<='z') || (c>='A' && c<='Z'); };
    if (id.empty() || id.size()>64 || !letter(id[0])) return false;
    for (char c:id) if (!letter(c) && !(c>='0' && c<='9') && c!='_') return false;
    return true;
}

// Match Unreal's case-insensitive identifier semantics for the ASCII schema.
inline std::string missionKey(std::string name) {
    for (char& c:name) if (c>='A' && c<='Z') c+=('a'-'A');
    return name;
}

enum class ValueKind { Boolean, Integer, Fixed, Name, Entity, Player };
enum class Audience { Public, Owner, Server };

struct StateField {
    std::string id;
    Audience visibility=Audience::Public;
    std::string slot{};
};
struct VariableSpec {
    StateField field;
    ValueKind kind;
    std::string initial;
};
struct TimerSpec {
    StateField field;
    int duration=0;
    bool repeat=false, autoStart=false;
};
struct FixedValue { std::int32_t thousandths=0; };
struct EntityRef { std::string key; };
struct PlayerRef { std::string key; };
using MissionValue=std::variant<bool,std::int32_t,FixedValue,std::string,EntityRef,PlayerRef>;
enum class TimerPhase { Stopped, Running, Paused, Expired };
enum class TimerAction { Start, Stop, Pause, Resume, Reset };
struct Countdown {
    TimerPhase phase=TimerPhase::Stopped;
    int remaining=0,period=0;
    std::uint64_t fires=0;
};
struct Expiration {
    std::string id;
    std::uint64_t tick,occurrence;
};

// Parse decimal text without floating point, locale dependencies or exceptions.
inline bool missionNumber(const std::string& text,bool fixed,std::int32_t& result) {
    if (text.empty() || text.size()>32) return false;
    const bool negative=text.front()=='-';
    size_t i=negative ? 1 : 0;
    if (i==text.size() || text[i]=='.') return false;
    std::int64_t magnitude=0;
    int decimals=-1;
    for (;i<text.size();++i) {
        const char c=text[i];
        if (fixed && c=='.' && decimals<0) { decimals=0; continue; }
        if (c<'0' || c>'9' || decimals==3) return false;
        if (decimals>=0) ++decimals;
        magnitude=magnitude*10+(c-'0');
        if (magnitude>2147483648LL) return false;
    }
    if (decimals==0) return false;
    if (fixed) for (int n=std::max(0,decimals);n<3;++n) magnitude*=10;
    if (magnitude>(negative?2147483648LL:2147483647LL)) return false;
    result=static_cast<std::int32_t>(negative?-magnitude:magnitude);
    return true;
}

inline std::string valueText(const MissionValue& value) {
    if (auto v=std::get_if<bool>(&value)) return *v?"true":"false";
    if (auto v=std::get_if<std::int32_t>(&value)) return std::to_string(*v);
    if (auto v=std::get_if<FixedValue>(&value)) {
        std::int64_t n=v->thousandths;
        const bool negative=n<0;
        if (negative) n=-n;
        return (negative?"-":"")+std::to_string(n/1000)+"."+std::to_string(1000+n%1000).substr(1);
    }
    if (auto v=std::get_if<std::string>(&value)) return *v;
    if (auto v=std::get_if<EntityRef>(&value)) return v->key;
    return std::get<PlayerRef>(value).key;
}

class MissionState {
    friend class SimulationArchive;
    struct Variable { VariableSpec spec; MissionValue value; };
    struct Timer { TimerSpec spec; Countdown clock; };
    std::map<std::string,Variable> variables;
    std::map<std::string,Timer> timers;
    std::set<std::string> slots,entities;
    std::uint64_t lastTick=0;
    bool frozen=false;

    bool parse(ValueKind kind,const std::string& text,MissionValue& out) const {
        std::int32_t n=0;
        switch (kind) {
        case ValueKind::Boolean:
            if (missionKey(text)!="true" && missionKey(text)!="false") return false;
            out=missionKey(text)=="true"; return true;
        case ValueKind::Integer:
            if (!missionNumber(text,false,n)) return false;
            out=n; return true;
        case ValueKind::Fixed:
            if (!missionNumber(text,true,n)) return false;
            out=FixedValue{n}; return true;
        case ValueKind::Name:
            if (!missionName(text)) return false;
            out=text; return true;
        case ValueKind::Entity:
            if (!entities.count(missionKey(text))) return false;
            out=EntityRef{missionKey(text)}; return true;
        case ValueKind::Player:
            if (!slots.count(missionKey(text))) return false;
            out=PlayerRef{missionKey(text)}; return true;
        }
        return false;
    }
public:
    std::string configure(const std::vector<VariableSpec>& values,const std::vector<TimerSpec>& clocks,
                          const std::set<std::string>& seats,const std::set<std::string>& objects) {
        if (values.size()>64 || clocks.size()>32) return "Mission state exceeds 64 variables or 32 timers";
        MissionState draft;
        draft.slots=seats;
        draft.entities=objects;
        std::set<std::string> used;
        auto valid=[&](const StateField& field) {
            return missionName(field.id) && used.insert(missionKey(field.id)).second &&
                (field.slot.empty() || seats.count(missionKey(field.slot))) &&
                (field.visibility==Audience::Public || field.visibility==Audience::Server ||
                    (field.visibility==Audience::Owner && !field.slot.empty()));
        };
        for (const auto& spec:values) {
            MissionValue value;
            if (!valid(spec.field) || !draft.parse(spec.kind,spec.initial,value))
                return "Invalid mission variable: "+spec.field.id;
            draft.variables.emplace(missionKey(spec.field.id),Variable{spec,value});
        }
        for (const auto& spec:clocks) {
            if (!valid(spec.field) || spec.duration<=0) return "Invalid mission timer: "+spec.field.id;
            draft.timers.emplace(missionKey(spec.field.id),Timer{spec,
                {spec.autoStart?TimerPhase::Running:TimerPhase::Stopped,spec.duration,spec.duration,0}});
        }
        *this=std::move(draft);
        return {};
    }
    void freeze() { frozen=true; }
    bool empty() const { return variables.empty() && timers.empty(); }
    bool literal(const std::string& id,const std::string& text,MissionValue& value) const {
        const auto it=variables.find(missionKey(id));
        return it!=variables.end() && parse(it->second.spec.kind,text,value);
    }
    const MissionValue* variable(const std::string& id) const {
        const auto it=variables.find(missionKey(id));
        return it==variables.end()?nullptr:&it->second.value;
    }
    const Countdown* timer(const std::string& id) const {
        const auto it=timers.find(missionKey(id));
        return it==timers.end()?nullptr:&it->second.clock;
    }
    bool set(const std::string& id,const std::string& text,bool add=false) {
        auto it=variables.find(missionKey(id));
        if (frozen || it==variables.end()) return false;
        auto& v=it->second;
        MissionValue next;
        if (!parse(v.spec.kind,text,next)) return false;
        if (add) {
            const bool fixed=v.spec.kind==ValueKind::Fixed;
            if (!fixed && v.spec.kind!=ValueKind::Integer) return false;
            auto number=[fixed](const MissionValue& a)->std::int64_t {
                return fixed?std::get<FixedValue>(a).thousandths:std::get<std::int32_t>(a);
            };
            const auto sum=number(v.value)+number(next);
            if (sum<-2147483648LL || sum>2147483647LL) return false;
            if (fixed) next=FixedValue{static_cast<std::int32_t>(sum)};
            else next=static_cast<std::int32_t>(sum);
        }
        v.value=next;
        return true;
    }
    bool control(const std::string& id,TimerAction action,int duration=0) {
        auto it=timers.find(missionKey(id));
        if (frozen || it==timers.end()) return false;
        auto& t=it->second;
        auto& c=t.clock;
        switch (action) {
        case TimerAction::Start:
            if (duration<=0) return false;
            c={TimerPhase::Running,duration,duration,0}; break;
        case TimerAction::Stop:
            c.phase=TimerPhase::Stopped; c.remaining=0; break;
        case TimerAction::Pause:
            if (c.phase!=TimerPhase::Running) return false;
            c.phase=TimerPhase::Paused; break;
        case TimerAction::Resume:
            if (c.phase!=TimerPhase::Paused) return false;
            c.phase=TimerPhase::Running; break;
        case TimerAction::Reset:
            c={TimerPhase::Stopped,t.spec.duration,t.spec.duration,0}; break;
        default: return false;
        }
        return true;
    }
    // Called once per committed tick, including the roster deployment tick.
    std::vector<Expiration> advance(std::uint64_t tick,bool terminal=false) {
        std::vector<Expiration> events;
        if (frozen || tick<=lastTick) return events;
        for (auto& entry:timers) {
            auto& t=entry.second;
            auto& c=t.clock;
            if (c.phase!=TimerPhase::Running || --c.remaining) continue;
            events.push_back({t.spec.field.id,tick,++c.fires});
            if (t.spec.repeat) c.remaining=c.period;
            else c.phase=TimerPhase::Expired;
        }
        lastTick=tick;
        frozen=terminal;
        return events;
    }
    template<class Visitor>
    void visit(bool clocks,const std::string& id,const std::string& seat,bool authority,Visitor emit) const {
        auto visible=[&](const StateField& field) {
            return (id.empty() || missionKey(field.id)==missionKey(id)) &&
                (authority || field.visibility==Audience::Public ||
                 (field.visibility==Audience::Owner && missionKey(field.slot)==missionKey(seat)));
        };
        if (clocks) {
            for (const auto& item:timers)
                if (visible(item.second.spec.field)) emit(item.second.spec.field,nullptr,&item.second.clock);
        } else {
            for (const auto& item:variables)
                if (visible(item.second.spec.field)) emit(item.second.spec.field,&item.second.value,nullptr);
        }
    }
};
}
