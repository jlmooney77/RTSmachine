#pragma once
#include <cstdint>
#include "RTSRuntime.h"
#include <map>
#include <string>
#include <vector>
#include <utility>

namespace rts {
struct Resource { int key, initial, limit; };
struct Cost { int resource, amount; };
struct Price { int type; std::vector<Cost> costs; };
using Amounts=std::map<int,int>;
struct Wallet {
    Amounts available, held, reservations;
    std::uint64_t lastRequest=0;
};
struct Conversion {
    int input=0, units=0, output=0, yield=0;
    std::string provider;
    int revision=0;
};
// Negative order types share the trade cursor without overlapping purchase keys.
using Conversions=std::map<int,Conversion>;
enum class TradeResult { Reserved, Refunded, Insufficient, Missing, Converted, StorageFull };
struct Receipt { int player, type; std::uint64_t request; TradeResult result; };

enum class JobKind { Construction, Production, Research, Ability };
class Economy {
    friend class CommandHistory;
    friend class SimulationArchive;
    friend class Model;
    struct Order { int player, type; std::uint64_t request; bool refund; CommandStamp stamp{}; };
    Conversions conversions;
    Amounts initial, limits;
    std::map<int,Amounts> prices;
    std::map<int,Wallet> accounts;
    std::map<std::pair<JobKind,std::uint64_t>,std::pair<int,Amounts>> holds;
    bool finished=false;
    std::vector<Order> orders;
    std::vector<Receipt> results;

