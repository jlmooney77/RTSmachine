#pragma once
#include "RTSModel.h"

namespace rts {
// A report is derived exclusively from a seat's current contact set.
// Missing seats have no entity access, even while the roster is forming.
struct Intelligence {
    bool reportCargo=false,reportStatuses=true;
    bool permits(const SightView* view,Id id) const {
        return view && view->live.count(id);
    }
    Entity report(const SightView& view,int player,const Entity& source) const {
        Entity e=source;
        if (e.owner!=player) {
            e.production={};
            e.harvest.source=e.harvest.destination=0;
            e.attackTarget=e.nextFire=0;
            if (!reportCargo) e.harvest.cargo=e.harvest.cargoKey=0;
            if (!reportStatuses) e.statuses.clear();
        }
        for (Id* ref:{&e.attackTarget,&e.harvest.source,&e.harvest.destination,&e.site.builder})
            if (*ref && !view.live.count(*ref)) *ref=0;
        return e;
    }
};
}
