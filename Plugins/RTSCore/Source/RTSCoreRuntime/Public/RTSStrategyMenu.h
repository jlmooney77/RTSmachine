#pragma once
#include <algorithm>

namespace rts {
// Logical pixels on a centered 960 x 540 canvas. Drawing and input share geometry.
struct StrategyMenu {
    static constexpr int rows=7;
    enum Control { none=-1, open=10, previous, next, practice, host, close };
    int index=0;
    int first() const { return index/rows*rows; }
    void move(int delta,int count) {
        index=count>0 ? ((index+delta)%count+count)%count : 0;
    }
    void page(int delta,int count) {
        if (count<=0) { index=0; return; }
        const int pages=(count+rows-1)/rows;
        index=((index/rows+delta+pages)%pages)*rows;
    }
    struct Rect {
        float x,y,w,h;
        bool contains(float px,float py) const { return px>=x && px<x+w && py>=y && py<y+h; }
    };
    static Rect rect(int id) {
        switch (id) {
        case open: return {382,12,196,32};
        case previous: return {98,386,120,32};
        case next: return {226,386,120,32};
        case practice: return {382,378,230,40};
        case host: return {622,378,230,40};
        case close: return {774,60,78,30};
        default: return {98,126.f+id*36.f,248,32};
        }
    }
    int hit(float x,float y,int count,bool visible) const {
        if (!visible) return rect(open).contains(x,y) ? open : none;
        for (int i=0;i<rows && first()+i<count;++i) if (rect(i).contains(x,y)) return i;
        for (int i=previous;i<=close;++i) if (rect(i).contains(x,y)) return i;
        return none;
    }
};
}
