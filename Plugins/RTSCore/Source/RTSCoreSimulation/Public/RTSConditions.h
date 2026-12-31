#pragma once
#include "RTSResearch.h"
#include "RTSRuntime.h"

namespace rts {
enum class MatchFact { Tick, Available, Owned, Researched };
struct RuleTest {
    MatchFact fact=MatchFact::Tick;
    int key=0, minimum=1;
    std::string technology{};
    bool negate=false;
};
struct MatchRule {
    bool any=false;
    std::vector<RuleTest> tests;
    template<class Read> bool evaluate(Read read) const {
        for (const auto& test:tests) {
            const bool passed=(read(test)>=static_cast<std::uint64_t>(test.minimum))!=test.negate;
            if (passed==any) return any;
        }
        return !any && !tests.empty();
    }
};
struct Study {
    int resource=0, cost=0, ticks=0;
    std::string rule{};
};
struct RuleBook {
    std::map<std::string,MatchRule> rules;
    std::map<int,std::string> production;
    std::map<std::string,Study> studies;
    std::string victory;
    bool empty() const { return rules.empty() && production.empty() && studies.empty() && victory.empty(); }
    std::uint64_t digest() const {
        StateDigest hash;
        hash.fields(rules.size(),production.size(),studies.size(),victory);
        for (const auto& row:rules) {
            hash.fields(row.first,row.second.any,row.second.tests.size());
            for (const auto& t:row.second.tests) hash.fields(t.fact,t.key,t.minimum,t.technology,t.negate);
        }
        for (const auto& row:production) hash.fields(row.first,row.second);
        for (const auto& row:studies)
            hash.fields(row.first,row.second.resource,row.second.cost,row.second.ticks,row.second.rule);
        return hash.result();
    }
    template<class Types> std::string validate(const Types& types,const Economy& bank) const {
        if (rules.size()>64 || studies.size()>64 || production.size()>64) return "Rule book exceeds 64 entries per section";
        const auto name=[](const auto& id){return missionName(id) && missionKey(id)==id;};
        for (const auto& row:rules) {
            const auto& tests=row.second.tests;
            if (!name(row.first) || tests.empty() || tests.size()>16) return "Expected a rule ID and 1-16 tests: "+row.first;
            for (const auto& t:tests) {
                const auto cap=bank.caps().find(t.key);
                if (t.minimum<1 || t.fact<MatchFact::Tick || t.fact>MatchFact::Researched ||
                    (t.fact!=MatchFact::Researched && !t.technology.empty()) ||
                    (t.fact==MatchFact::Tick && t.key) ||
                    (t.fact==MatchFact::Available && (cap==bank.caps().end() || t.minimum>cap->second)) ||
                    (t.fact==MatchFact::Owned && (!types.count(t.key) || types.at(t.key).depositKey)) ||
                    (t.fact==MatchFact::Researched && (t.key || t.minimum!=1 || !studies.count(t.technology))))
                    return "Invalid condition or reference in "+row.first;
            }
        }
        for (const auto& row:production)
            if (!rules.count(row.second) || std::none_of(types.begin(),types.end(),[&](const auto& item){
                return item.second.attributes.productKey==row.first && row.first>0;
            })) return "Invalid product or rule "+row.second;
        if (!victory.empty() && !rules.count(victory)) return "Unknown victory rule "+victory;
        TechnologyCatalog deps;
        for (const auto& row:studies) {
            const auto& study=row.second;
            if (!name(row.first) || (!study.rule.empty() && !rules.count(study.rule)))
                return "Invalid technology or rule "+row.first;
            Technology tech{row.first,{{study.resource,study.cost}},study.ticks};
            // Only mandatory positive dependencies can make a research cycle unavoidable.
            if (!study.rule.empty()) {
                const auto& rule=rules.at(study.rule);
                if (!rule.any || rule.tests.size()==1)
                    for (const auto& t:rule.tests)
                        if (t.fact==MatchFact::Researched && !t.negate) tech.prerequisites.push_back(t.technology);
            }
            const auto problem=deps.add(bank,tech);
            if (!problem.empty()) return problem;
        }
        return deps.validate();
    }
};
}
