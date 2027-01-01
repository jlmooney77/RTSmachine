#pragma once
#include "RTSCameraRig.h"
#include <set>

namespace rts {
// Indices refer to the fixed list of controllers captured at deployment.
class SharedPlayback {
    friend class SimulationArchive;
    int count=0;
    std::set<int> ready,votes;
    double deadline=0,startTime=-1,length=0;
public:
    static constexpr double lead=.35;
    // The initial GameState clock can be stale on newly joined clients.
    // Bound its correction using arrival time and the estimated one-way delay.
    static double localStart(double local,double server,double scheduled,double pingMs) {
        const double delay=std::clamp(pingMs*.0005,0.,lead);
        const double estimate=lead-delay;
        return local+std::clamp(scheduled-server,estimate-.025,estimate+.025);
    }
    bool begin(int players,double now,double duration) {
        if (count || players<1 || players>8 || !std::isfinite(now) || now<0 ||
            !std::isfinite(duration) || duration<.25 || duration>60) return false;
        count=players;
        length=duration;
        deadline=now+8;
        return true;
    }
    bool prepare(int seat,double now) {
        if (seat<0 || seat>=count || startTime>=0 || now>=deadline || !ready.insert(seat).second) return false;
        if (int(ready.size())==count) startTime=now+lead;
        return true;
    }
    bool vote(int seat,double now) {
        return startTime>=0 && now>=startTime && now<startTime+length && ready.count(seat) &&
            votes.insert(seat).second;
    }
    int voted() const { return int(votes.size()); }
    double start() const { return startTime; }
    CameraState status(double now) const {
        if (!count) return CameraState::Idle;
        if (startTime<0) return now>=deadline ? CameraState::Interrupted : CameraState::Playing;
        if (voted()==count) return CameraState::Skipped;
        return now>=startTime+length ? CameraState::Completed : CameraState::Playing;
    }
};
}
