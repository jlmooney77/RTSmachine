#pragma once
#include <cmath>

namespace rts {
struct Vector3 {
    double x=0, y=0, z=0;
    bool valid() const {
        return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
    }
};

struct Quaternion {
    double x=0, y=0, z=0, w=1;
    bool normalize() {
        const double size=std::hypot(std::hypot(x,y),std::hypot(z,w));
        if (!std::isfinite(size) || size<1e-12) return false;
        x/=size; y/=size; z/=size; w/=size;
        return true;
    }
};

struct Transform {
    Vector3 position{};
    Quaternion rotation{};
};

struct Bounds {
    Vector3 lower{-100000,-100000,-100000}, upper{100000,100000,100000};
    bool valid() const {
        return lower.valid() && upper.valid() && lower.x<upper.x &&
               lower.y<upper.y && lower.z<upper.z;
    }
    bool contains(Vector3 p) const {
        return p.valid() && p.x>=lower.x && p.x<=upper.x &&
            p.y>=lower.y && p.y<=upper.y && p.z>=lower.z && p.z<=upper.z;
    }
};

struct SpatialRules {
    Vector3 spawn{};
    bool stationary=false;
    bool restrictZ=false;
    double lowZ=0, highZ=0;
    bool allows(Vector3 p) const {
        return !restrictZ || (p.z>=lowZ && p.z<=highZ);
    }
    bool valid(const Bounds& world) const {
        return world.contains(spawn) && allows(spawn) &&
            (!restrictZ || (std::isfinite(lowZ) && std::isfinite(highZ) && lowZ<=highZ));
    }
};
enum class DistanceMode { XYZ, XY };
}
