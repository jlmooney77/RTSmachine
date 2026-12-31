#pragma once
#include "RTSModel.h"

namespace rts {
// Sample an isolated deployment after its first tick. Never advance the live match.
struct BalanceReport {
    Id research=0, capture=0, assault=0, ticks=0, rejected=0, trained=0;
    int winner=-1, hold=0, peak=0;
    bool ended=false;
    void sample(const Model& game,int east,size_t researchTarget) {
        const auto& ai=game.computerStats();
        ticks=game.time();
        peak=std::max(peak,static_cast<int>(game.state().size()));
        const auto* tree=game.research(east);
        if (!research && researchTarget && tree && tree->completed.size()>=researchTarget) research=ticks;
        if (!capture) for (const auto& zone:game.territories())
            if (zone.owner==east) { capture=ticks; break; }
        if (!assault && ai.attacking) assault=ticks;
        trained=ai.training;
        rejected=ai.rejected;
        hold=game.score().ticks;
        ended=game.outcome().ended!=0;
        winner=game.outcome().winner;
    }
};

inline BalanceReport measureOpening(Model& game,int east,size_t researchTarget,Id limit=1400) {
    BalanceReport report;
    report.sample(game,east,researchTarget);
    while (!report.ended && game.time()<limit && game.step())
        report.sample(game,east,researchTarget);
    return report;
}
}
