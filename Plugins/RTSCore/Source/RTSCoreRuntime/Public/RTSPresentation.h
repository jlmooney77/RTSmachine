#pragma once
#include "RTSModel.h"
#include <set>

namespace rts {
// Collapse mutations across catch-up ticks and present only final committed state.
template<class Visitor>
void presentChanges(const Model& model,const std::vector<Event>& events,Visitor visit) {
    std::set<Id> changed;
    for (const auto& e:events) {
        switch(e.result) {
            case Result::Attacking:
            case Result::Fired:
            case Result::AttackEnded:
            case Result::Damaged:
            case Result::AttributesChanged:
            case Result::Healed:
            case Result::Training:
            case Result::TrainingProgress:
            case Result::ExitBlocked:
            case Result::Produced:
            case Result::ProductionCancelled:
            case Result::RallySet:
            case Result::RallyCleared:
            case Result::Started:
            case Result::Cancelled:
            case Result::Progress:
            case Result::Completed:
            case Result::Delivering:
            case Result::Gathering:
            case Result::StockChanged:
            case Result::Stopped:
            case Result::Moving:
            case Result::Queued:
            case Result::Created:
            case Result::Teleported:
            case Result::Moved:
            case Result::Rotated:
            case Result::Removed:
            case Result::Expired:
                changed.insert(e.id);
                break;
            default: break;
        }
    }
    for (Id id:changed) {
        const auto it=model.state().find(id);
        visit(id,it==model.state().end() ? nullptr : &it->second);
    }
}
}
