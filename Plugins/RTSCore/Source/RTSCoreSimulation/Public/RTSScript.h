#pragma once
#include "RTSMissionState.h"
#include "RTSFormation.h"
#include <array>
#include <charconv>
#include <cmath>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

namespace rts {
struct ScriptLine {
    std::string name, message;
    std::array<double,4> args{};
    int line=0;
};

inline bool scriptName(const std::string& name) {
    return !name.empty() && name.size()<=64 &&
        name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==std::string::npos;
}

inline bool scriptNumber(const std::string& token,char type,double& out) {
    const auto* begin=token.data();
    const auto* end=begin+token.size();
    if (type=='i') {
        int value=0;
        const auto result=std::from_chars(begin,end,value);
        out=value;
        return result.ec==std::errc{} && result.ptr==end;
    }
    // libc++ floating-point from_chars requires macOS 26. Use the classic
    // locale so script decimals remain independent of the user's locale.
    if (token.empty() || token.front()=='+') return false;
    std::istringstream input(token);
    input.imbue(std::locale::classic());
    double value=0;
    input >> std::noskipws >> value;
    if (input.fail() || !input.eof() || !std::isfinite(value)) return false;
    out=value;
    return true;
}

// Compile the whole file before dispatch. Only one repeat block may be open.
inline std::string compileScript(const std::string& text,std::vector<ScriptLine>& output) {
    output.clear();
    if (text.size()>65536) return "File exceeds 64 KiB";
    std::vector<ScriptLine> code;
    std::istringstream file(text);
    std::string raw;
    int line=0, repeat=0, opening=0;
    size_t start=0;
    auto error=[&](const char* reason){ return "Line "+std::to_string(line)+": "+reason; };
    while (std::getline(file,raw)) {
        ++line;
        if (raw.size()>512) return error("Line exceeds 512 bytes");
        if (!raw.empty() && raw.back()=='\r') raw.pop_back();
        std::istringstream input(raw);
        ScriptLine op;
        op.line=line;
        if (!(input>>op.name) || op.name.front()=='#') continue;
        if (op.name=="RTSOrder" || op.name=="RTSOrderOn" || op.name=="RTSOrderAt") {
            std::string token;
            if (!(input>>op.message) || !missionName(op.message)) return error("Expected order ID");
            const int count=op.name=="RTSOrderAt" ? 3 : op.name=="RTSOrderOn" ? 1 : 0;
            for (int i=0;i<count;++i)
                if (!(input>>token) || !scriptNumber(token,count==1 ? 'i' : 'd',op.args[i]))
                    return error("Invalid order target");
            if ((count==1 && op.args[0]<=0) || (input>>token)) return error("Unexpected order arguments");
        } else if (op.name=="RTSFormation") {
            std::string extra;
            Shape mode;
            if (!(input>>op.message) || !parseShape(op.message,mode) || (input>>extra))
                return error("Expected Default, Line, Wedge, Column or Free");
        } else if (op.name=="RTSCast") {
            std::string target,extra;
            if (!(input>>op.message>>target) || !missionName(op.message) ||
                !scriptNumber(target,'i',op.args[0]) || op.args[0]<=0 || (input>>extra))
                return error("Expected ability ID and positive target ID");
        } else if (op.name=="RTSResearch" || op.name=="RTSEnableUpgrade" || op.name=="RTSDisableUpgrade") {
            std::string extra;
            if (!(input>>op.message) || !missionName(op.message) || (input>>extra))
                return error("Expected one technology or upgrade ID");
        } else if (op.name=="RTSEcho") {
            if (!std::getline(input>>std::ws,op.message)) return error("Expected message");
        } else {
            static constexpr struct { const char* name; const char* types; } specs[]={
                {"RTSWait","i"},{"RTSRepeat","i"},{"RTSEnd",""},
                {"RTSCamera",""},
                {"RTSFocus","ddd"},
                {"RTSResetCamera",""},
                {"RTSEdgeScroll",""},
                {"RTSGrid",""},
                {"RTSHelp",""},{"RTSRules",""},{"RTSOrders","i"},
                {"RTSMove","ddd"},
                {"RTSQueueMove","ddd"},
                {"RTSStop",""},
                {"RTSPreview","iddd"},
                {"RTSBuild","iddd"},
                {"RTSCancelBuild",""},
                {"RTSSites",""},
                {"RTSProduce",""},{"RTSAttributes","i"},{"RTSTechTree",""},{"RTSCancelResearch",""},
                {"RTSProduction",""},
                {"RTSCancelProduction","i"},
                {"RTSRally","ddd"},
                {"RTSClearRally",""},
                {"RTSGather","i"},
                {"RTSDeliver","i"},
                {"RTSResources",""},{"RTSConvert","i"},
                {"RTSHarvest",""},
                {"RTSRoutes",""},
                {"RTSNavigation",""},
                {"RTSSelection",""},
                {"RTSSelect","i"},{"RTSAddSelection","i"},
                {"RTSClearSelection",""},
                {"RTSSaveGroup","i"},
                {"RTSRecallGroup","i"},
                {"RTSFocusSelection",""},
                {"RTSLabels",""},
                {"RTSVisuals",""},
                {"RTSHUD",""},
                {"RTSStats",""},
                {"RTSNetStats",""},{"RTSIntelligence",""},{"RTSAIStatus",""},{"RTSTerritory",""},
                {"RTSNetEntities",""},
                {"RTSSpawn","i"},
                {"RTSPause",""},
                {"RTSResume",""},
                {"RTSStep",""},
                {"RTSRemove","i"},
                {"RTSStartMatch","i"},{"RTSOutcome",""},{"RTSDiplomacy",""},{"RTSVisibility","i"},{"RTSTreaty","i"},
                {"RTSAttack","i"},{"RTSAbilities",""},{"RTSCancelCast",""},{"RTSCombat",""},{"RTSSpawnEnemy","iddd"},
                {"RTSStatus","i"},{"RTSHealth","i"},{"RTSDamage","ii"},{"RTSHeal","ii"},
                {"RTSSpawnAt","iddd"},
                {"RTSTeleport","iddd"},
                {"RTSRotate","iddd"},
                {"RTSPosition","i"},
                {"RTSBounds",""},
                {"RTSNearby","dddd"},
                {"RTSNearby2D","ddd"}
            };
            const char* types=nullptr;
            for (const auto& spec:specs)
                if (op.name==spec.name) { types=spec.types; break; }
            if (!types) return error("Unknown or disallowed script command");
            std::string token;
            for (size_t i=0;types[i];++i)
                if (!(input>>token) || !scriptNumber(token,types[i],op.args[i]))
                    return error("Missing or invalid number");
            if (input>>token) return error("Unexpected argument");
            if (op.name=="RTSTreaty" && (op.args[0]<0 || op.args[0]>3))
                return error("Treaty must be 0 to 3");
            if (op.name=="RTSWait" && (op.args[0]<1 || op.args[0]>1000000))
                return error("Wait must be 1 to 1000000 ticks");
            if (op.name=="RTSRepeat") {
                if (repeat || op.args[0]<1 || op.args[0]>100)
                    return error("Expected repeat count 1 to 100 without nesting");
                repeat=static_cast<int>(op.args[0]);
                opening=line;
                start=code.size();
                continue;
            }
            if (op.name=="RTSEnd") {
                if (!repeat || start==code.size()) return error("Missing repeat or empty block");
                const auto length=code.size()-start;
                if (start+length*repeat>256) return error("Expansion exceeds 256 commands");
                for (int j=1;j<repeat;++j)
                    for (size_t i=0;i<length;++i) code.push_back(code[start+i]);
                repeat=0;
                continue;
            }
        }
        if (code.size()>=256) return error("Expansion exceeds 256 commands");
        code.push_back(std::move(op));
    }
    if (repeat) { line=opening; return error("Missing RTSEnd"); }
    if (code.empty()) return "Empty script";
    output.swap(code);
    return {};
}

struct Script {
    std::vector<ScriptLine> code;
    size_t cursor=0;
    int remaining=0;
    bool active() const { return remaining>0 || cursor<code.size(); }
    template<class Dispatch>
    void pump(Dispatch dispatch) {
        while (cursor<code.size()) {
            const auto& op=code[cursor++];
            if (op.name=="RTSWait") {
                remaining=static_cast<int>(op.args[0]);
                break;
            }
            dispatch(op);
        }
    }
    template<class Dispatch>
    void tick(Dispatch dispatch) {
        if (remaining && --remaining==0) pump(dispatch);
    }
};
}
