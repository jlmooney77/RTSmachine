#pragma once
#include <algorithm>
#include <array>
#include <string>

namespace rts::prefs {
enum Field { Speed, Invert, Edge, Grid, Layout, Contrast, Captions, TextSize, Count };
struct Values {
    std::array<int,Count> data{100,0,0,1,0,0,1,100};
    static constexpr int low(int i) { return i==Speed?50:i==TextSize?100:0; }
    static constexpr int high(int i) { return i==Speed || i==TextSize?150:i==Layout?2:1; }
    static constexpr int step(int i) { return i==Speed || i==TextSize?25:1; }
    bool valid() const {
        for (int i=0;i<Count;++i)
            if (data[i]<low(i) || data[i]>high(i) || data[i]%step(i)) return false;
        return true;
    }
    void change(int i,int direction) {
        if (i<0 || i>=Count) return;
        int& v=data[i];
        v+=direction<0?-step(i):step(i);
        if (v>high(i)) v=low(i);
        if (v<low(i)) v=high(i);
    }
    bool compact(bool authored) const { return data[Layout]==0?authored:data[Layout]==1; }
    std::string encode() const {
        std::string result="1";
        for (int v:data) result+=","+std::to_string(v);
        return result;
    }
    bool decode(const std::string& text) {
        if (text.empty() || text.size()>40 || text[0]!='1') return false;
        Values next;
        size_t pos=1;
        for (int& v:next.data) {
            if (pos>=text.size() || text[pos++]!=',') return false;
            v=0;
            while (pos<text.size() && text[pos]>='0' && text[pos]<='9') {
                v=v*10+text[pos++]-'0';
                if (v>150) return false;
            }
        }
        if (!next.valid() || next.encode()!=text) return false;
        *this=next;
        return true;
    }
};

struct Panel {
    double scale,left,top;
    static constexpr int standard=Count,comfort=Count+1,cancel=Count+2,save=Count+3;
    Panel(double w,double h) {
        scale=std::max(.01,std::min(w/680.,h/620.));
        left=(w-600*scale)/2;
        top=(h-574*scale)/2;
    }
    int hit(double x,double y) const {
        x=(x-left)/scale; y=(y-top)/scale;
        if (!(x>=24 && x<576)) return -1;
        if (y>=80 && y<432 && int(y-80)%44<40) return int(y-80)/44;
        if (y>=444 && y<484) return x<294?standard:x>=306?comfort:-1;
        if (y>=500 && y<540) return x<294?cancel:x>=306?save:-1;
        return -1;
    }
};
}
