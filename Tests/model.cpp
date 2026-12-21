#include "RTSModel.h"
#include "RTSSelection.h"
#include "RTSPresentation.h"
#include "RTSCameraRig.h"
#include <cassert>
#include <cstdio>
#include <limits>

static void presentationTests() {
    using namespace rts;
    Model m;
    assert(m.configure(20,{{1,0},{2,1}}));
    std::map<Id,Entity> visible;
    int changes=0;
    auto sync=[&] {
        changes=0;
        presentChanges(m,m.drain(),[&](Id id,const Entity* entity) {
            ++changes;
            if (entity) visible.insert_or_assign(id,*entity);
            else visible.erase(id);
        });
    };
    m.submit({Action::Spawn,7,1,0});
    m.submit({Action::Spawn,8,2,0});
    m.advance(.05);
    sync();
    assert(changes==2 && visible.size()==2 && visible.at(2).owner==8);
    m.setPaused(true);
    m.submit({Action::Teleport,7,0,1,{{-11,22,33},{}}});
    m.submit({Action::Rotate,7,0,1,{{},{0,0,1,0}}});
    sync();
    assert(changes==0 && visible.at(1).transform.position.z==0);
    assert(m.step());
    sync();
    assert(changes==2 && visible.size()==1);
    assert(visible.at(1).transform.position.z==33 && visible.at(1).transform.rotation.z==1);
    m.submit({Action::Destroy,8,0,1});
    assert(m.step());
    sync();
    assert(changes==0 && visible.size()==1);
    m.submit({Action::Destroy,7,0,1});
    m.submit({Action::Spawn,8,2,0});
    m.setPaused(false);
    m.advance(.1);
    sync();
    assert(changes==2 && visible.empty());
    std::puts("RTS presentation tests passed");
}

static void cameraTests() {
    using namespace rts;
    CameraRig a,b;
    assert(!a.configure({{0,0,0},{0,0,1}},{}));
    assert(a.configure({{-1000,-1000,-50},{1000,1000,50}},{0,0,10}));
    assert(!a.goTo({0,0,51}) && a.focus.z==10);
    assert(!a.goTo({std::numeric_limits<double>::quiet_NaN(),0,0}));
    CameraInput input;
    input.forward=1;
    for(int i=0;i<6;++i) a.update(input,1.0/60);
    b.update(input,.1);
    assert(std::abs(a.focus.x-b.focus.x)<1e-8);
    assert(a.focus.z==10 && b.focus.z==0);
    a.reset({});
    input.right=1;
    a.update(input,.1);
    assert(std::abs(std::hypot(a.focus.x,a.focus.y)-b.focus.x)<1e-8);
    input.fast=true;
    for(int i=0;i<10;++i) a.update(input,.1);
    assert(a.focus.x==1000 && a.focus.y==1000);
    input={};
    input.wheel=100;
    input.tilt=1;
    for(int i=0;i<20;++i) a.update(input,.1);
    assert(a.distance==300 && a.pitch==-25);
    input.wheel=-100;
    input.tilt=-1;
    for(int i=0;i<20;++i) a.update(input,.1);
    assert(a.distance==12000 && a.pitch==-85);
    a.reset({4,5,6});
    assert(a.yaw==0 && a.pitch==-55 && a.distance==2400 && a.focus.z==6);
    input={};
    input.dragX=.05;
    input.dragY=.05;
    a.update(input,.016);
    assert(a.focus.x>4 && a.focus.y<5 && a.focus.z==6);
    assert(CameraRig::edge(-1,500)==0 && CameraRig::edge(500,500)==0);
    assert(CameraRig::edge(0,500)==-1 && CameraRig::edge(484,500)==1);
    assert(CameraRig::edge(16,500)==0 && CameraRig::edge(4,20)==0);
    a.reset({});
    input={};
    input.turn=1;
    for(int i=0;i<10;++i) a.update(input,.1);
    input={};
    input.forward=1;
    a.update(input,.1);
    assert(std::abs(a.focus.x)<1e-8 && a.focus.y>0);
    const auto eye=a.eye();
    assert(eye.z>0 && eye.y<a.focus.y);
    assert(std::abs(std::hypot(eye.y-a.focus.y,eye.z)-a.distance)<1e-8);
    std::puts("RTS camera tests passed");
}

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

static void selectionTests() {
    using namespace rts;
    Selection s;
    assert(!s.save(10) && !s.recall(10));
    s.apply({0,1,2},SelectionOp::Replace);
    s.apply({2,3},SelectionOp::Add);
    assert((s.ids()==SelectionIds{1,2,3}));
    assert(s.save(0));
    s.apply({2,4},SelectionOp::Toggle);
    assert((s.ids()==SelectionIds{1,3,4}));
    s.save(9);
    s.forget(1);
    s.forget(3);
    assert(s.recall(0) && s.ids()==SelectionIds{2});
    assert(s.recall(9,true) && (s.ids()==SelectionIds{2,4}));
    s.apply({},SelectionOp::Replace);
    assert(s.ids().empty() && s.save(0) && s.recall(0) && s.ids().empty());
    const SelectionRect a{10,20,13,24},b{50,100,20,10},c{10,20,11,21};
    assert(a.drag() && b.drag() && !c.drag());
    assert(b.contains(20,100) && !b.contains(51,15));
    const Bounds box{{-1,-1,-1},{1,1,1}};
    double t=100;
    assert(!rayBox({2,0,5},{0,0,-1},box,t));
    assert(!rayBox({0,0,5},{0,0,1},box,t));
    assert(rayBox({0,0,5},{0,0,-.5},box,t) && t==8);
    assert(rayBox({0,0,5},{0,0,-1},box,t) && t==4);
    assert(!rayBox({0,0,5},{0,0,-1},box,t));
    assert(rayBox({0,0,0},{1,0,0},box,t) && t==0);
    std::puts("RTS selection tests passed");
}

int main() {
    selectionTests();
    presentationTests();
    cameraTests();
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
