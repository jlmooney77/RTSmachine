#pragma once
#include "RTSCommandPanel.h"

namespace rts::hud {
// Both directions use the same fitted rectangle. Decorative padding is inert.
struct TacticalMap {
    Rect frame{}, plot{};
    Bounds area;
    double scale=0;

    TacticalMap(const Layout& ui,double size,Bounds world,Vector3 low,Vector3 high,bool whole=false):area(world) {
        if (!whole) {
            if (!low.valid() || !high.valid()) return;
            area.lower.x=std::max(low.x,world.lower.x);
            area.lower.y=std::max(low.y,world.lower.y);
            area.upper.x=std::min(high.x,world.upper.x);
            area.upper.y=std::min(high.y,world.upper.y);
        }
        if (!area.valid() || size<140 || size>280) return;
        const double w=area.upper.x-area.lower.x,h=area.upper.y-area.lower.y;
        const double side=size*ui.scale;
        scale=side/std::max(w,h);
        if (!(scale>0 && std::isfinite(scale))) { scale=0; return; }
        frame={ui.left+(1088-size-16)*ui.scale,ui.top+61*ui.scale,side+16*ui.scale,side+52*ui.scale};
        plot={frame.x+8*ui.scale+(side-w*scale)/2,frame.y+26*ui.scale+(side-h*scale)/2,w*scale,h*scale};
    }
    double x(double value) const { return plot.x+(value-area.lower.x)*scale; }
    double y(double value) const { return plot.y+(area.upper.y-value)*scale; }
    bool shows(double a,double b) const {
        return scale>0 && a>=area.lower.x && a<=area.upper.x && b>=area.lower.y && b<=area.upper.y;
    }
    bool point(double px,double py,Vector3& out) const {
        if (!(scale>0 && px>=plot.x && px<=plot.x+plot.w && py>=plot.y && py<=plot.y+plot.h)) return false;
        out={std::clamp(area.lower.x+(px-plot.x)/scale,area.lower.x,area.upper.x),
             std::clamp(area.upper.y-(py-plot.y)/scale,area.lower.y,area.upper.y),
             std::clamp(0.,area.lower.z,area.upper.z)};
        return true;
    }
};
}
