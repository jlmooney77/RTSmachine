#pragma once
#include "RTSSpatial.h"
#include <algorithm>
#include <deque>
#include <limits>
#include <vector>

namespace rts {
struct Barrier {
    double x0,y0,x1,y1;
    bool valid() const {
        return std::isfinite(x0) && std::isfinite(y0) && std::isfinite(x1) &&
            std::isfinite(y1) && x0<x1 && y0<y1;
    }
    // Closed XY exclusion column. Test the entire segment, including endpoints.
    bool intersects(Vector3 a,Vector3 b) const {
        double enter=0,exit=1;
        auto clip=[&](double p,double delta,double lo,double hi) {
            if (delta==0) return p>=lo && p<=hi;
            double u=(lo-p)/delta,v=(hi-p)/delta;
            if (u>v) std::swap(u,v);
            enter=std::max(enter,u);
            exit=std::min(exit,v);
            return enter<=exit;
        };
        return clip(a.x,b.x-a.x,x0,x1) && clip(a.y,b.y-a.y,y0,y1);
    }
};

// Opt-in native strategy planes. Existing map columns apply to both.
struct NavigationRules {
    int airType=0, altitude=0, spacing=0, yieldTicks=0;
    std::vector<Barrier> ground{},air{};
    bool enabled() const { return airType!=0; }
    bool valid(const Bounds& world) const {
        if ((airType!=1 && airType!=5) || altitude<100 || altitude>5000 ||
            world.lower.z>0 || world.upper.z<altitude || spacing<25 || spacing>150 ||
            yieldTicks<1 || yieldTicks>20 || ground.size()>12 || air.size()>12) return false;
        for (const auto* layer:{&ground,&air})
            for (auto b:*layer)
                if (!b.valid() || !world.contains({b.x0,b.y0,0}) || !world.contains({b.x1,b.y1,0})) return false;
        return true;
    }
};

inline double pathLength(Vector3 a,Vector3 b) {
    return std::hypot(std::hypot(a.x-b.x,a.y-b.y),a.z-b.z);
}

struct RoutePoint { Vector3 position; bool destination; };
using Route=std::deque<RoutePoint>;

class Navigation {
    friend class SimulationArchive;
    std::vector<Barrier> blocks;
    double margin=0;
    std::vector<Vector3> corners;
    std::vector<std::vector<double>> links;
    static constexpr double inf=std::numeric_limits<double>::infinity();
    static double horizontal(Vector3 a,Vector3 b) {
        return std::hypot(a.x-b.x,a.y-b.y);
    }
public:
    const auto& barriers() const { return blocks; }
    Barrier expanded(Barrier b) const {
        return {b.x0-margin,b.y0-margin,b.x1+margin,b.y1+margin};
    }
    bool clear(Vector3 a,Vector3 b) const {
        for (const auto& block:blocks) if (expanded(block).intersects(a,b)) return false;
        return true;
    }
    bool setup(Bounds world,const std::vector<Barrier>& obstacles,double clearance=0) {
        if (obstacles.size()>32 || !std::isfinite(clearance) || clearance<0) return false;
        for (auto b:obstacles) if (!b.valid()) return false;
        margin=clearance;
        blocks=obstacles;
        corners.clear();
        // Leave one centimeter between each candidate and the excluded corner.
        for (auto b:blocks) for (double x:{b.x0-margin-1,b.x1+margin+1}) for (double y:{b.y0-margin-1,b.y1+margin+1}) {
            Vector3 point{x,y,world.lower.z};
            if (world.contains(point) && clear(point,point)) corners.push_back(point);
        }
        links.assign(corners.size(),std::vector<double>(corners.size(),inf));
        for (size_t i=0;i<corners.size();++i) for (size_t j=0;j<i;++j)
            if (clear(corners[i],corners[j]))
                links[i][j]=links[j][i]=horizontal(corners[i],corners[j]);
        return true;
    }

    // Replan only the interrupted leg. Preserve all later waypoints and destinations.
    bool bypass(const Bounds& world,Vector3 from,Barrier occupied,Route& path) const {
        auto goal=std::find_if(path.begin(),path.end(),[](const auto& step){return step.destination;});
        if (goal==path.end() || occupied.intersects(goal->position,goal->position)) return false;
        std::vector<Barrier> obstacles;
        for (auto b:blocks) obstacles.push_back(expanded(b));
        obstacles.push_back(occupied);
        Navigation temporary;
        if (!temporary.setup(world,obstacles)) return false;
        auto leg=temporary.plan(from,goal->position);
        if (leg.empty() || leg.size()+static_cast<size_t>(path.end()-goal-1)>256) return false;
        leg.insert(leg.end(),goal+1,path.end());
        path.swap(leg);
        return true;
    }

    // Dijkstra over the static visibility graph with temporary start and end edges.
    Route plan(Vector3 a,Vector3 b) const {
        if (!std::isfinite(pathLength(a,b))) return {};
        if (clear(a,b)) return {{b,true}};
        const size_t n=corners.size();
        std::vector<double> distance(n,inf);
        std::vector<size_t> parent(n,n);
        std::vector<bool> visited(n,false);
        for (size_t i=0;i<n;++i)
            if (clear(a,corners[i])) distance[i]=horizontal(a,corners[i]);
        size_t last=n;
        double best=inf;
        for (;;) {
            size_t u=n;
            for (size_t i=0;i<n;++i)
                if (!visited[i] && distance[i]<best && (u==n || distance[i]<distance[u])) u=i;
            if (u==n) break;
            visited[u]=true;
            const double total=distance[u]+horizontal(corners[u],b);
            if (total<best && clear(corners[u],b)) { best=total; last=u; }
            for (size_t v=0;v<n;++v) {
                const double next=distance[u]+links[u][v];
                if (!visited[v] && next<distance[v]) { distance[v]=next; parent[v]=u; }
            }
        }
        if (last==n || best<=0) return {};
        Route result{{b,true}};
        for (size_t i=last;i!=n;i=parent[i]) {
            auto p=corners[i];
            p.z=std::clamp(a.z+(b.z-a.z)*(distance[i]/best),std::min(a.z,b.z),std::max(a.z,b.z));
            result.push_front({p,false});
        }
        return result;
    }
};

// Keep world up on horizontal legs. Local +X points along the 3D tangent.
inline void faceTravel(Quaternion& q,Vector3 delta) {
    const double yaw=std::atan2(delta.y,delta.x)*.5;
    const double pitch=std::atan2(delta.z,std::hypot(delta.x,delta.y))*.5;
    q={std::sin(yaw)*std::sin(pitch),-std::cos(yaw)*std::sin(pitch),
       std::sin(yaw)*std::cos(pitch),std::cos(yaw)*std::cos(pitch)};
}
}
