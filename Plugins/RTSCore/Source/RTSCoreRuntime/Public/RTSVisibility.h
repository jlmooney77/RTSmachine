#pragma once
#include "RTSNavigation.h"
#include "RTSDiplomacy.h"
#include <array>

namespace rts {
// Sight walls block a segment only where its XY projection enters the
// footprint at or below the top. Endpoints use the same eye offset.
struct SightWall {
    Barrier footprint;
    double top;
    bool blocks(Vector3 a,Vector3 b) const {
        if (a.z==b.z) return a.z<=top && footprint.intersects(a,b);
        if (a.z>top && b.z>top) return false;
        if (a.z>top) std::swap(a,b);
        if (b.z>top) {
            const double fraction=(top-a.z)/(b.z-a.z);
            b.x=a.x+fraction*(b.x-a.x);
            b.y=a.y+fraction*(b.y-a.y);
        }
        return footprint.intersects(a,b);
    }
};
struct SightRules {
    int mobile=0,building=0,memory=0;
    bool share=false;
    std::vector<SightWall> walls{};
    bool valid() const {
        if (mobile<1 || mobile>100000 || building<1 || building>100000 ||
            memory<0 || memory>7200 || walls.size()>32) return false;
        for (const auto& wall:walls)
            if (!wall.footprint.valid() || !std::isfinite(wall.top)) return false;
        return true;
    }
    bool reaches(Vector3 from,Vector3 to,int range) const {
        const auto x=from.x-to.x,y=from.y-to.y,z=from.z-to.z;
        if (x*x+y*y+z*z>double(range)*range) return false;
        from.z+=100;
        to.z+=100;
        for (const auto& wall:walls) if (wall.blocks(from,to)) return false;
        return true;
    }
};

struct Sighting {
    int key;
    bool own;
    Vector3 point;
    std::uint64_t seen;
};
struct SightView {
    std::uint64_t revision=0;
    static constexpr int width=24,cell=300;
    std::array<unsigned char,width*width> ground{}; // unknown, explored, in sight
    std::set<std::uint64_t> live;
    std::map<std::uint64_t,Sighting> contacts;
    template<class Units,class Sources>
    bool update(const Units& units,const Sources& sources,std::uint64_t tick,int memory) {
        bool changed=false;
        for (int i=0;i<width*width;++i) {
            Vector3 point{(i%width+.5-width/2)*cell,(i/width+.5-width/2)*cell,0};
            const int value=sources.sees(point) ? 2 : (ground[i] ? 1 : 0);
            changed|=value!=ground[i];
            ground[i]=static_cast<unsigned char>(value);
        }
        std::set<std::uint64_t> now;
        for (const auto& pair:units) {
            const auto& e=pair.second;
            if (!sources.knows(e)) continue;
            now.insert(pair.first);
            contacts[pair.first]={e.key,e.owner==sources.player && !e.harvest.depositKey,e.transform.position,tick};
        }
        changed|=now!=live;
        live.swap(now);
        // Re-observing an empty location invalidates the old contact.
        // Hidden moves and deaths alone must never update the marker.
        for (auto it=contacts.begin();it!=contacts.end();) {
            const auto& previous=it->second;
            if (!live.count(it->first) && (previous.own || tick-previous.seen>static_cast<std::uint64_t>(memory) ||
                sources.sees(previous.point))) {
                it=contacts.erase(it);
                changed=true;
            } else ++it;
        }
        if (changed) revision=tick;
        return changed;
    }
};
}
