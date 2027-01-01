#pragma once
#include "RTSReference.h"
#include "RTSMissionState.h"

namespace rts {
inline bool configureNativeEconomy(Economy& bank,const std::vector<Resource>& resources={{1,500,2000},{2,250,1000}}) {
    return bank.configure(resources,
        {{3,{{1,100},{2,25}}},{4,{{1,600},{2,200}}},{5,{{1,300},{2,100}}},{11,{{1,100},{2,50}}}});
}

// The native arena provides a headquarters, depot and three resource nodes per side.
struct Faction {
    std::string id, title;
    int schema=1;
    Amounts resources{{1,500},{2,250}};
    std::vector<int> starters{3,3,3};
    std::vector<int> units{1,3,5}, buildings{4,8,11,12}, builds{4,11}, products{5};
    std::vector<std::string> technologies{}, abilities{};

    TechTree tree{};
    AbilityBook book{};

    std::string resolve(const TechnologyCatalog& catalog) {
        const auto problem=catalog.validate();
        if (!problem.empty()) return problem;
        TechTree selected;
        for (const auto& ref:technologies) {
            auto it=catalog.entries.find(missionKey(ref));
            if (it==catalog.entries.end()) return "Unknown technology "+ref;
            selected.insert(*it);
        }
        tree=std::move(selected);
        return {};
    }
    std::string validate(const Model& model) const {
        if (schema!=1 || !missionName(id) || title.find_first_not_of(" \t\r\n")==std::string::npos)
            return "Invalid faction schema, ID or title";
        if (resources.size()!=2 || !resources.count(1) || !resources.count(2) ||
            !model.economy().validOpening(resources)) return "Invalid starting resources";
        std::set<int> mobile, stationary, constructible, trainable;
        for (int key:units) {
            const auto* d=model.definition(key);
            if (!d || d->spatial.stationary || d->lifetime || !mobile.insert(key).second)
                return "Invalid or duplicate unit key "+std::to_string(key);
        }
        for (int key:buildings) {
            const auto* d=model.definition(key);
            if (!d || !d->spatial.stationary || d->depositKey || !stationary.insert(key).second)
                return "Invalid or duplicate building key "+std::to_string(key);
        }
        if (!stationary.count(headquarters) || !stationary.count(8)) return "Headquarters and depot required";
        if (starters.empty() || starters.size()>3) return "Expected one to three starters";
        bool worker=false;
        for (int key:starters) {
            if (!mobile.count(key)) return "Unavailable starting unit";
            worker|=model.definition(key)->supports(Capability::Build);
        }
        if (!worker) return "Starting builder required";
        for (int key:builds)
            if (!stationary.count(key) || !model.definition(key)->buildWork || !model.economy().price(key) ||
                !constructible.insert(key).second) return "Invalid construction key "+std::to_string(key);
        for (int key:products) {
            if (!mobile.count(key) || !model.economy().price(key) || !trainable.insert(key).second ||
                std::none_of(builds.begin(),builds.end(),[&](int k){ return model.definition(k)->attributes.productKey==key; }))
                return "Invalid production key "+std::to_string(key);
        }
        for (const auto* refs:{&technologies,&abilities}) {
            std::set<std::string> seen;
            for (const auto& ref:*refs)
                if (!missionName(ref) || !seen.insert(missionKey(ref)).second) return "Invalid or duplicate reference "+ref;
        }
        if (book.size()!=abilities.size()) return "Unresolved abilities";
        for (const auto& ref:abilities) {
            const auto it=book.find(missionKey(ref));
            if (it==book.end() || missionKey(it->second.id)!=it->first || !mobile.count(it->second.unit) ||
                !it->second.valid(model.economy())) return "Invalid faction ability "+ref;
        }
        if (tree.size()!=technologies.size()) return "Unresolved technology tree";
        std::set<int> gated;
        std::set<std::string> grants;
        for (const auto& ref:technologies) {
            auto it=tree.find(missionKey(ref));
            if (it==tree.end()) return "Unresolved technology "+ref;
            for (const auto& dep:it->second.prerequisites)
                if (!tree.count(missionKey(dep))) return "Missing faction prerequisite "+dep;
            for (const auto& upgrade:it->second.upgrades)
                if (!mobile.count(upgrade.unit) || !validUpgrade(upgrade,model.definition(upgrade.unit)) ||
                    !grants.insert(missionKey(upgrade.id)).second)
                    return "Invalid or duplicate upgrade "+upgrade.id;
            for (int key:it->second.unlocks)
                if (!trainable.count(key) || !gated.insert(key).second ||
                    std::find(starters.begin(),starters.end(),key)!=starters.end())
                    return "Invalid or conflicting unit unlock "+std::to_string(key);
        }
        return {};
    }
    bool assign(Model& model,int player) const {
        if (!validate(model).empty()) return false;
        FactionAccess access;
        access.research.tree=tree;
        access.book=book;
        access.entities.insert(units.begin(),units.end());
        access.entities.insert(buildings.begin(),buildings.end());
        access.builds.insert(builds.begin(),builds.end());
        access.products.insert(products.begin(),products.end());
        return model.openFaction(player,resources,std::move(access));
    }
};

struct FactionCatalog {
    std::map<std::string,Faction> entries;
    std::string add(const Model& model,const Faction& faction) {
        const auto problem=faction.validate(model);
        if (!problem.empty()) return faction.id+": "+problem;
        if (!entries.emplace(missionKey(faction.id),faction).second) return "Duplicate faction ID "+faction.id;
        return {};
    }
    const Faction* find(const std::string& id) const {
        auto it=entries.find(missionKey(id));
        return it==entries.end()?nullptr:&it->second;
    }
};
}
