#pragma once
#include "RTSSpatial.h"
#include <algorithm>
#include <cmath>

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

// The rendered shot is separate from the tactical rig. Keep an exact backup
// even if a diagnostic command changes the underlying rig during playback.
class CameraOverride {
    CameraRig saved{}, shot{};
    double remaining=0, lens=75;
    bool cursor=false;
public:
    bool active() const { return remaining>0; }
    const CameraRig& view(const CameraRig& rig) const { return active()?shot:rig; }
    double fov() const { return active()?lens:75; }
    bool acquire(const CameraRig& rig,bool visible,CameraShot spec) {
        if (active() || !spec.valid()) return false;
        saved=shot=rig;
        cursor=visible;
        shot.yaw=spec.yaw;
        shot.pitch=spec.pitch;
        shot.distance=spec.distance;
        lens=spec.fov;
        remaining=spec.seconds;
        return true;
    }
    bool release(CameraRig& rig,bool& visible) {
        if (!active()) return false;
        rig=saved;
        visible=cursor;
        remaining=0;
        return true;
    }
    bool advance(double dt,CameraRig& rig,bool& visible) {
        if (!active() || !std::isfinite(dt) || dt<=0) return false;
        if (dt>=remaining) return release(rig,visible);
        remaining-=dt;
        return false;
    }
};
}
