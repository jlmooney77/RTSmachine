#pragma once
#include "RTSCommandHistory.h"

namespace rts {
// The renderer receives only the current seat's permitted reports. The
// simulation, raw recording and checkpoint index stay private to the viewer.
class ReplayViewer {
    using Bytes=SimulationArchive::Bytes;
    struct Checkpoint { size_t offset; Bytes archive; };
    Bytes bytes;
    std::map<Id,Checkpoint> index;
    std::unique_ptr<SimulationState> current;
    size_t pos=0;
    int player=-1;
    std::string seat;
    Id first=0,last=0,content=0;
    bool running=false;
    double speed=1,debt=0;
    std::map<Id,Entity> visible;

    void project() {
        visible.clear();
        const auto& model=current->model;
        if (model.sightViews().empty()) {
            visible=model.state();
            return;
        }
        const auto* sight=model.sight(player);
        if (!sight) return;
        for (Id id:sight->live) {
            const auto unit=model.state().find(id);
            if (unit!=model.state().end())
                visible.emplace(id,current->intelligence.report(*sight,player,unit->second));
        }
    }
    bool moveTo(Id target) {
        auto checkpoint=index.upper_bound(target);
        if (checkpoint==index.begin() || target>last) return false;
        --checkpoint;
        if (target<tick() || checkpoint->first>tick()) {
            if (!SimulationArchive::restore(checkpoint->second.archive,content,*current)) return false;
            pos=checkpoint->second.offset;
        }
        while (tick()<target)
            if (!CommandHistory::next(bytes,pos,*current,0).verified()) return false;
        project();
        return true;
    }
    bool prepare(const std::string& map,const SimulationState& live,int owner) {
        content=SimulationArchive::content(live);
        auto state=std::make_unique<SimulationState>();
        if (!CommandHistory::seed(bytes,map,content,*state,pos)) return false;
        player=owner;
        seat=state->participants.seatFor(owner);
        if (owner<0 || seat=="Observer" || seat!=live.participants.seatFor(owner) ||
            state->model.sightViews().empty()!=live.model.sightViews().empty() ||
            (!state->model.sightViews().empty() && (!state->model.sight(owner) || !live.model.sight(owner)))) return false;
        first=state->model.time();
        current=std::make_unique<SimulationState>(*state);
        size_t cursor=pos;
        // Validate all frames before exposing even the first image. Thin the
        // index for long games, keeping at most 32 MiB of additional archives.
        Id stride=Id(state->model.rate())*10;
        size_t used=0;
        while (true) {
            const Id time=state->model.time();
            if ((time-first)%stride==0) {
                Bytes archive;
                if (SimulationArchive::capture(*state,archive)) {
                    while ((index.size()>=128 || used+archive.size()>CommandHistory::maxBytes) && index.size()>1) {
                        stride*=2;
                        for (auto it=index.begin();it!=index.end();) {
                            if ((it->first-first)%stride) {
                                used-=it->second.archive.size();
                                it=index.erase(it);
                            } else ++it;
                        }
                    }
                    if ((time-first)%stride==0 && used+archive.size()<=CommandHistory::maxBytes) {
                        used+=archive.size();
                        index.emplace(time,Checkpoint{cursor,std::move(archive)});
                    }
                }
            }
            if (cursor==bytes.size()-8) break;
            if (!CommandHistory::next(bytes,cursor,*state,0).verified()) return false;
        }
        last=state->model.time();
        if (!index.count(first) || last<=first) return false;
        project();
        return true;
    }
public:
    bool open(Bytes data,const std::string& map,const SimulationState& live,int owner) {
        ReplayViewer candidate;
        candidate.bytes=std::move(data);
        if (!candidate.prepare(map,live,owner)) return false;
        *this=std::move(candidate);
        return true;
    }
    Id start() const { return first; }
    Id end() const { return last; }
    Id tick() const { return current ? current->model.time() : 0; }
    int rate() const { return current ? current->model.rate() : 0; }
    const auto& perspective() const { return seat; }
    const auto& entities() const { return visible; }
    double multiplier() const { return speed; }
    bool playing() const { return running; }
    double fraction() const { return last>first ? double(tick()-first)/double(last-first) : 0; }
    bool setSpeed(double value) {
        if (!std::isfinite(value) || value<.25 || value>4) return false;
        speed=value;
        return true;
    }
    void pause() { running=false; debt=0; }
    bool play() {
        if (!current || (tick()==last && !moveTo(first))) return false;
        running=true;
        return true;
    }
    bool seek(Id target) {
        if (!current || target<first || target>last) return false;
        pause();
        return moveTo(target);
    }
    bool scrub(double value) {
        return value>=0 && value<=1 && seek(first+Id(std::llround(value*double(last-first))));
    }
    bool advance(double seconds) {
        if (!running || !std::isfinite(seconds) || seconds<=0) return false;
        debt+=std::min(1.,seconds)*rate()*speed;
        const Id steps=std::min(last-tick(),Id(debt));
        if (!steps) return false;
        debt-=steps;
        if (!moveTo(tick()+steps)) { pause(); return false; }
        if (tick()==last) pause();
        return true;
    }
};
}
