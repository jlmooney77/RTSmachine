#pragma once
#include "RTSNavigation.h"
#include <cstdint>

namespace rts {
// Row-major grid. Each square is split along its lower-left to upper-right diagonal.
struct GroundSurface {
    int columns=0,rows=0,cell=0,walkGrade=0,buildGrade=0,vision=0;
    double x0=0,y0=0;
    std::vector<int> heights;
    bool enabled() const { return columns!=0; }
    double node(int x,int y) const { return heights[size_t(y)*(columns+1)+x]; }
    Vector3 vertex(int x,int y) const { return {x0+x*cell,y0+y*cell,node(x,y)}; }
    bool valid(Bounds area) const {
        if (!area.valid() || columns<1 || rows<1 || columns>32 || rows>32 || cell<10 || cell>100000 ||
            heights.size()!=size_t((columns+1)*(rows+1)) || buildGrade<0 || walkGrade<buildGrade ||
            walkGrade>1000 || vision<1 || vision>100000 || x0!=area.lower.x || y0!=area.lower.y ||
            x0+columns*cell!=area.upper.x || y0+rows*cell!=area.upper.y) return false;
        for (int z:heights) if (z<area.lower.z || z>area.upper.z) return false;
        return true;
    }
    bool contains(Vector3 p) const {
        return enabled() && p.valid() && p.x>=x0 && p.y>=y0 && p.x<=x0+columns*cell && p.y<=y0+rows*cell;
    }
    Vector3 project(Vector3 p) const {
        if (!contains(p)) return p;
        const double u=(p.x-x0)/cell,v=(p.y-y0)/cell;
        const int x=std::min(int(u),columns-1),y=std::min(int(v),rows-1);
        const double a=u-x,b=v-y;
        p.z=node(x,y)*(1.-std::max(a,b))+node(x+1,y+1)*std::min(a,b)+
            (a>b ? node(x+1,y)*(a-b) : node(x,y+1)*(b-a));
        return p;
    }
    // Compare the steepest of both triangle gradients with a percentage grade.
    bool permits(int x,int y,int grade) const {
        const double a=node(x,y),b=node(x+1,y),c=node(x,y+1),d=node(x+1,y+1);
        auto square=[](double n){return n*n;};
        return std::max(square(b-a)+square(d-b),square(c-a)+square(d-c))*10000.<=square(double(grade)*cell);
    }
    bool buildable(Barrier box) const {
        if (!enabled()) return true;
        if (!box.valid() || box.x0<x0 || box.y0<y0 || box.x1>x0+columns*cell || box.y1>y0+rows*cell) return false;
        for (int y=int((box.y0-y0)/cell);y<rows && y0+y*cell<box.y1;++y)
            for (int x=int((box.x0-x0)/cell);x<columns && x0+x*cell<box.x1;++x)
                if (!permits(x,y,buildGrade)) return false;
        return true;
    }
    // Merge steep cells into rectangular navigation exclusions in stable row order.
    std::vector<Barrier> exclusions() const {
        std::vector<Barrier> result;
        for (int y=0;y<rows;++y) for (int x=0;x<columns;) {
            if (permits(x,y,walkGrade)) { ++x; continue; }
            const int first=x;
            do ++x; while (x<columns && !permits(x,y,walkGrade));
            Barrier b{x0+first*cell,y0+y*cell,x0+x*cell,y0+(y+1)*cell};
            auto it=std::find_if(result.begin(),result.end(),[&](Barrier prior){
                return prior.x0==b.x0 && prior.x1==b.x1 && prior.y1==b.y0;
            });
            if (it==result.end()) result.push_back(b);
            else it->y1=b.y1;
        }
        return result;
    }
    // A line and the surface are affine between grid edges and diagonals.
    // Checking those crossings catches even narrow ridges without ray marching.
    bool clearSight(Vector3 a,Vector3 b) const {
        if (!enabled()) return true;
        if (!contains(a) || !contains(b)) return false;
        auto clear=[&](double t) {
            Vector3 p{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
            return project(p).z<p.z+100.;
        };
        auto crossings=[&](double from,double to) {
            if (from==to) return true;
            for (int edge=int(std::floor(std::min(from,to)))+1;edge<std::max(from,to);++edge)
                if (!clear((edge-from)/(to-from))) return false;
            return true;
        };
        const double ax=(a.x-x0)/cell,ay=(a.y-y0)/cell,bx=(b.x-x0)/cell,by=(b.y-y0)/cell;
        return clear(0) && clear(1) && crossings(ax,bx) && crossings(ay,by) && crossings(ax-ay,bx-by);
    }
    // Closest positive ray intersection for cursor orders, using the same triangles.
    bool hit(Vector3 origin,Vector3 ray,Vector3& point) const {
        if (!enabled() || !origin.valid() || !ray.valid()) return false;
        double nearest=std::numeric_limits<double>::infinity();
        for (int y=0;y<rows;++y) for (int x=0;x<columns;++x) {
            const auto base=vertex(x,y);
            const double rise=node(x+1,y+1)-base.z;
            for (int half=0;half<2;++half) {
                const double dx=half ? rise-(node(x,y+1)-base.z) : node(x+1,y)-base.z;
                const double dy=rise-dx;
                const double divisor=ray.z*cell-ray.x*dx-ray.y*dy;
                if (std::abs(divisor)<1.e-10) continue;
                const double t=((base.z-origin.z)*cell+(origin.x-base.x)*dx+(origin.y-base.y)*dy)/divisor;
                if (!(t>0 && t<nearest)) continue;
                const double u=origin.x+t*ray.x-base.x,v=origin.y+t*ray.y-base.y;
                if (u<0 || v<0 || u>cell || v>cell || (half ? u>v : v>u)) continue;
                nearest=t;
                point={base.x+u,base.y+v,origin.z+t*ray.z};
            }
        }
        return std::isfinite(nearest);
    }
};
}
