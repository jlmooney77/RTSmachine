// Controlled CPU workload. Time only simulation steps, outside rendering and network IO.
#include "RTSReference.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>

namespace {
void require(bool ok) {
    if (!ok) throw std::runtime_error("Invalid movement fixture");
}

void measure(int count,bool traffic) {
    using namespace rts;
    Model model;
    require(model.configure(20,referenceTypes()));
    if (traffic) require(model.bindNavigation({5,600,90,4}));
    model.setPaused(true);
    for (int i=0;i<count;++i)
        require(model.submit({Action::SpawnAt,1,3,0,{{(i%16)*250.,(i/16)*250.,0},{}}}));
    require(model.step());
    model.drain();
    for (int i=0;i<count;++i)
        require(model.submit({Action::Move,1,0,Id(i+1),{{(i%16)*250.+18000.,(i/16)*250.,0},{}}}));
    using Clock=std::chrono::steady_clock;
    std::vector<double> us;
    for (int tick=0;tick<220;++tick) {
        const auto start=Clock::now();
        require(model.step());
        const auto end=Clock::now();
        if (tick>=20) us.push_back(std::chrono::duration<double,std::micro>(end-start).count());
        const auto events=model.drain();
        int moved=0;
        for (const auto& e:events)
            if (e.result==Result::Moved) require(e.id==Id(++moved));
        require(moved==count);
    }
    for (int i=0;i<count;++i) {
        auto p=model.state().at(i+1).transform.position;
        require(p.x==(i%16)*250.+220.*model.definition(3)->speed/20. && p.y==(i/16)*250.);
    }
    std::sort(us.begin(),us.end());
    std::printf("%d %d %.4f %.4f\n",count,int(traffic),(us[99]+us[100])/2.,us[189]);
}
}

int main() {
    for (int count:{2,64,256})
        for (bool traffic:{false,true}) measure(count,traffic);
}