    TradeResult transact(Wallet& wallet,const Order& order) {
        if (order.type<0) {
            const auto& rate=conversions.at(order.type);
            if (wallet.available.at(rate.input)<rate.units) return TradeResult::Insufficient;
            if (space(order.player,rate.output)<rate.yield) return TradeResult::StorageFull;
            wallet.available.at(rate.input)-=rate.units;
            wallet.available.at(rate.output)+=rate.yield;
            return TradeResult::Converted;
        }
        const auto& cost=prices.at(order.type);
        auto& count=wallet.reservations.at(order.type);
        if (order.refund && !count) return TradeResult::Missing;
        // Validate every leg before moving any funds. Held funds occupy storage too.
        for (const auto& item:cost)
            if (!order.refund && wallet.available.at(item.first)<item.second)
                return TradeResult::Insufficient;
        for (const auto& item:cost) {
            const int delta=order.refund ? -item.second : item.second;
            wallet.available.at(item.first)-=delta;
            wallet.held.at(item.first)+=delta;
        }
        count+=order.refund ? -1 : 1;
        return order.refund ? TradeResult::Refunded : TradeResult::Reserved;
    }
public:
    const Conversions& rates() const { return conversions; }
    bool configure(const std::vector<Resource>& resources,const std::vector<Price>& catalog,
                   const Conversions& recipes={}) {
        if (!limits.empty() || resources.empty()) return false;
        Economy draft;
        for (auto r:resources) {
            if (r.key<=0 || r.initial<0 || r.limit<=0 || r.initial>r.limit ||
                !draft.limits.emplace(r.key,r.limit).second) return false;
            draft.initial.emplace(r.key,r.initial);
        }
        for (const auto& price:catalog) {
            if (price.type<=0 || price.costs.empty() || draft.prices.count(price.type)) return false;
            for (auto item:price.costs) {
                if (!draft.limits.count(item.resource) || item.amount<=0 ||
                    item.amount>draft.limits.at(item.resource) ||
                    !draft.prices[price.type].emplace(item.resource,item.amount).second) return false;
            }
        }
        if (recipes.size()>32) return false;
        for (const auto& row:recipes) {
            const auto& r=row.second;
            if (row.first>=0 || r.provider.empty() || r.revision<=0 || r.input==r.output ||
                r.units<=0 || r.yield<=0 || !draft.limits.count(r.input) || !draft.limits.count(r.output) ||
                r.units>draft.limits.at(r.input) || r.yield>draft.limits.at(r.output)) return false;
        }
        draft.conversions=recipes;
        *this=std::move(draft);
        return true;
    }
    bool validOpening(const Amounts& balances) const {
        for (const auto& item:balances)
            if (!limits.count(item.first) || item.second<0 || item.second>limits.at(item.first)) return false;
        return true;
    }
    bool open(int player,const Amounts& balances={}) {
        if (player<0 || limits.empty() || accounts.count(player) || !validOpening(balances)) return false;
        auto& wallet=accounts[player];
        wallet.available=initial;
        for (const auto& item:balances) wallet.available.at(item.first)=item.second;
        for (const auto& item:limits) wallet.held.emplace(item.first,0);
        for (const auto& item:prices) wallet.reservations.emplace(item.first,0);
        return true;
    }
    const Wallet* find(int player) const {
        auto it=accounts.find(player);
        return it==accounts.end()?nullptr:&it->second;
    }
    const Amounts* price(int type) const {
        auto it=prices.find(type);
        return it==prices.end()?nullptr:&it->second;
    }
    const Amounts& opening() const { return initial; }
    const Amounts& caps() const { return limits; }
    bool affordable(int player,int type) const {
        const auto* wallet=find(player);
        const auto* cost=price(type);
        if (!wallet || !cost) return false;
        for (auto item:*cost)
            if (wallet->available.at(item.first)<item.second) return false;
        return true;
    }
    // A site ID owns its hold. General trade refunds cannot release it.
    bool reserveJob(JobKind kind,std::uint64_t id,int player,int type) {
        if (!affordable(player,type)) return false;
        return reserveCosts(kind,id,player,prices.at(type));
    }
    bool reserveCosts(JobKind kind,std::uint64_t id,int player,const Amounts& costs) {
        const auto* account=find(player);
        if (finished || !id || !account || costs.empty()) return false;
        for (const auto& item:costs)
            if (item.second<=0 || !limits.count(item.first) || account->available.at(item.first)<item.second) return false;
        if (!holds.emplace(std::make_pair(kind,id),std::make_pair(player,costs)).second) return false;
        auto& wallet=accounts.at(player);
        for (auto item:costs) {
            wallet.available.at(item.first)-=item.second;
            wallet.held.at(item.first)+=item.second;
        }
        return true;
    }
    bool settleJob(JobKind kind,std::uint64_t id,bool refund) {
        const auto site=holds.find({kind,id});
        if (site==holds.end()) return false;
        auto& wallet=accounts.at(site->second.first);
        for (auto item:site->second.second) {
            wallet.held.at(item.first)-=item.second;
            if (refund) wallet.available.at(item.first)+=item.second;
        }
        holds.erase(site);
        return true;
    }
    int space(int player,int key) const {
        const auto* wallet=find(player);
        if (!wallet || !limits.count(key)) return 0;
        return limits.at(key)-wallet->available.at(key)-wallet->held.at(key);
    }
    // Scripted debits may spend only available funds. Credits respect existing holds.
    bool adjust(int player,int key,int delta) {
        if (delta>0) return credit(player,key,delta);
        const auto* wallet=find(player);
        if (!delta || !wallet || !limits.count(key) || delta < -wallet->available.at(key)) return false;
        accounts.at(player).available.at(key)+=delta;
        return true;
    }
    bool credit(int player,int key,int amount) {
        if (amount<=0 || amount>space(player,key)) return false;
        accounts.at(player).available.at(key)+=amount;
        return true;
    }
    void finish() { finished=true; }
    bool submit(int player,int type,std::uint64_t request,bool refund=false) {
        if (finished || !find(player) || (!price(type) && (refund || !conversions.count(type))) || orders.size()>=1024) return false;
        auto& last=accounts.at(player).lastRequest;
        if (request<=last) return false;
        last=request;
        orders.push_back({player,type,request,refund});
        return true;
    }
    void settle() {
        for (const auto& order:orders)
            results.push_back({order.player,order.type,order.request,transact(accounts.at(order.player),order)});
        orders.clear();
    }
    auto drain() { return std::exchange(results,std::vector<Receipt>{}); }
};
}
