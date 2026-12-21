#pragma once
#include "RTSSpatial.h"
#include <algorithm>
#include <cmath>

namespace rts {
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
}
