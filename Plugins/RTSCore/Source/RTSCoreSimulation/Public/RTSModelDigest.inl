// Included by RTSModel.h. Hash logical values in key order, never memory layouts.
namespace rts {
inline Id Model::diagnosticHash() const {
    StateDigest hash;
    if (!conditions.empty()) hash.add(conditions.digest());
    if (!activeSystems.standard()) hash.add(activeSystems.mask());
    const auto vector=[&](const Vector3& v){ hash.fields(v.x,v.y,v.z); };
    const auto pose=[&](const Transform& t){
        vector(t.position);
        hash.fields(t.rotation.x,t.rotation.y,t.rotation.z,t.rotation.w);
    };
    const auto list=[&](const auto& values){
        hash.add(values.size());
        for (const auto& item:values) hash.add(item);
    };
    const auto pairs=[&](const auto& values){
        hash.add(values.size());
        for (const auto& item:values) hash.fields(item.first,item.second);
    };
    const auto stamp=[&](const CommandStamp& s){ hash.fields(s.sequence,s.admitted,s.execution); };
    const auto& result=outcomeState;
    // A network-only protocol update must not invalidate recorded ticks.
    hash.fields(runtimeVersion.archiveWire(),phase(),paused,hz,tick,next,nextOrder,sequence,applied,
        expectedPlayers,startRequested,result.started,result.ended,result.objective,
        result.winner,result.coWinner,result.missionControlled,result.rule);
    list(result.players);
    list(result.defeated);
    pairs(catalog);
    hash.add(entities.size());
    for (const auto& row:entities) {
        const auto& e=row.second;
        const auto& load=e.harvest;
        const auto& q=e.production;
        hash.fields(row.first,e.owner,e.key,e.age,e.lifetime,e.discontinuity,e.health,e.maxHealth,
            e.attackTarget,e.nextFire,load.depositKey,load.remaining,load.cargoKey,load.cargo,
            load.source,load.destination,load.storage,e.site.builder,e.site.done,e.site.required,
            q.product,q.done,q.required,q.blocked,q.hasRally);
        vector(q.rally);
        list(q.orders);
        pose(e.transform);
        hash.add(e.statuses.size());
        for (const auto& s:e.statuses) hash.fields(s.effect.id,s.stacks,s.expires,s.nextPulse);
    }
    hash.add(routes.size());
    for (const auto& row:routes) {
        hash.fields(row.first,row.second.size());
        for (const auto& point:row.second) { vector(point.position); hash.add(point.destination); }
    }
    hash.add(traffic.size());
    for (const auto& row:traffic) {
        hash.fields(row.first,row.second.wait,row.second.attempts,row.second.blocker);
        vector(row.second.last);
    }
    pairs(jobs);
    list(gathering);
    list(attackers);
    list(producing);
    for (const auto& row:ledger.rates()) {
        const auto& r=row.second;
        list(r.provider);
        hash.fields(row.first,r.revision,r.input,r.units,r.output,r.yield);
    }
    hash.fields(ledger.finished,ledger.accounts.size());
    for (const auto& row:ledger.accounts) {
        hash.fields(row.first,row.second.lastRequest);
        pairs(row.second.available);
        pairs(row.second.held);
        pairs(row.second.reservations);
    }
    hash.add(ledger.holds.size());
    for (const auto& row:ledger.holds) {
        hash.fields(row.first.first,row.first.second,row.second.first);
        pairs(row.second.second);
    }
    hash.add(ledger.orders.size());
    for (const auto& o:ledger.orders) { stamp(o.stamp); hash.fields(o.player,o.type,o.request,o.refund); }
    hash.add(factions.size());
    for (const auto& row:factions) {
        const auto& side=row.second;
        hash.fields(row.first,side.research.active,side.research.progress);
        list(side.research.completed);
        hash.add(side.activeUpgrades.size());
        for (const auto& item:side.activeUpgrades) hash.add(item.first);
    }
    hash.add(casts.size());
    for (const auto& row:casts) {
        const auto& o=row.second.order;
        hash.fields(row.first,o.player,o.caster,o.target,o.key,row.second.finish);
    }
    hash.add(cooldowns.size());
    for (const auto& row:cooldowns) { hash.add(row.first); pairs(row.second); }
    hash.fields(modeRules.id,hillScore.player,hillScore.ticks,diplomacyState.west,diplomacyState.east,
        diplomacyState.westOffer,diplomacyState.eastOffer,zones.size());
    for (const auto& z:zones) hash.fields(z.spec.id,z.owner,z.claimant,z.progress,z.contested,z.elapsed);
    hash.add(views.size());
    for (const auto& row:views) {
        hash.add(row.first);
        list(row.second.ground);
        list(row.second.live);
        hash.add(row.second.contacts.size());
        for (const auto& c:row.second.contacts) {
            hash.fields(c.first,c.second.key,c.second.own,c.second.seen);
            vector(c.second.point);
        }
    }
    if (catalogAI) hash.add(catalogAI);
    hash.fields(aiSeat,aiProfile.id,aiStats.decisions,aiStats.moves,aiStats.attacks,aiStats.rejected,
        aiStats.lastTick,aiStats.gathers,aiStats.builds,aiStats.studies,aiStats.training,aiStats.attacking);
    hash.add(pending.size());
    for (const auto& entry:pending) {
        stamp(entry.stamp);
        hash.add(entry.payload.index());
        std::visit([&](const auto& o) {
            using T=std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T,Command>) {
                hash.fields(o.action,o.issuer,o.key,o.target,o.keepAltitude,o.request,o.source);
                pose(o.transform);
            } else if constexpr (std::is_same_v<T,HealthChange>) hash.fields(o.target,o.amount,o.healing);
            else if constexpr (std::is_same_v<T,ResearchOrder>) hash.fields(o.player,o.id,o.cancel);
            else if constexpr (std::is_same_v<T,UpgradeOrder>) hash.fields(o.player,o.id,o.enable);
            else if constexpr (std::is_same_v<T,AbilityOrder>) hash.fields(o.player,o.caster,o.target,o.key);
            else if constexpr (std::is_same_v<T,TreatyOrder>) hash.fields(o.player,o.offer);
            else if constexpr (std::is_same_v<T,FormationOrder>) {
                hash.fields(o.player,o.shape,o.append,o.request);
                list(o.members);
                vector(o.goal);
            }
        },entry.payload);
    }
    return hash.result();
}
}
