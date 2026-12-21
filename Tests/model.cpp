#include "RTSModel.h"
#include <cassert>
#include <cstdio>
int main() {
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
