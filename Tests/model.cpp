#include "RTSModel.h"
#include <cassert>
#include <cstdio>
#include <limits>

static void spatialTests() {
    using namespace rts;
    const double inf=std::numeric_limits<double>::infinity();
    const double nan=std::numeric_limits<double>::quiet_NaN();
    Model m;
    Bounds box{{-10,-10,-20},{10,10,20}};
    assert(!m.configure(20,{{1,0}},{{0,0,0},{0,1,1}}));
    assert(!m.configure(20,{{1,0}},{{-1,-1,-1},{1,inf,1}}));
    assert(!m.configure(20,{{1,0,{{0,0,21}}}},box));
    assert(!m.configure(20,{{1,0,{{},false,true,4,1}}},box));
    assert(m.configure(20,{{1,0},{2,0,{{0,0,-5},false,true,-5,-5}},
        {3,0,{{},true}},{4,1},{5,0,{{0,0,4},false,true,2,6}}},box));
    m.setPaused(true);
    auto run=[&](Command c,Result expected) {
        assert(m.submit(c) && m.step());
        const auto events=m.drain();
        assert(events.size()==1 && events[0].result==expected);
        return events.front().id;
    };
    assert(m.submit({Action::SpawnAt,7,1,0,{{3,4,12},{}}}));
    m.advance(1);
    assert(m.state().empty() && m.step());
    assert(m.drain().at(0).id==1);
    assert(m.nearby({},13).size()==1 && m.nearby({},12.99).empty());
    assert(m.nearby({},5,DistanceMode::XY).at(0)==1);
    assert(m.nearby({3,4,12},0).size()==1);
    assert(m.nearby({},-1).empty() && m.nearby({nan,0,0},10).empty());
    assert(m.nearby({},inf).empty());
    run({Action::SpawnAt,7,1,0,{{11,0,0},{}}},Result::OutsideBounds);
    run({Action::SpawnAt,7,1,0,{{0,nan,0},{}}},Result::Invalid);
    run({Action::Teleport,8,0,1},Result::Forbidden);
    run({Action::Rotate,8,0,1},Result::Forbidden);
    run({Action::Teleport,7,0,1,{{0,0,21},{}}},Result::OutsideBounds);
    assert(m.state().at(1).transform.position.z==12);
    run({Action::Rotate,7,0,1,{{},{0,0,0,0}}},Result::Invalid);
    run({Action::Rotate,7,0,1,{{},{0,inf,0,1}}},Result::Invalid);
    run({Action::Rotate,7,0,1,{{},{0,0,3,4}}},Result::Rotated);
    run({Action::Teleport,7,0,1,{{-10,10,20},{}}},Result::Teleported);
    const auto& pose=m.state().at(1).transform;
    assert(pose.position.x==-10 && pose.position.z==20);
    assert(std::abs(pose.rotation.z-.6)<1e-12 && std::abs(pose.rotation.w-.8)<1e-12);
    assert(run({Action::Spawn,7,2,0},Result::Created)==2);
    assert(m.state().at(2).transform.position.z==-5);
    run({Action::Teleport,7,0,2},Result::Restricted);
    run({Action::SpawnAt,7,2,0},Result::Restricted);
    run({Action::Spawn,7,3,0},Result::Created);
    run({Action::Teleport,7,0,3},Result::Restricted);
    run({Action::Rotate,7,0,3},Result::Restricted);
    assert((m.nearby({},30)==std::vector<Id>{1,2,3}));
    run({Action::Destroy,7,0,3},Result::Removed);
    run({Action::Teleport,7,0,3},Result::Missing);
    run({Action::Spawn,7,4,0},Result::Created);
    assert(m.submit({Action::Rotate,7,0,4}) && m.step());
    const auto events=m.drain();
    assert(events.size()==2 && events[0].result==Result::Expired && events[1].result==Result::Missing);
    run({Action::Spawn,7,5,0},Result::Created);
    run({Action::Teleport,7,0,5,{{0,0,6},{}}},Result::Teleported);
    run({Action::Teleport,7,0,5,{{0,0,7},{}}},Result::Restricted);
    std::puts("RTS spatial tests passed");
}

int main() {
    spatialTests();
    using namespace rts;
    Model m;
    Command spawn{Action::Spawn,7,1,0};
    assert(!m.submit(spawn));
    assert(!m.configure(0,{{1,1}}));
    assert(!m.configure(20,{{1,1},{1,2}}));
    assert(m.configure(20,{{1,2},{2,0}}));
    assert(m.submit(spawn));
    m.advance(.025);
    assert(m.state().empty());
    m.advance(.025);
    assert(m.state().at(1).owner==7 && m.drain().at(0).result==Result::Created);
    m.submit({Action::Destroy,8,0,1});
    m.advance(.05);
    assert(m.drain().at(0).result==Result::Forbidden && m.state().at(1).age==1);
    m.submit({Action::Destroy,7,0,1});
    m.submit({Action::Spawn,7,2,0});
    m.advance(.05);
    auto events=m.drain();
    assert(events.size()==3 && events[0].result==Result::Expired &&
           events[1].result==Result::Missing && events[2].id==2);
    m.submit({Action::Destroy,7,0,2});
    m.submit({Action::Spawn,7,99,0});
    m.advance(1);
    events=m.drain();
    assert(events.at(0).result==Result::Removed && events.at(1).result==Result::Invalid);
    assert(m.state().empty() && m.time()==11);
    m.advance(.05);
    assert(m.time()==19);
    for(int i=0;i<1024;++i) assert(m.submit(spawn));
    assert(!m.submit(spawn));
    Model clockTest;
    assert(clockTest.configure(20,{{1,2}}));
    assert(!clockTest.step());
    clockTest.advance(.025);
    clockTest.setPaused(true);
    assert(clockTest.submit(spawn));
    clockTest.advance(60);
    assert(clockTest.time()==0 && clockTest.queued()==1);
    assert(clockTest.step() && clockTest.time()==1 && clockTest.queued()==0);
    assert(clockTest.state().at(1).age==0);
    clockTest.advance(10);
    assert(clockTest.step() && clockTest.state().at(1).age==1);
    clockTest.setPaused(false);
    clockTest.advance(.025);
    assert(clockTest.time()==3 && clockTest.state().empty());
    assert(clockTest.drain().at(1).result==Result::Expired);
    std::puts("RTS diagnostics tests passed");
    std::puts("RTS lifecycle tests passed");
}
