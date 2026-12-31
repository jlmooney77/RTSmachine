#pragma once
#include "RTSSpatial.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace rts {
struct CameraShot {
    double seconds=0, yaw=0, pitch=-40, distance=3000, fov=60;
    bool valid() const {
        return seconds>=0.25 && seconds<=30 && yaw>=-180 && yaw<=180 &&
            pitch>=-85 && pitch<=-10 && distance>=300 && distance<=12000 &&
            fov>=25 && fov<=110;
    }
};

struct CameraInput {
    double forward=0, right=0, turn=0, tilt=0, wheel=0;
    double dragX=0, dragY=0;
    bool fast=false;
};

class CameraRig {
    Bounds area{};
    static constexpr double radians=0.017453292519943295;
    void constrain() {
        focus.x=std::clamp(focus.x,area.lower.x,area.upper.x);
        focus.y=std::clamp(focus.y,area.lower.y,area.upper.y);
        focus.z=std::clamp(focus.z,area.lower.z,area.upper.z);
    }
public:
    Vector3 focus{};
    double yaw=0, pitch=-55, distance=2400;

    bool configure(Bounds box,Vector3 start) {
        if (!box.valid() || !start.valid()) return false;
        area=box;
        focus=start;
        constrain();
        return true;
    }
    const Bounds& limits() const { return area; }
    void reset(Vector3 start) {
        focus=start;
        yaw=0; pitch=-55; distance=2400;
        constrain();
    }
    bool goTo(Vector3 point) {
        if (!area.contains(point)) return false;
        focus=point;
        return true;
    }
    Vector3 eye() const {
        const double horizontal=distance*std::cos(pitch*radians);
        return {focus.x-horizontal*std::cos(yaw*radians),
                focus.y-horizontal*std::sin(yaw*radians),
                focus.z-distance*std::sin(pitch*radians)};
    }
    static int edge(double cursor,int size) {
        if (size<64 || cursor<0 || cursor>=size) return 0;
        return cursor<16 ? -1 : (cursor>=size-16 ? 1 : 0);
    }
    void update(CameraInput input,double dt) {
        if (!std::isfinite(dt) || dt<=0) return;
        dt=std::min(dt,0.1);
        yaw=std::remainder(yaw+input.turn*90*dt,360.0);
        pitch=std::clamp(pitch+input.tilt*45*dt,-85.0,-25.0);
        distance=std::clamp(distance*std::pow(0.85,input.wheel),300.0,12000.0);
        const double speed=distance*dt*(input.fast?1.8:0.75)/
            std::max(1.0,std::hypot(input.forward,input.right));
        // Drag is a viewport fraction per frame, independent of elapsed time.
        const double f=input.forward*speed+input.dragY*distance*1.5;
        const double r=input.right*speed-input.dragX*distance*1.5;
        const double c=std::cos(yaw*radians), s=std::sin(yaw*radians);
        focus.x+=f*c-r*s;
        focus.y+=f*s+r*c;
        constrain();
    }
};

using CameraSequence=std::vector<CameraShot>;

inline bool validSequence(const CameraSequence& shots) {
    if (shots.empty() || shots.size()>16) return false;
    double duration=0;
    for (const auto& shot:shots) {
        if (!shot.valid()) return false;
        duration+=shot.seconds;
    }
    return duration<=60;
}

enum class CameraState { Idle, Playing, Completed, Cancelled, Skipped, Interrupted };
inline const char* cameraStateName(CameraState state) {
    switch (state) {
        case CameraState::Playing: return "Playing";
        case CameraState::Completed: return "Completed";
        case CameraState::Cancelled: return "Cancelled";
        case CameraState::Skipped: return "Skipped";
        case CameraState::Interrupted: return "Interrupted";
        default: return "Idle";
    }
}

// One tactical snapshot for the whole sequence, even across multiple cuts in a frame.
class CameraOverride {
    CameraRig saved{}, shot{};
    CameraSequence timeline;
    CameraState state=CameraState::Idle;
    size_t index=0;
    double remaining=0;
    bool cursor=false;
    void cut(size_t next) {
        index=next;
        const auto& spec=timeline[index];
        shot.yaw=spec.yaw;
        shot.pitch=spec.pitch;
        shot.distance=spec.distance;
        remaining=spec.seconds;
    }
public:
    CameraState status() const { return state; }
    bool active() const { return state==CameraState::Playing; }
    size_t number() const { return timeline.empty()?0:index+1; }
    size_t count() const { return timeline.size(); }
    const CameraRig& view(const CameraRig& rig) const { return active()?shot:rig; }
    double fov() const { return active()?timeline[index].fov:75; }
    bool play(const CameraRig& rig,bool visible,const CameraSequence& shots) {
        if (active() || !validSequence(shots)) return false;
        timeline=shots;
        saved=shot=rig;
        cursor=visible;
        state=CameraState::Playing;
        cut(0);
        return true;
    }
    bool acquire(const CameraRig& rig,bool visible,CameraShot spec) {
        return play(rig,visible,{spec});
    }
    bool release(CameraRig& rig,bool& visible,CameraState reason=CameraState::Cancelled) {
        if (!active() || reason==CameraState::Playing || reason==CameraState::Idle) return false;
        rig=saved;
        visible=cursor;
        state=reason;
        remaining=0;
        return true;
    }
    bool advance(double dt,CameraRig& rig,bool& visible) {
        if (!active() || !std::isfinite(dt) || dt<=0) return false;
        while (dt>=remaining) {
            dt-=remaining;
            if (index+1==timeline.size()) return release(rig,visible,CameraState::Completed);
            cut(index+1);
        }
        remaining-=dt;
        return false;
    }
};
}
