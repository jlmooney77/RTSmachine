#include "RTSModel.h"
#include "RTSTacticalMap.h"
#include "RTSPreferences.h"
#include "RTSEndpoint.h"
#include "RTSLobby.h"
#include "RTSPlayerSessions.h"
#include "RTSMatchSave.h"
#include "RTSReplayViewer.h"
#include "RTSBalance.h"
#include <chrono>
#include "RTSIntelligence.h"
#include "RTSCampaign.h"
#include "RTSCampaignSave.h"
#include "RTSGamepad.h"
#include "RTSStrategyMenu.h"
#include "RTSCommandPanel.h"
#include "RTSReference.h"
#include "RTSFaction.h"
#include "RTSMission.h"
#include "RTSClientView.h"
#include "RTSScript.h"
#include "RTSSelection.h"
#include "RTSPresentation.h"
#include "RTSCameraRig.h"
#include "RTSSharedPlayback.h"
#include <cassert>
#include <fstream>
#include <sstream>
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

    // Only the first copy feeds a local view. Neither observation nor clearing
    // that view on reconnect may affect subsequent authoritative ticks.
    Model headless=m;
    for (int tick=0;tick<12;++tick) {
        if (tick==4) visible.clear();
        const Command move{Action::Teleport,7,0,1,{{double(tick),0,0},{}}};
        assert(m.submit(move) && headless.submit(move));
        assert(m.step() && headless.step());
        sync();
        headless.drain();
        assert(visible.at(1).transform.position.x==tick);
        assert(m.diagnosticHash()==headless.diagnosticHash());
    }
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

static void movementTests() {
    using namespace rts;
    Model m;
    assert(!m.configure(20,{{1,0,{},0}}));
    assert(!m.configure(20,{{1,0}}, {},{{0,0,0,1}}));
    assert(!m.configure(20,{{1,0}}, {},std::vector<Barrier>(33,{1,1,2,2})));
    assert(m.configure(20,{{1,0},{2,0,{{},true}},{3,0,{{},false,true,0,0}},{4,2}}));
    m.setPaused(true);
    for(int key=1;key<=4;++key) assert(m.submit({Action::Spawn,7,key,0}));
    assert(m.step());
    m.drain();
    auto order=[&](Action a,Id id,Vector3 p,int owner=7,bool hold=false) {
        assert(m.submit({a,owner,0,id,{p,{}},hold}));
    };
    auto tick=[&](Result first) {
        assert(m.step());
        const auto events=m.drain();
        assert(!events.empty() && events.front().result==first);
    };
    order(Action::Move,1,{300,400,0});
    order(Action::AppendMove,1,{300,400,100});
    order(Action::Move,2,{100,0,0});
    order(Action::Move,3,{0,0,1});
    order(Action::Move,4,{100,0,0});
    m.advance(30);
    assert(!m.route(1));
    assert(m.step());
    auto batch=m.drain();
    assert(batch[0].result==Result::Moving && batch[1].result==Result::Queued);
    assert(batch[2].result==Result::Restricted && batch[3].result==Result::Restricted);
    assert(m.route(4) && m.route(1)->size()==2);
    const auto& pose=m.state().at(1).transform;
    assert(pose.position.x==15 && pose.position.y==20);
    assert(std::abs(2*pose.rotation.w*pose.rotation.z-.8)<1e-8);
    std::vector<Id> refreshed;
    presentChanges(m,batch,[&](Id id,const Entity*){refreshed.push_back(id);});
    assert((refreshed==std::vector<Id>{1,4}));
    order(Action::Stop,1,{},8);
    assert(m.step());
    batch=m.drain();
    assert(batch.front().result==Result::Expired && batch[1].result==Result::Forbidden && !m.route(4));
    order(Action::Move,1,{100001,0,0});
    tick(Result::OutsideBounds);
    assert(m.route(1)->size()==2);
    order(Action::Move,1,{std::numeric_limits<double>::infinity(),0,0});
    tick(Result::Invalid);
    order(Action::Stop,1,{});
    tick(Result::Stopped);
    assert(!m.route(1) && pose.position.x==60);
    order(Action::Move,1,{60,80,10});
    order(Action::AppendMove,1,{75,80,0},7,true);
    tick(Result::Moving);
    assert(!m.route(1) && pose.position.z==10 && pose.position.x==75);
    order(Action::Move,1,{75,80,100});
    tick(Result::Moving);
    assert(pose.position.z==35 && pose.rotation.y<0);
    order(Action::Move,1,{100,80,35});
    tick(Result::Moving);
    assert(!m.route(1) && pose.position.x==100);
    order(Action::Move,1,{1000,0,0});
    order(Action::Teleport,1,{1,2,3});
    tick(Result::Moving);
    assert(!m.route(1) && pose.position.x==1);
    order(Action::Move,1,{1000,0,0});
    order(Action::Destroy,1,{});
    tick(Result::Moving);
    assert(!m.route(1));
    order(Action::Move,1,{});
    tick(Result::Missing);
    for (int i=0;i<257;++i) order(Action::AppendMove,3,{5000,0,0});
    assert(m.step());
    batch=m.drain();
    assert(batch.at(256).result==Result::RouteFull && m.route(3)->size()==256);

    Model blocked;
    const Barrier wall{100,-100,200,100};
    assert(blocked.configure(10,{{1,0,{},1000}}, {},{wall}));
    blocked.submit({Action::Spawn,9,1,0});
    blocked.submit({Action::Move,9,0,1,{{350,0,250},{}}});
    blocked.advance(.1);
    assert(blocked.route(1) && blocked.route(1)->size()>=3);
    blocked.drain();
    blocked.submit({Action::Move,9,0,1,{{150,0,50},{}}});
    for (int i=0;i<10;++i) {
        blocked.advance(.1);
        auto e=blocked.drain();
        if (i==0) assert(e.front().result==Result::Blocked && blocked.route(1));
        assert(!wall.intersects(blocked.state().at(1).transform.position,blocked.state().at(1).transform.position));
    }
    const auto end=blocked.state().at(1).transform.position;
    assert(end.x==350 && end.z==250 && !blocked.route(1));
    Navigation nav;
    assert(nav.setup({{-500,-100,-5},{500,100,5}},{wall}));
    assert(nav.plan({},{300,0,0}).empty());
    assert(nav.setup({}, {wall,{250,-10,275,175}}));
    auto path=nav.plan({},{400,0,10});
    assert(path.size()>1);
    Vector3 last{};
    for(auto point:path) {
        assert(nav.clear(last,point.position));
        last=point.position;
    }
    assert(!nav.setup({}, {wall},-1));
    assert(nav.setup({}, {wall},50));
    assert(nav.plan({},{60,0,0}).empty());
    auto padded=nav.plan({},{400,0,0});
    assert(padded.size()==3 && std::abs(padded.front().position.y)>150);
    Model fast;
    assert(fast.configure(20,{{1,0,{},20000}}, {},{wall}));
    fast.submit({Action::Spawn,1,1,0});
    fast.submit({Action::Move,1,0,1,{{350,0,0},{}}});
    fast.advance(.05);
    assert(!fast.route(1) && fast.state().at(1).transform.position.x==350);
    std::puts("RTS movement tests passed");
}

static void scriptTests() {
    using namespace rts;
    assert(scriptName("Move_2-a") && !scriptName("../x") && !scriptName("a.rts"));
    Script s;
    assert(!compileScript("",s.code).empty());
    for (const char* bad:{"RTSRun Other", "Quit", "RTSWait 0", "RTSSelect 1.2",
            "RTSSelect 2147483648", "RTSMove nan 0 1", "RTSMove 0 0", "RTSStats | Quit",
            "RTSRepeat 2", "RTSEnd", "RTSRepeat 2\nRTSRepeat 3", "RTSEcho",
            "RTSRepeat 100\nRTSStats\nRTSStats\nRTSStats\nRTSEnd"}) {
        assert(!compileScript(std::string("RTSPause\n")+bad,s.code).empty());
        assert(s.code.empty());
    }
    assert(compileScript("# test\r\nRTSRepeat 2\nRTSMove -1.5 0 1\nRTSWait 2\nRTSEnd\nRTSEcho all done",s.code).empty());
    int moves=0;
    bool done=false;
    auto dispatch=[&](const ScriptLine& op){
        if (op.name=="RTSMove") { assert(op.args[0]==-1.5); ++moves; }
        else done=op.message=="all done";
    };
    s.pump(dispatch);
    Model clockModel;
    assert(clockModel.configure(20,{{1,0}}));
    auto tick=[&]{ s.tick(dispatch); if (done) clockModel.setPaused(true); };
    clockModel.advance(.05,tick);
    assert(moves==1 && !done);
    clockModel.advance(.3,tick);
    assert(moves==2 && done && !s.active() && clockModel.time()==4);
    std::puts("RTS script tests passed");
}

static void snapshotTests() {
    using namespace rts;
    Model server;
    assert(server.configure(20,{{1,0},{2,2}}));
    server.setPaused(true);
    server.submit({Action::Spawn,7,1,0});
    server.submit({Action::Spawn,8,2,0});
    assert(server.step());
    server.drain();
    // A late subscriber starts from current state without replaying creation.
    auto replica=server.state();
    auto publish=[&] {
        int writes=0;
        presentChanges(server,server.drain(),[&](Id id,const Entity* value){
            ++writes;
            if (value) replica.insert_or_assign(id,*value);
            else replica.erase(id);
        });
        return writes;
    };
    server.submit({Action::Destroy,8,0,1});
    assert(server.step() && publish()==0 && replica.size()==2);
    server.submit({Action::Move,7,0,1,{{0,0,100},{}}});
    assert(server.step() && publish()==2 && replica.size()==1);
    assert(replica.at(1).owner==7 && replica.at(1).transform.position.z==25);
    assert(server.step() && server.step() && publish()==1);
    assert(replica.at(1).transform.position.z==75);
    server.submit({Action::Destroy,7,0,1});
    assert(server.step() && publish()==1 && replica.empty());
    std::puts("RTS snapshot tests passed");
}

static void multiplayerTests() {
    using namespace rts;
    ClientView view;
    Entity e{7,1,0,0};
    assert(view.receive(10,5,e));
    e.transform={{100,200,300},{0,0,0,-1}};
    assert(view.receive(10,6,e) && !view.receive(10,5,e));
    auto noop=[](auto,const auto&){};
    view.advance(.05,noop);
    const auto& pose=view.visible.at(10).transform;
    assert(pose.position.y==100 && pose.rotation.w==1);
    e.transform.position.z=600;
    view.receive(10,9,e);
    view.advance(.5,noop);
    assert(pose.position.z==600 && view.active.empty());
    e.discontinuity=10;
    e.transform.position.z=-600;
    view.receive(10,11,e);
    assert(pose.position.z==-600 && view.active.empty());
    view.forget(10);
    assert(view.visible.empty() && view.tracks.empty());
    assert(validOrder(Action::Move,{},2,1,1));
    assert(!validOrder(Action::Stop,{},2,2,1));
    assert(!validOrder(Action::Spawn,{},3,2,1));
    assert(!validOrder(Action::Move,{},3,2,1025));
    assert(!validOrder(Action::Move,{0,0,std::numeric_limits<double>::infinity()},3,2,1));
    Model server;
    assert(server.configure(20,{{1,0}}));
    server.submit({Action::Spawn,7,1,0});
    server.submit({Action::Spawn,8,1,0});
    server.advance(.05);
    server.drain();
    server.submit({Action::Move,7,0,1,{{100,0,0},{}},false,1});
    server.submit({Action::Move,8,0,2,{{0,100,0},{}},false,1});
    server.submit({Action::Stop,8,0,1,{},false,2});
    server.advance(.05);
    const auto events=server.drain();
    assert(events.at(2).request==2 && events.at(2).result==Result::Forbidden);
    assert(server.state().at(1).transform.position.x==25 && server.state().at(2).transform.position.y==25);
    std::puts("RTS multiplayer tests passed");
}

static void capabilityTests() {
    using namespace rts;
    auto types=prototypeTypes();
    Model model;
    assert(!model.definition(3));
    auto invalid=types;
    invalid[2].attributes.gatherRate=0;
    assert(!model.configure(20,invalid));
    invalid=types;
    invalid[2].spatial.stationary=true;
    assert(!model.configure(20,invalid));
    invalid=types;
    invalid[3].attributes.productKey=99;
    assert(!model.configure(20,invalid));
    invalid[3].attributes.productKey=4;
    assert(!model.configure(20,invalid));
    invalid=types;
    invalid[3].spatial.stationary=false;
    assert(!model.configure(20,invalid));
    invalid=types;
    invalid[4].attributes.rangeCm=std::numeric_limits<double>::infinity();
    assert(!model.configure(20,invalid));
    invalid[4].attributes.rangeCm=0;
    assert(!model.configure(20,invalid));
    invalid=types;
    invalid[4].attributes.cooldownTicks=-1;
    assert(!model.configure(20,invalid));
    invalid=types;
    invalid[0].attributes.maxHealth=0;
    assert(!model.configure(20,invalid));
    assert(model.definitions().empty() && model.configure(20,types));
    types[2].attributes.cargoCapacity=0;
    assert(model.definition(3)->attributes.cargoCapacity==50);
    assert(model.definition(3)->supports(Capability::Gather));
    assert(model.definition(3)->supports(Capability::Build));
    assert(!model.definition(3)->supports(Capability::Attack));
    assert(model.definition(4)->supports(Capability::Produce));
    assert(!model.definition(4)->supports(Capability::Move));
    assert(model.definition(5)->supports(Capability::Attack));
    assert(model.definition(5)->supports(Capability::Move));
    assert(!model.definition(99));
    model.setPaused(true);
    assert(model.submit({Action::Spawn,7,4,0}));
    assert(model.submit({Action::Spawn,7,3,0}));
    assert(model.step());
    model.drain();
    for (auto action:{Action::Move,Action::AppendMove,Action::Teleport,Action::Rotate,Action::Stop}) {
        assert(model.submit({action,7,0,1,{{100,0,0},{}}}));
        assert(model.step());
        assert(model.drain().at(0).result==Result::Restricted);
    }
    assert(!model.route(1));
    assert(model.submit({Action::Move,7,0,2,{{100,0,0},{}}}));
    assert(model.submit({Action::Destroy,7,0,1}));
    assert(model.step());
    assert(!model.state().count(1) && model.state().at(2).transform.position.x==17.5);
    std::puts("RTS capability tests passed");
}

static void economyTests() {
    using namespace rts;
    Model model;
    assert(model.configure(20,prototypeTypes()));
    auto& bank=model.economy();
    const std::vector<Resource> resources={{1,500,600},{2,250,300}};
    assert(!bank.open(1));
    assert(!bank.configure({},{}));
    assert(!bank.configure({{1,4,3}},{}));
    assert(!bank.configure({{1,1,10},{1,2,10}},{}));
    assert(!bank.configure(resources,{{5,{{3,1}}}}));
    assert(!bank.configure(resources,{{5,{{1,0}}}}));
    assert(!bank.configure(resources,{{5,{{1,2},{1,2}}}}));
    assert(!bank.configure(resources,{{5,{{1,601}}}}));
    assert(!bank.configure(resources,{{5,{{1,1}}},{5,{{2,1}}}}));
    assert(bank.configure(resources,{{5,{{1,300},{2,100}}},{4,{{1,5},{2,280}}}}));
    assert(!bank.configure(resources,{}));
    assert(bank.open(7) && bank.open(8) && !bank.open(7));
    assert(!bank.submit(99,5,1) && !bank.submit(7,99,1));
    const auto* a=bank.find(7);
    const auto* b=bank.find(8);
    model.setPaused(true);
    assert(bank.submit(7,4,1));
    assert(!bank.submit(7,4,1));
    assert(bank.submit(7,5,2) && bank.submit(7,5,3));
    assert(bank.submit(8,5,1,true));
    model.advance(1.);
    assert(a->available.at(1)==500 && bank.drain().empty());
    assert(model.step());
    auto results=bank.drain();
    assert(results.size()==4 && results[0].result==TradeResult::Insufficient);
    assert(results[1].result==TradeResult::Reserved && results[2].result==TradeResult::Insufficient);
    assert(results[3].result==TradeResult::Missing && b->available.at(1)==500);
    assert(a->available.at(1)==200 && a->available.at(2)==150);
    assert(a->reservations.at(5)==1 && a->held.at(1)==300);
    assert(!bank.credit(7,1,101) && !bank.credit(7,1,-1));
    assert(!bank.credit(7,1,std::numeric_limits<int>::max()));
    assert(bank.credit(7,1,100));
    assert(bank.submit(7,5,4,true) && bank.submit(7,5,5,true));
    assert(model.step());
    results=bank.drain();
    assert(results.size()==2 && results[0].result==TradeResult::Refunded &&
        results[1].result==TradeResult::Missing);
    assert(a->available.at(1)==600 && a->available.at(2)==250 && !a->held.at(1));
    assert(a->reservations.at(5)==0 && !bank.submit(7,5,2));
    assert(bank.credit(8,2,30) && bank.submit(8,4,2));
    assert(model.step() && b->available.at(2)==0 && b->available.at(1)==495);
    std::puts("RTS economy tests passed");
}

static void harvestTests() {
    using namespace rts;
    auto defs=prototypeTypes();
    Model m;
    defs[5].spatial.stationary=false;
    assert(!m.configure(20,defs));
    defs[5].spatial.stationary=true;
    defs[5].stock=0;
    assert(!m.configure(20,defs));
    defs[5].stock=125;
    assert(m.configure(20,defs));
    assert(m.economy().configure({{1,500,2000},{2,250,1000}},{}));
    assert(m.economy().open(7));
    m.setPaused(true);
    m.submit({Action::Spawn,7,3,0});
    m.submit({Action::SpawnAt,8,6,0,{{320,0,0},{}}});
    m.submit({Action::Spawn,8,7,0});
    m.submit({Action::Spawn,7,5,0});
    auto gather=[](int player,Id worker,Id source) {
        return Command{Action::Gather,player,0,worker,{},false,1,source};
    };
    m.step();
    m.drain();
    m.submit(gather(8,1,2));
    m.submit(gather(7,4,2));
    m.submit(gather(7,1,4));
    m.submit(gather(7,1,99));
    m.step();
    auto rejected=m.drain();
    assert(rejected.size()==4 && rejected[0].result==Result::Forbidden &&
        rejected[1].result==Result::Restricted && rejected[2].result==Result::Invalid &&
        rejected[3].result==Result::Missing);
    const auto& load=m.state().at(1).harvest;
    const auto& stock=m.state().at(2).harvest;
    m.submit(gather(7,1,2));
    for (int i=0;i<4;++i) m.step();
    assert(!m.route(1) && m.state().at(1).transform.position.x==70 && !load.cargo);
    m.advance(1);
    assert(!load.cargo && stock.remaining==125);
    m.step();
    assert(load.cargo==5 && load.source==2 && stock.remaining==120);
    m.drain();
    m.submit(gather(7,1,3));
    m.step();
    assert(m.drain().front().result==Result::WrongResource && load.source==2 && load.cargo==10);
    m.submit({Action::Stop,7,0,1});
    m.step();
    assert(!load.source && load.cargo==10);
    m.submit(gather(7,1,2));
    for (int i=0;i<10;++i) m.step();
    assert(!load.source && load.cargo==50 && stock.remaining==75);
    assert(m.economy().find(7)->available.at(1)==500);
    m.drain();
    m.submit(gather(7,1,2));
    m.step();
    assert(m.drain().at(0).result==Result::CargoFull);

    Model race;
    defs[6].stock=7;
    assert(race.configure(20,defs));
    race.setPaused(true);
    race.submit({Action::SpawnAt,7,3,0,{{1000,0,0},{}}});
    race.submit({Action::Spawn,7,3,0});
    race.submit({Action::Spawn,8,3,0});
    race.submit({Action::Spawn,8,7,0});
    race.submit(gather(8,3,4));
    race.submit(gather(7,2,4));
    race.submit(gather(7,1,4));
    race.step();
    race.step();
    assert(race.state().at(2).harvest.cargo==5 && race.state().at(3).harvest.cargo==2);
    assert(!race.state().at(4).harvest.remaining && !race.route(1));
    for (const auto& pair:race.state()) assert(!pair.second.harvest.source);
    race.submit({Action::Spawn,8,6,0});
    race.submit(gather(7,1,5));
    race.step();
    assert(race.route(1));
    race.submit({Action::Destroy,8,0,5});
    race.step();
    assert(!race.route(1) && !race.state().at(1).harvest.source);
    race.submit({Action::Spawn,8,6,0});
    race.submit(gather(7,1,6));
    race.submit({Action::Move,7,0,1,{{900,0,0},{}}});
    race.step();
    assert(!race.state().at(1).harvest.source);
    race.submit(gather(7,1,6));
    race.submit({Action::Destroy,7,0,1});
    race.step();
    assert(!race.state().count(1) && !race.route(1));
    Model terrain;
    defs[5].lifetime=3;
    assert(terrain.configure(20,defs,{},{{-50,100,50,200}}));
    terrain.setPaused(true);
    terrain.submit({Action::Spawn,7,3,0});
    terrain.submit({Action::SpawnAt,7,6,0,{{0,600,100},{}}});
    terrain.submit({Action::SpawnAt,7,7,0,{{0,150,0},{}}});
    terrain.submit(gather(7,1,2));
    terrain.step();
    assert(terrain.route(1) && terrain.route(1)->size()>1);
    terrain.drain();
    terrain.submit(gather(7,1,3));
    terrain.step();
    assert(terrain.drain().front().result==Result::Blocked);
    assert(terrain.state().at(1).harvest.source==2);
    terrain.step();
    terrain.step();
    assert(!terrain.route(1) && !terrain.state().count(2) && !terrain.state().at(1).harvest.source);
    terrain.submit({Action::SpawnAt,7,7,0,{{0,0,500},{}}});
    terrain.submit(gather(7,1,4));
    terrain.step();
    assert(terrain.route(1) && terrain.state().at(1).transform.position.z>0);
    terrain.submit({Action::Teleport,7,0,1,{{0,0,500},{}}});
    terrain.step();
    assert(!terrain.route(1) && !terrain.state().at(1).harvest.source);
    terrain.step();
    assert(!terrain.state().at(1).harvest.cargo && terrain.state().at(4).harvest.remaining==7);
    std::puts("RTS harvesting tests passed");
}

static void deliveryTests() {
    using namespace rts;
    auto defs=prototypeTypes();
    Model loop;
    defs.back().spatial.stationary=false;
    assert(!loop.configure(20,defs));
    defs.back().spatial.stationary=true;
    defs[5].storage=true;
    assert(!loop.configure(20,defs));
    defs[5].storage=false;
    auto initialize=[&](Model& model,int cap) {
        assert(model.configure(20,defs,{},{{90,-10,110,10}}));
        assert(model.economy().configure({{1,500,cap}},{{3,{{1,100}}}}));
        assert(model.economy().open(1) && model.economy().open(2));
        model.setPaused(true);
    };
    auto order=[](Action action,Id worker,Id target) {
        return Command{action,1,0,worker,{},false,1,target};
    };
    initialize(loop,2000);
    loop.submit({Action::Spawn,1,3,0});
    loop.submit({Action::Spawn,2,6,0});
    loop.submit({Action::Spawn,2,8,0}); // Foreign.
    loop.submit({Action::SpawnAt,1,8,0,{{100,0,0},{}}}); // Blocked.
    loop.submit({Action::SpawnAt,1,8,0,{{-900,0,0},{}}});
    loop.submit({Action::SpawnAt,1,8,0,{{-600,0,0},{}}});
    loop.submit({Action::SpawnAt,1,8,0,{{0,600,0},{}}}); // Equal distance.
    loop.submit(order(Action::Gather,1,2));
    int deliveries=0;
    for (int i=0;i<180;++i) {
        loop.step();
        const auto& h=loop.state().at(1).harvest;
        const auto& node=loop.state().at(2).harvest;
        const int available=loop.economy().find(1)->available.at(1);
        assert(available+h.cargo+node.remaining==625);
        if (i==10) assert(h.destination==6 && h.source==2 && h.cargo==50);
        for (auto event:loop.drain()) if (event.result==Result::Delivered) ++deliveries;
    }
    assert(deliveries==3 && loop.economy().find(1)->available.at(1)==625);
    assert(loop.economy().find(2)->available.at(1)==500 && !loop.route(1));
    loop.submit(order(Action::Deliver,1,6));
    loop.step();
    assert(loop.drain().front().result==Result::EmptyCargo);

    // Two deliveries compete for 53 free units. A reservation occupies space.
    Model race;
    initialize(race,553);
    assert(race.economy().submit(1,3,1));
    race.submit({Action::Spawn,1,3,0});
    race.submit({Action::Spawn,1,3,0});
    race.submit({Action::Spawn,2,6,0});
    race.submit({Action::Spawn,1,8,0});
    race.submit(order(Action::Gather,2,3));
    race.submit(order(Action::Gather,1,3));
    for (int i=0;i<12;++i) race.step();
    const auto& second=race.state().at(2).harvest;
    assert(race.economy().space(1,1)==0 && race.economy().find(1)->available.at(1)==453);
    assert(!race.state().at(1).harvest.cargo && second.cargo==47 && !second.destination);
    assert(race.economy().submit(1,3,2,true));
    race.drain();
    race.submit(order(Action::Deliver,2,4));
    race.step();
    assert(race.drain().front().result==Result::StorageFull && second.cargo==47);
    assert(race.economy().find(1)->available.at(1)==553);

    Model recovery;
    initialize(recovery,2000);
    recovery.submit({Action::Spawn,1,3,0});
    recovery.submit({Action::Spawn,2,6,0});
    recovery.submit({Action::SpawnAt,1,8,0,{{-600,0,0},{}}});
    recovery.submit(order(Action::Gather,1,2));
    for (int i=0;i<11;++i) recovery.step();
    const auto& h=recovery.state().at(1).harvest;
    assert(h.destination==3 && recovery.route(1));
    recovery.submit({Action::Destroy,1,0,3});
    recovery.submit({Action::Spawn,2,8,0});
    recovery.step();
    assert(!h.destination && !h.source && !recovery.route(1) && h.cargo==50);
    recovery.drain();
    recovery.submit(order(Action::Deliver,1,4));
    recovery.submit(order(Action::Deliver,1,2));
    recovery.submit(order(Action::Deliver,1,3));
    recovery.submit({Action::Spawn,1,8,0});
    recovery.step();
    const auto errors=recovery.drain();
    assert(errors.at(0).result==Result::Forbidden && errors.at(1).result==Result::Invalid &&
        errors.at(2).result==Result::Missing);
    recovery.submit(order(Action::Deliver,1,5));
    recovery.step();
    recovery.submit({Action::Stop,1,0,1});
    recovery.step();
    assert(h.cargo==50 && !h.destination && recovery.economy().find(1)->available.at(1)==500);
    recovery.submit(order(Action::Deliver,1,5));
    recovery.submit(order(Action::Deliver,1,5));
    for (int i=0;i<20;++i) recovery.step();
    assert(!h.cargo && !h.cargoKey && !h.source && !h.destination);
    assert(recovery.economy().find(1)->available.at(1)==550);
    assert(recovery.state().at(2).harvest.remaining==75);
    std::puts("RTS delivery tests passed");
}

static void constructionTests() {
    using namespace rts;
    auto defs=prototypeTypes();
    Model invalid;
    defs.back().halfWidth=0;
    assert(!invalid.configure(20,defs));
    defs=prototypeTypes();
    defs.back().spatial.stationary=false;
    assert(!invalid.configure(20,defs));
    auto initialize=[](Model& m,int lifetime=0) {
        auto types=prototypeTypes();
        types[2].lifetime=lifetime;
        assert(m.configure(20,types,{},{{-60,800,60,950}},160));
        assert(m.economy().configure({{1,500,2000},{2,250,1000}},
            {{11,{{1,100},{2,50}}},{4,{{1,600},{2,200}}}}));
        assert(m.economy().open(1) && m.economy().open(2));
        m.setPaused(true);
        m.submit({Action::SpawnAt,1,3,0,{{0,-291,0},{}}});
        m.submit({Action::SpawnAt,1,3,0,{{0,500,0},{}}});
        m.submit({Action::SpawnAt,1,1,0,{{-1400,0,0},{}}});
        m.step();
        m.drain();
    };
    const Command build{Action::Build,1,11,1,{},false,1};
    Model m;
    initialize(m);
    const auto* wallet=m.economy().find(1);
    assert(m.preview(1,1,11,{})==Result::Started);
    assert(m.preview(2,1,11,{})==Result::Forbidden);
    assert(m.preview(1,3,11,{})==Result::Restricted);
    assert(m.preview(1,1,3,{})==Result::Invalid);
    assert(m.preview(1,1,11,{99990,0,0})==Result::OutsideBounds);
    assert(m.preview(1,1,11,{0,900,0})==Result::Occupied);
    assert(m.preview(1,1,11,{-1400,0,200})==Result::Occupied);
    assert(m.preview(1,1,4,{1000,0,0})==Result::Unaffordable);
    assert(wallet->available.at(1)==500 && !m.route(1) && m.state().size()==3);
    m.submit({Action::Build,2,11,1});
    m.submit(build);
    m.submit({Action::Build,1,11,2});
    m.submit({Action::CancelBuild,2,0,1});
    m.step();
    auto events=m.drain();
    assert(events.at(0).result==Result::Forbidden && events.at(1).result==Result::Started &&
        events.at(2).result==Result::Occupied && events.at(3).result==Result::Forbidden);
    assert(m.state().at(4).site.builder==1 && m.state().at(4).site.done==0);
    assert(wallet->available.at(1)==400 && wallet->held.at(2)==50);
    assert(m.economy().submit(1,11,1,true));
    m.submit({Action::Move,1,0,1,{{500,0,0},{}}});
    m.step();
    assert(m.economy().drain().front().result==TradeResult::Missing);
    assert(m.drain().front().result==Result::Busy && m.state().at(4).site.done==2);
    m.submit({Action::CancelBuild,1,0,1});
    m.submit({Action::CancelBuild,1,0,1});
    m.step();
    assert(!m.state().count(4) && wallet->available.at(1)==500 && !wallet->held.at(2));
    assert(m.drain().back().result==Result::NoSite && m.barriers().size()==1);

    // A moving vehicle has two queued goals when the building becomes solid.
    m.submit(build);
    m.submit({Action::Move,1,0,3,{{1400,0,0},{}}});
    m.submit({Action::AppendMove,1,0,3,{{1500,500,0},{}}});
    for (int i=0;i<31;++i) m.step();
    assert(m.state().at(5).site.complete() && m.barriers().size()==2);
    assert(m.route(3) && m.route(3)->size()>2 && m.route(3)->back().position.y==500);
    assert(!wallet->held.at(1) && wallet->available.at(1)==400);
    const Barrier exclusion{-290,-290,290,290};
    for (int i=0;i<175;++i) {
        m.step();
        const auto p=m.state().at(3).transform.position;
        assert(!exclusion.intersects(p,p));
    }
    assert(!m.route(3) && m.state().at(3).transform.position.y==500);
    m.drain();
    m.submit({Action::Teleport,1,0,3,{}});
    m.submit({Action::Spawn,1,1,0});
    m.step();
    events=m.drain();
    assert(events.at(0).result==Result::Occupied && events.at(1).result==Result::Occupied);
    m.submit({Action::Destroy,1,0,5});
    m.step();
    assert(m.barriers().size()==1 && wallet->available.at(1)==400);
    assert(m.preview(1,1,11,{})==Result::Started);

    Model waiting;
    initialize(waiting);
    waiting.submit(build);
    waiting.submit({Action::Teleport,1,0,3,{}});
    for (int i=0;i<35;++i) waiting.step();
    assert(waiting.state().at(4).site.builder && waiting.barriers().size()==1);
    waiting.submit({Action::Teleport,1,0,3,{{1000,0,0},{}}});
    waiting.step();
    assert(waiting.state().at(4).site.complete());

    Model expiry;
    initialize(expiry,4);
    expiry.submit(build);
    for (int i=0;i<5;++i) expiry.step();
    assert(!expiry.state().count(4) && expiry.economy().find(1)->available.at(1)==500);

    Model lost;
    initialize(lost);
    lost.submit(build);
    lost.submit({Action::Destroy,1,0,4});
    lost.step();
    assert(!lost.route(1) && lost.economy().find(1)->available.at(1)==500);
    assert(lost.economy().credit(1,1,100));
    lost.submit({Action::Build,1,4,1,{{1000,0,0},{}}});
    for (int i=0;i<120;++i) lost.step();
    assert(lost.state().at(5).site.complete() && lost.state().at(5).key==4);
    assert(!lost.economy().find(1)->available.at(1) && lost.economy().find(1)->available.at(2)==50);
    std::puts("RTS construction tests passed");
}

static void productionTests() {
    using namespace rts;
    auto defs=prototypeTypes();
    for (auto& type:defs) if (type.key==4) {
        type.productionTicks=0;
        Model invalid;
        assert(!invalid.configure(20,defs));
        type.productionTicks=3;
    }
    Model m;
    assert(m.configure(20,defs));
    auto& bank=m.economy();
    assert(bank.configure({{1,600,2000},{2,250,1000}},{{5,{{1,100},{2,40}}},{4,{{1,100},{2,40}}}}));
    bank.open(1);
    m.setPaused(true);
    auto step=[&](Command command,Result expected) {
        assert(m.submit(command) && m.step());
        auto results=m.drain();
        assert(!results.empty() && results.front().result==expected);
    };
    auto funds=[&](int metal,int energy,int count) {
        auto& wallet=*bank.find(1);
        assert(wallet.available.at(1)==metal && wallet.available.at(2)==energy);
        assert(wallet.held.at(1)==count*100 && wallet.held.at(2)==count*40);
    };
    step({Action::Spawn,1,4,0},Result::Created);
    step({Action::Produce,2,0,1},Result::Forbidden);
    step({Action::Produce,1,5,1},Result::Invalid);
    step({Action::Rally,1,0,1,{{800,0,0},{}}},Result::RallySet);
    step({Action::Rally,1,0,1,{{1e20,0,0},{}}},Result::OutsideBounds);
    step({Action::SpawnAt,1,1,0,{{380,0,0},{}}},Result::Created);
    const auto& q=m.state().at(1).production;
    assert(q.hasRally && q.rally.x==800);
    const Command train{Action::Produce,1,0,1};
    for (int i=0;i<5;++i) assert(m.submit(train));
    m.step();
    m.drain();
    assert(q.orders.size()==5 && q.done==1);
    step(train,Result::QueueFull);
    funds(100,50,5);
    assert(bank.submit(1,5,1,true));
    step({Action::CancelProduction,1,0,1,{},false,0,2},Result::ProductionCancelled);
    assert(q.done==3 && q.blocked && q.orders.front()==1);
    funds(200,90,4);
    step({Action::CancelProduction,1,0,1,{},false,0,2},Result::UnknownOrder);
    step({Action::CancelProduction,2,0,1,{},false,0,1},Result::Forbidden);
    for (int i=0;i<10;++i) m.step();
    assert(m.drain().empty() && m.state().size()==2);
    step({Action::CancelProduction,1,0,1,{},false,0,1},Result::ProductionCancelled);
    assert(!q.blocked && q.done==1 && q.orders.front()==3);
    step({Action::Destroy,1,0,2},Result::Removed);
    m.step();
    m.drain();
    assert(m.state().at(3).key==5 && m.state().at(3).owner==1 && m.route(3));
    funds(300,130,2);
    step({Action::ClearRally,1,0,1},Result::RallyCleared);
    assert(!q.hasRally);
    step({Action::Destroy,1,0,1},Result::ProductionCancelled);
    funds(500,210,0);
    for (int i=0;i<30;++i) m.step();
    assert(m.state().size()==1 && m.state().at(3).transform.position.x==800);
    m.drain();

    // Training is unavailable until the factory becomes a solid building.
    step({Action::SpawnAt,1,3,0,{{-331,0,0},{}}},Result::Created);
    step({Action::Build,1,4,4,{{0,0,0},{}}},Result::Started);
    step({Action::Produce,1,0,5},Result::Restricted);
    for (int i=0;i<60;++i) m.step();
    m.drain();
    assert(m.state().at(5).site.complete());
    funds(400,170,0);
    step({Action::Produce,1,0,5},Result::Training);
    for (int i=0;i<8;++i) m.step();
    assert(m.state().at(6).key==5 && m.state().size()==4);
    funds(300,130,0);
    m.drain();
    for (int i=0;i<3;++i) assert(m.submit({Action::Produce,1,0,5}));
    m.step();
    m.drain();
    step({Action::Produce,1,0,5},Result::Unaffordable);
    funds(0,10,3);

    // The same numeric ID can safely address a site and a training order.
    Economy holds;
    assert(holds.configure({{1,200,200}},{{4,{{1,120}}},{5,{{1,80}}}}));
    assert(holds.open(1));
    assert(holds.reserveJob(JobKind::Construction,1,1,4));
    assert(holds.reserveJob(JobKind::Production,1,1,5));
    assert(holds.settleJob(JobKind::Production,1,true));
    assert(!holds.settleJob(JobKind::Production,1,true));
    assert(holds.find(1)->available.at(1)==80 && holds.find(1)->held.at(1)==120);
    assert(holds.settleJob(JobKind::Construction,1,false));
    assert(!holds.find(1)->held.at(1));

    // A time-limited producer can expire with a completed, obstructed order.
    Definition temporary{12,5};
    temporary.attributes.productKey=5;
    temporary.spatial.stationary=true;
    temporary.productionTicks=2;
    defs.push_back(temporary);
    Model timed;
    assert(timed.configure(20,defs,{},{{190,-10,210,10}}));
    assert(timed.economy().configure({{1,100,200}},{{5,{{1,80}}}}));
    assert(timed.economy().open(1));
    timed.setPaused(true);
    assert(timed.submit({Action::Spawn,1,12,0}) && timed.submit(train));
    timed.step();
    timed.step();
    assert(timed.state().at(1).production.blocked);
    assert(timed.economy().find(1)->held.at(1)==80);
    for (int i=0;i<8;++i) timed.step();
    assert(timed.state().empty() && timed.economy().find(1)->available.at(1)==100);
    assert(!timed.economy().find(1)->held.at(1));
}

static void healthTests() {
    using namespace rts;
    Model m;
    assert(!m.damage(1,1) && m.configure(20,prototypeTypes()));
    m.setPaused(true);
    assert(!m.damage(0,1) && !m.damage(1,-1) && !m.heal(1,0));
    assert(m.submit({Action::Spawn,1,3,0}) && m.damage(1,79));
    m.advance(1.);
    assert(m.state().empty() && m.queued()==2);
    m.step();
    const auto& worker=m.state().at(1);
    assert(worker.maxHealth==80 && worker.health==1);
    ClientView client;
    client.receive(1,m.time(),worker);
    assert(m.heal(1,std::numeric_limits<int>::max()) && m.heal(1,2));
    m.step();
    assert(worker.health==80 && m.drain().back().result==Result::FullHealth);
    client.receive(1,m.time(),worker);
    assert(client.visible.at(1).health==80);
    assert(m.submit({Action::Move,1,0,1,{{500,0,0},{}}}));
    m.step();
    assert(m.route(1));
    m.drain();
    assert(m.damage(1,80) && m.heal(1,1) && m.damage(1,1));
    m.step();
    const auto events=m.drain();
    assert(events.size()==4 && events[0].result==Result::Killed && events[1].result==Result::Removed);
    assert(events[2].result==Result::Missing && events[3].result==Result::Missing);
    assert(!m.route(1) && m.state().empty());

    auto& ledger=m.economy();
    assert(ledger.configure({{1,1000,1000}},{{4,{{1,200}}},{5,{{1,100}}}}) && ledger.open(1));
    assert(m.submit({Action::SpawnAt,1,3,0,{{-331,0,0},{}}}));
    const Command build{Action::Build,1,4,2,{{0,0,0},{}}};
    assert(m.submit(build) && m.damage(3,50));
    m.step();
    assert(m.state().at(3).health==550 && m.state().at(3).site.builder==2);
    assert(m.damage(3,550));
    m.step();
    assert(!m.state().count(3) && !m.route(2) && ledger.find(1)->available.at(1)==1000);
    assert(m.submit(build) && m.damage(4,50));
    for (int i=0;i<55;++i) m.step();
    assert(m.state().at(4).site.complete() && m.state().at(4).health==550 && m.barriers().size()==1);
    assert(m.submit({Action::Produce,1,0,4}));
    for (int i=0;i<40;++i) m.step();
    assert(m.state().at(5).health==150);
    // The first soldier blocks deployment. Kill the factory with two holds.
    assert(m.submit({Action::Produce,1,0,4}) && m.submit({Action::Produce,1,0,4}));
    for (int i=0;i<45;++i) m.step();
    assert(m.state().at(4).production.blocked && ledger.find(1)->held.at(1)==200);
    assert(m.damage(4,std::numeric_limits<int>::max()) && m.damage(4,1));
    m.step();
    assert(m.barriers().empty() && ledger.find(1)->available.at(1)==700 && !ledger.find(1)->held.at(1));
    assert(m.submit(build) && m.damage(2,80));
    m.step();
    assert(m.state().size()==1 && m.state().count(5) && ledger.find(1)->available.at(1)==700);
    assert(!ledger.find(1)->held.at(1));

    Model bounded;
    assert(bounded.configure(20,prototypeTypes()));
    for (size_t i=0;i<Model::commandLimit;++i) assert(bounded.heal(1,1));
    assert(!bounded.damage(1,1) && !bounded.submit(build));
}

static void combatTests() {
    using namespace rts;
    assert(validOrder(Action::Attack,{},1,0,1));
    assert(!validOrder(Action::Attack,{},1,1,1));
    Model m;
    assert(m.configure(20,prototypeTypes()));
    m.setPaused(true);
    auto spawn=[&](int owner,int key,Vector3 pos) {
        assert(m.submit({Action::SpawnAt,owner,key,0,{pos,{}}}));
    };
    auto attack=[](int owner,Id unit,Id target) {
        return Command{Action::Attack,owner,0,unit,{},false,1,target};
    };
    auto order=[&](Command c,Result result) {
        m.drain();
        assert(m.submit(c) && m.step());
        const auto events=m.drain();
        assert(std::any_of(events.begin(),events.end(),[&](Event e){return e.result==result;}));
    };
    spawn(1,5,{});
    spawn(2,3,{0,0,900});
    spawn(1,3,{});
    spawn(2,6,{});
    spawn(2,3,{500,0,0});
    m.step();
    order(attack(2,1,2),Result::Forbidden);
    order(attack(1,3,2),Result::Restricted);
    order(attack(1,1,3),Result::InvalidTarget);
    order(attack(1,1,4),Result::InvalidTarget);
    order(attack(1,1,99),Result::Missing);
    order(attack(1,1,2),Result::Attacking);
    assert(m.state().at(2).health==80 && m.state().at(1).transform.position.z==25);
    for (int i=0;i<3;++i) m.step();
    assert(m.state().at(2).health==80 && m.state().at(1).transform.position.z==100);
    m.step();
    const auto ready=m.time()+20;
    assert(!m.route(1) && m.state().at(1).nextFire==ready && m.state().at(2).health==65);
    order(attack(1,1,3),Result::InvalidTarget);
    assert(m.state().at(1).attackTarget==2);
    order({Action::Stop,1,0,1},Result::Stopped);
    order(attack(1,1,5),Result::Attacking);
    while (m.time()+1<ready) m.step();
    assert(m.state().at(5).health==80);
    m.step();
    assert(m.state().at(5).health==65);
    order({Action::Teleport,2,0,5,{{3000,0,0},{}}},Result::Teleported);
    assert(m.route(1));
    order({Action::Teleport,2,0,5,{{-3000,0,0},{}}},Result::Teleported);
    assert(m.route(1) && m.route(1)->back().position.x<0);
    order({Action::Move,1,0,1,{{500,0,0},{}}},Result::Moving);
    assert(!m.state().at(1).attackTarget && m.route(1)->back().position.x==500);
    order(attack(1,1,5),Result::Attacking);
    assert(m.damage(5,65));
    m.step();
    assert(!m.state().at(1).attackTarget && !m.route(1));

    // Lower IDs resolve first. A destroyed attacker cannot fire later in this tick.
    Model duel;
    assert(duel.configure(20,prototypeTypes()));
    duel.setPaused(true);
    duel.submit({Action::Spawn,1,5,0});
    duel.submit({Action::Spawn,2,5,0});
    duel.damage(1,135);
    duel.damage(2,135);
    duel.submit(attack(2,2,1));
    duel.submit(attack(1,1,2));
    duel.step();
    assert(duel.state().size()==1 && duel.state().at(1).health==15 && !duel.state().at(1).attackTarget);
    const auto log=duel.drain();
    assert(std::count_if(log.begin(),log.end(),[](Event e){return e.result==Result::Fired;})==1);

    // A solid building can be attacked from outside its navigation footprint.
    Model siege;
    assert(siege.configure(20,prototypeTypes(),{}, {},160));
    siege.setPaused(true);
    assert(siege.economy().configure({{1,100,100}},{{4,{{1,100}}}}) && siege.economy().open(2));
    siege.submit({Action::SpawnAt,2,3,0,{{-341,0,0},{}}});
    siege.submit({Action::Build,2,4,1,{}});
    for (int i=0;i<55;++i) siege.step();
    assert(siege.state().at(2).site.complete());
    siege.submit({Action::SpawnAt,1,5,0,{{1500,0,0},{}}});
    siege.submit(attack(1,3,2));
    for (int i=0;i<32;++i) siege.step();
    assert(siege.state().at(2).health==585 && !siege.route(3));

    auto defs=prototypeTypes();
    for (auto& d:defs) if (d.key==5) d.spatial.restrictZ=true;
    Model restricted;
    assert(restricted.configure(20,defs));
    restricted.setPaused(true);
    restricted.submit({Action::Spawn,1,5,0});
    restricted.submit({Action::SpawnAt,2,1,0,{{0,0,801},{}}});
    restricted.submit(attack(1,1,2));
    restricted.step();
    assert(restricted.drain().back().result==Result::Blocked && !restricted.state().at(1).attackTarget);
}

static void outcomeTests() {
    using namespace rts;
    for (const char* path:{"Scripts/Victory.rts","Scripts/Draw.rts","Scripts/Opening.rts","Scripts/Reference.rts"}) {
        std::ifstream file(path);
        assert(file);
        std::ostringstream source;
        source<<file.rdbuf();
        Script script;
        assert(compileScript(source.str(),script.code).empty());
    }
    const auto types=prototypeTypes();
    Model invalid;
    assert(!invalid.configure(20,types,{},{},0,1));
    assert(!invalid.configure(20,types,{},{},0,2,5));
    Model sandbox;
    assert(sandbox.configure(20,types));
    sandbox.setPaused(true);
    assert(!sandbox.startMatch(-1) && !sandbox.startMatch(6) && !sandbox.startMatch(42));
    sandbox.submit({Action::Spawn,1,1,0});
    assert(sandbox.startMatch(0) && !sandbox.startMatch(0));
    sandbox.step();
    assert(!sandbox.outcome().started && sandbox.drain().back().result==Result::MatchNotReady);
    sandbox.submit({Action::Spawn,2,1,0});
    sandbox.step();
    assert(!sandbox.outcome().started);
    assert(sandbox.startMatch(0));
    sandbox.step();
    assert(sandbox.outcome().started==3 && !sandbox.startMatch(0));
    assert(!sandbox.submit({Action::Spawn,3,1,0}));
    sandbox.damage(1,100);
    sandbox.damage(2,100);
    sandbox.step();
    assert(sandbox.outcome().winner==-1 && sandbox.outcome().ended==4);
    assert(sandbox.outcome().defeated.size()==2 && sandbox.state().empty());
    auto events=sandbox.drain();
    assert(std::count_if(events.begin(),events.end(),[](Event e){return e.result==Result::Draw;})==1);
    assert(!sandbox.step() && !sandbox.damage(1,5) && !sandbox.heal(1,1));
    sandbox.setPaused(false);
    sandbox.advance(10);
    assert(sandbox.time()==4 && sandbox.drain().empty());

    Model match;
    assert(match.configure(20,types,{},{},0,3,11));
    assert(match.economy().configure({{1,500,1000}},{{5,{{1,300}}}}));
    for (int owner:{1,2,3}) match.economy().open(owner);
    match.setPaused(true);
    match.submit({Action::Spawn,1,11,0});
    match.submit({Action::Spawn,2,11,0});
    match.submit({Action::Spawn,3,3,0});
    match.step();
    assert(!match.outcome().started);
    match.submit({Action::Spawn,3,11,0});
    match.submit({Action::Spawn,1,11,0});
    match.submit({Action::Spawn,1,4,0});
    match.submit({Action::Spawn,1,6,0});
    match.step();
    assert(match.outcome().started==2 && match.outcome().players.size()==3);
    match.submit({Action::Produce,1,0,6});
    match.damage(1,100);
    match.step();
    assert(match.canPlay(1) && match.economy().find(1)->held.at(1)==300);
    match.damage(5,100);
    match.step();
    assert(!match.outcome().ended && !match.canPlay(1) && match.canPlay(2));
    assert(!match.state().count(6) && match.state().count(7));
    assert(match.economy().find(1)->available.at(1)==500);
    assert(!match.submit({Action::Spawn,1,11,0}));
    match.setPaused(false);
    match.damage(4,100);
    int callbacks=0;
    match.advance(1,[&]{++callbacks;});
    assert(callbacks==1 && match.time()==5 && match.outcome().ended==5);
    assert(match.outcome().winner==2 && !match.canPlay(2) && !match.state().count(3));
    assert(!match.submit({Action::Destroy,2,0,2}) && !match.economy().submit(2,5,1));
    assert(match.queued()==0 && match.state().at(2).health==100);

    // A deposit alone cannot keep its owner in an elimination game.
    Model timed;
    assert(timed.configure(20,types,{},{},0,2));
    timed.setPaused(true);
    timed.submit({Action::Spawn,0,1,0});
    timed.submit({Action::Spawn,9,2,0});
    timed.submit({Action::Spawn,9,6,0});
    for (int i=0;i<41;++i) assert(timed.step());
    assert(timed.outcome().winner==0 && timed.outcome().ended==41 && timed.state().count(3));
}

static void strategyMenuTests() {
    using Menu=rts::StrategyMenu;
    Menu menu;
    for (int count:{0,1,6,7,8,14,15,31}) {
        menu.index=0;
        menu.move(-1,count);
        assert(menu.index==std::max(0,count-1));
        menu.page(1,count);
        assert(!menu.index);
        menu.page(-1,count);
        assert(menu.index==std::max(0,count-1)/Menu::rows*Menu::rows);
        for (int i=0;i<Menu::rows;++i) {
            auto r=Menu::rect(i);
            assert(menu.hit(r.x,r.y,count,true)==(menu.first()+i<count ? i : Menu::none));
            assert(menu.hit(r.x+r.w,r.y,count,true)==Menu::none);
            assert(menu.hit(r.x,r.y+r.h,count,true)==Menu::none);
        }
        menu.move(0,0);
        assert(!menu.index);
    }
    for (int id=Menu::open;id<=Menu::close;++id) {
        auto r=Menu::rect(id);
        assert(menu.hit(r.x+r.w/2,r.y+r.h/2,8,id!=Menu::open)==id);
        assert(menu.hit(r.x,r.y,8,id==Menu::open)==Menu::none);
    }
    std::puts("RTS strategy browser tests passed");
}

static void gameModeTests() {
    using namespace rts;
    GameModeRules hill{"Hill",VictoryMode::Hill,"RIDGE",3};
    GameModeRules siege{"Siege",VictoryMode::Headquarters};
    GameModeRules all{"Last",VictoryMode::Elimination};
    assert(hill.valid() && siege.valid() && all.valid());
    auto bad=hill;
    bad.holdTicks=0;
    assert(!bad.valid());
    bad.holdTicks=72001;
    assert(!bad.valid());
    bad=hill;
    bad.kind=VictoryMode::Elimination;
    assert(!bad.valid());
    bad=hill;
    bad.kind=static_cast<VictoryMode>(99);
    assert(!bad.valid());
    auto start=[&](Model& game,const GameModeRules& rules) {
        assert(game.configure(20,referenceTypes(),{},referenceObstacles(),160,2,headquarters));
        assert(configureNativeEconomy(game.economy()));
        Faction side;
        side.id=side.title="Arena";
        side.starters={3,3,5};
        assert(side.assign(game,0) && side.assign(game,7));
        assert(!game.bindGameMode(hill));
        assert(game.bindTerritories({{"Ridge",{{-350,-350,-100},{350,350,100}},2,40,1,25}},0,7));
        auto wrong=hill;
        wrong.hill="Missing";
        assert(!game.bindGameMode(wrong) && game.bindGameMode(rules) && !game.bindGameMode(all));
        assert(deployBases(game,0,7,side.starters,side.starters));
        game.setPaused(true);
        assert(game.step() && game.outcome().started==1 && !game.bindGameMode(hill));
    };
    for (const auto& rules:{siege,all,hill}) {
        Model game;
        start(game,rules);
        assert(game.damage(9,150) && game.step());
        if (rules.kind==VictoryMode::Elimination) {
            assert(!game.outcome().ended && game.canPlay(7));
            for (int id:{10,11,12}) assert(game.damage(id,150));
            assert(game.step() && !game.outcome().ended);
            assert(game.damage(13,100) && game.step());
        }
        assert(game.outcome().winner==0 && !game.step() && !game.canPlay(0));
        assert(game.phase()==Phase::Completed && !game.setPaused(false) && !game.beginCapture());
    }
    Model game;
    start(game,hill);
    auto move=[](Model& m,int player,Id unit,double y) {
        assert(m.submit({Action::Teleport,player,0,unit,{{0,y,0},{}}}) && m.step());
    };
    move(game,0,4,0);
    assert(!game.score().ticks && game.step() && game.score().ticks==1);
    game.advance(3);
    assert(game.score().ticks==1);
    move(game,7,12,0);
    assert(!game.score().ticks && game.territories()[0].contested);
    move(game,7,12,2050);
    assert(game.score().ticks==1);
    move(game,0,4,-2050);
    assert(game.score().player==-1 && game.territories()[0].owner==0);
    move(game,7,12,0);
    assert(!game.score().ticks && game.step() && game.score().player==7);
    assert(game.step() && game.score().ticks==2 && !game.outcome().ended);
    Model destruction=game,draw=game;
    assert(game.step() && game.outcome().winner==7 && game.score().ticks==3 &&
        game.outcome().defeated.count(0) && !game.step() && !game.damage(9,150));
    assert(destruction.damage(9,150) && destruction.step() && destruction.outcome().winner==0);
    assert(draw.damage(9,150) && draw.damage(1,150) && draw.step() && draw.outcome().ended &&
        draw.outcome().winner==-1);
    std::puts("RTS game mode tests passed");
}

static rts::SimulationState roundTrip(const rts::SimulationState& source) {
    using namespace rts;
    SimulationArchive::Bytes bytes,again;
    SimulationState destination;
    assert(SimulationArchive::capture(source,bytes));
    assert(SimulationArchive::restore(bytes,SimulationArchive::content(source),destination));
    assert(SimulationArchive::capture(destination,again) && bytes==again);
    assert(source.model.diagnosticHash()==destination.model.diagnosticHash());
    return destination;
}

static void replayViewerTests() {
    using namespace rts;
    SimulationState source;
    assert(source.participants.assign(1,"West"));
    auto& model=source.model;
    assert(model.configure(20,prototypeTypes()) && model.setPaused(true));
    for (int i=0;i<7;++i) assert(model.step());
    CommandHistory history;
    assert(history.begin(source,"Entry"));
    for (int i=0;i<450;++i) {
        if (!i) assert(model.submit({Action::Spawn,1,1,0}));
        if (i==1) assert(model.submit({Action::Move,1,0,1,{{50000,0,0},{}}}));
        if (i==440) assert(model.submit({Action::Destroy,1,0,1}));
        history.beforeTick(model);
        assert(model.step());
        history.afterTick(model,source.mission);
        model.drain();
    }
    SimulationArchive::Bytes bytes;
    ReplayViewer view;
    assert(history.exportBytes(bytes));
    assert(!view.play() && !view.seek(0) && !view.open(bytes,"Other",source,1));
    assert(!view.open(bytes,"Entry",source,2) && view.open(bytes,"Entry",source,1));
    assert(view.start()==7 && view.end()==457 && !view.playing() && view.entities().empty());
    assert(!view.seek(6) && !view.seek(458) && view.tick()==7);
    assert(!view.setSpeed(.1) && !view.setSpeed(5) && !view.setSpeed(NAN));
    assert(view.setSpeed(.25) && view.play() && !view.advance(.125));
    assert(view.advance(.125) && view.tick()==8 && view.entities().count(1));
    view.pause();
    assert(!view.advance(.2) && !view.playing() && view.tick()==8);
    assert(view.setSpeed(4) && view.play() && view.advance(.5) && view.tick()==48);
    assert(view.scrub(.5) && view.tick()==232 && !view.playing() && view.fraction()==.5);
    const auto x=view.entities().at(1).transform.position.x;
    assert(view.seek(430) && view.entities().at(1).transform.position.x>x);
    assert(view.seek(232) && view.entities().at(1).transform.position.x==x);
    assert(view.seek(447) && view.entities().size()==1 && view.play() && view.advance(.5));
    assert(view.tick()==457 && !view.playing() && view.entities().empty());
    assert(view.play() && view.tick()==7 && view.seek(8) && view.entities().count(1));
    bytes.back()^=1;
    assert(!view.open(bytes,"Entry",source,1) && view.tick()==8 && view.entities().count(1));
    assert(model.time()==457 && model.state().empty() && model.isPaused());
    std::puts("RTS replay viewer tests passed");
}

static void historyTests() {
    using namespace rts;
    using Bytes=SimulationArchive::Bytes;
    SimulationState state;
    auto& game=state.model;
    CommandHistory journal;
    Bytes data;
    assert(!journal.begin(state,"Entry") && !journal.exportBytes(data));
    assert(game.configure(20,prototypeTypes()) && configureNativeEconomy(game.economy()));
    assert(game.economy().open(1) && game.submit({Action::Spawn,1,1,0}));
    assert(game.setPaused(true) && journal.begin(state,"Entry") && !journal.begin(state,"Entry"));
    const Id signature=SimulationArchive::content(state);
    auto step=[&](bool inject=false) {
        journal.beforeTick(game);
        assert(game.step());
        state.mission.advanceTick(game);
        if (inject) assert(game.economy().credit(1,1,1));
        journal.afterTick(game,state.mission);
        game.drain();
    };
    auto verify=[&](const Bytes& bytes) { return CommandHistory::verifyBytes(bytes,"Entry",signature); };
    // The starter is in the seed. A rejected trade never receives a sequence.
    assert(game.damage(1,15) && game.submitTrade(1,5,1,false) && !game.submitTrade(1,5,1,false));
    assert(game.heal(1,5) && game.submitTrade(1,5,2,true));
    step();
    assert(game.state().at(1).health==90 && journal.inputs()==4);
    assert(journal.tail().size()==4 && journal.tail()[1].find("sequence=3 trade")!=std::string::npos);
    assert(game.submit({Action::Move,1,0,1,{{1000,0,0},{}}}));
    assert(game.submit({Action::Destroy,1,0,999})); // admitted, fails during execution
    step();
    assert(game.setPaused(false));
    game.advance(.125,[&]{ journal.afterTick(game,state.mission); },[&]{ journal.beforeTick(game); });
    assert(game.time()==4 && journal.inputs()==6 && journal.exportBytes(data));
    const Id before=game.diagnosticHash();
    auto verified=verify(data);
    assert(verified.verified() && verified.orders==6 && verified.tick==4 && verified.actual==before);
    assert(game.diagnosticHash()==before && verify(data).verified());
    assert(!CommandHistory::verifyBytes(data,"Other",signature).verified());
    assert(!CommandHistory::verifyBytes(data,"Entry",signature+1).verified());
    auto broken=data;
    broken[broken.size()/2]^=1;
    assert(verify(broken).status==HistoryResult::Status::Invalid);
    broken=data;
    broken.pop_back();
    assert(!verify(broken).verified());
    broken=data;
    broken[4]++;
    const auto sum=MatchSave::checksum(broken,broken.size()-8);
    for (size_t i=0;i<8;++i) broken[broken.size()-8+i]=std::uint8_t(sum>>(8*i));
    assert(!verify(broken).verified());

    // Inject an unrecorded state change after tick 5, then advance again.
    // Verification must stop at the first mismatch, with both fingerprints.
    assert(game.setPaused(true));
    step(true);
    step();
    journal.stop();
    assert(!journal.active() && journal.lastTick()==6 && journal.exportBytes(data));
    const auto divergence=verify(data);
    assert(divergence.status==HistoryResult::Status::Diverged && divergence.tick==5 &&
        divergence.expected!=divergence.actual && std::string(divergence.stage)=="model");
    assert(journal.begin(state,"Entry") && !journal.exportBytes(data));
    step();
    assert(journal.exportBytes(data) && verify(data).verified());
    for (int i=0;i<1025;++i) journal.variable("Flag","1",false);
    assert(journal.truncated() && !journal.active() && journal.lastTick()==7);
    assert(journal.exportBytes(data) && verify(data).verified());
    // Tick records must be independent of how a render frame batches ticks.
    auto recordFrames=[](int frames) {
        SimulationState run;
        auto& model=run.model;
        assert(model.configure(20,prototypeTypes()));
        CommandHistory log;
        assert(log.begin(run,"Frames"));
        assert(model.submit({Action::Spawn,1,1,0}) && model.startMatch(0));
        for (int i=0;i<frames;++i) {
            model.advance(.25/frames,[&] {
                run.mission.advanceTick(model);
                log.afterTick(model,run.mission);
            },[&]{ log.beforeTick(model); });
            model.drain();
        }
        Bytes bytes;
        assert(log.lastTick()==5 && log.inputs()==2 && log.exportBytes(bytes));
        assert(CommandHistory::verifyBytes(bytes,"Frames",SimulationArchive::content(run)).verified());
        return bytes;
    };
    assert(recordFrames(1)==recordFrames(5));
    std::puts("RTS command history tests passed");
}

static void verifyOrderReplay(rts::Model model, const std::function<void(rts::Model&)>& submit) {
    using namespace rts;
    SimulationState state;
    state.model=std::move(model);
    CommandHistory history;
    SimulationArchive::Bytes bytes;
    const auto signature=SimulationArchive::content(state);
    assert(history.begin(state,"OrderTest"));
    submit(state.model);
    history.beforeTick(state.model);
    assert(state.model.step());
    history.afterTick(state.model,state.mission);
    assert(history.inputs() && history.exportBytes(bytes));
    const auto result=CommandHistory::verifyBytes(bytes,"OrderTest",signature);
    assert(result.verified() && result.actual==state.model.diagnosticHash());
}

static void matchSaveTests() {
    using namespace rts;
    assert(MatchSave::validSlot("Quick") && MatchSave::validSlot("Auto"));
    assert(!MatchSave::manualSlot("qUick") && !MatchSave::manualSlot("AUTO"));
    for (const auto* value:{"","../out","/out","a.b","a b","A\\B","A:out","1start"})
        assert(!MatchSave::validSlot(value));
    assert(MatchSave::manualSlot(std::string(32,'A')) && !MatchSave::validSlot(std::string(33,'B')));
    SimulationState source;
    assert(source.model.configure(20,prototypeTypes()));
    source.matchId="match";
    assert(source.participants.assign(source.participants.allocate(),"West"));
    auto setup=source;
    assert(source.model.submit({Action::Spawn,1,1,0}));
    source.model.advance(.0625);
    assert(source.model.time()==1 && source.model.damage(1,10));
    MatchSave::Bytes bytes;
    assert(MatchSave::encode(source,"/Game/A",bytes));
    SimulationState result;
    result.matchId="unchanged";
    assert(!MatchSave::decode(bytes,"/Game/B",setup,1,result));
    assert(!MatchSave::decode(bytes,"/Game/A",setup,2,result));
    setup.practice=true;
    assert(!MatchSave::decode(bytes,"/Game/A",setup,1,result));
    setup.practice=false;
    for (size_t n=0;n<bytes.size();++n)
        assert(!MatchSave::decode({bytes.begin(),bytes.begin()+n},"/Game/A",setup,1,result));
    for (auto index:{size_t(0),size_t(4),size_t(6),bytes.size()/2,bytes.size()-1}) {
        auto bad=bytes;
        bad[index]^=1;
        assert(!MatchSave::decode(bad,"/Game/A",setup,1,result));
    }
    assert(result.matchId=="unchanged" && result.model.phase()==Phase::Uninitialized);
    assert(MatchSave::decode(bytes,"/Game/A",setup,1,result));
    assert(result.matchId=="match" && result.model.phase()==Phase::Running);
    result.model.advance(.04);
    source.model.advance(.04);
    assert(result.model.state().at(1).health==90 && result.model.diagnosticHash()==source.model.diagnosticHash());
    const auto before=bytes;
    source.checkpointTravel=true;
    assert(!MatchSave::encode(source,"/Game/A",bytes) && bytes==before);
    std::puts("RTS match save tests passed");
}

static void serializationTests() {
    using namespace rts;
    using Archive=SimulationArchive;
    SimulationState original;
    Archive::Bytes bytes{42};
    assert(!Archive::capture(original,bytes) && bytes==Archive::Bytes{42});
    // Schema 1 fixture independently produced and restored with GCC and MSVC.
    // Changing these bytes calls for an explicit archive compatibility review.
    SimulationState fixture;
    assert(fixture.model.configure(20,{{1,0}}));
    assert(fixture.participants.assign(fixture.participants.allocate(),"West"));
    fixture.matchId="CrossCompiler";
    fixture.model.advance(.03125);
    assert(fixture.model.submit({Action::Spawn,1,1,0}));
    assert(Archive::capture(fixture,bytes) && bytes.size()==1351);
    Id golden=0;
    for (size_t i=0;i<8;++i) golden|=Id(bytes[bytes.size()-8+i])<<(8*i);
    assert(golden==0x06a2c680382baf44ull);
    original.matchId="example";
    assert(original.participants.assign(original.participants.allocate(),"West"));
    assert(original.model.configure(20,prototypeTypes()) && configureNativeEconomy(original.model.economy()));
    assert(original.model.economy().open(1));
    original.model.advance(.03125);
    assert(original.model.submit({Action::Spawn,1,1,0}) && original.model.submitTrade(1,5,1,false));
    assert(original.model.damage(1,10));
    original.clock=2;
    original.viewers={1,2};
    assert(original.shared.begin(2,0,10) && original.shared.prepare(0,1) &&
        original.shared.prepare(1,1) && original.shared.vote(1,2));
    auto restored=roundTrip(original);
    assert(restored.shared.vote(0,2) && restored.shared.status(2)==CameraState::Skipped);
    assert(restored.participants.allocate()==2 && restored.participants.seatFor(1)=="West");
    original.model.advance(.02);
    restored.model.advance(.02);
    assert(original.model.time()==1 && restored.model.state().at(1).health==90 &&
        restored.model.diagnosticHash()==original.model.diagnosticHash());
    const Id signature=Archive::content(original);
    assert(Archive::capture(original,bytes));
    Archive::Bytes before,after;
    assert(Archive::capture(restored,before));
    auto reject=[&](Archive::Bytes bad,bool repair=false) {
        if (repair) {
            Id hash=14695981039346656037ull;
            for (size_t i=0;i<bad.size()-8;++i) hash=(hash^bad[i])*1099511628211ull;
            for (size_t i=0;i<8;++i) bad[bad.size()-8+i]=std::uint8_t(hash>>(8*i));
        }
        assert(!Archive::restore(bad,signature,restored));
        assert(Archive::capture(restored,after) && before==after);
    };
    reject({});
    for (size_t i:{0u,4u,8u,12u,23u}) {
        auto bad=bytes;
        bad[i]^=0x80;
        reject(bad,true);
    }
    // A correctly checksummed archive with an impossible viewer count.
    auto invalid=bytes;
    invalid.erase(invalid.end()-12,invalid.end()-8);
    invalid[invalid.size()-16]=1;
    reject(invalid,true);
    auto bad=bytes;
    bad[bad.size()/2]^=1;
    reject(bad);
    bad=bytes;
    bad.pop_back();
    reject(bad,true);
    bad=bytes;
    bad.push_back(0);
    reject(bad,true);
    SimulationState other;
    assert(other.model.configure(30,prototypeTypes()));
    assert(!Archive::restore(bytes,Archive::content(other),restored));
    assert(Archive::capture(restored,after) && before==after);
    assert(original.model.beginCapture() && !Archive::capture(original,after) && after==before);
    assert(original.model.endCapture() && original.model.shutdown() && !Archive::capture(original,after));
    std::puts("RTS serialization tests passed");
}

static void integrationBalanceTests(const rts::Model& base,const rts::AIProfile& plan) {
    using namespace rts;
    for (bool hill:{false,true}) {
        Model game=base;
        assert(game.bindTerritories({{"Ridge",{{-900,-600,-100},{900,600,100}},40,40,1,25}},7,2));
        assert(game.bindGameMode(hill ? GameModeRules{"KingOfTheHill",VictoryMode::Hill,"Ridge",100} :
            GameModeRules{"Stronghold",VictoryMode::Headquarters}));
        assert(game.bindAI(plan,2) && deployBases(game,7,2));
        game.setPaused(true);
        assert(game.step());
        if (hill) {
            // One ordinary West order should deny the idle opening without granting resources.
            auto defense=game;
            assert(defense.submit({Action::Move,7,0,4,{{0,-500,0},{}}}));
            const auto contested=measureOpening(defense,2,2);
            assert(contested.capture==393 && contested.assault==321 && contested.ended &&
                contested.ticks==492 && contested.winner==2 && contested.hold==100);
        }
        SimulationState battle;
        battle.model=game;
        while (battle.model.time()<250) assert(battle.model.step());
        auto resumed=roundTrip(battle);
        CommandHistory history;
        assert(history.begin(battle,"Summit"));
        while (!battle.model.outcome().ended) {
            history.beforeTick(battle.model);
            assert(battle.model.step() && resumed.model.step());
            history.afterTick(battle.model,battle.mission);
            assert(battle.model.diagnosticHash()==resumed.model.diagnosticHash());
            assert(battle.model.time()<=704);
        }
        assert(resumed.model.time()==(hill?341u:704u) && resumed.model.outcome().winner==2);
        SimulationArchive::Bytes live,loaded,recording;
        assert(!history.active() && !history.inputs() && history.exportBytes(recording));
        const auto replay=CommandHistory::verifyBytes(recording,"Summit",SimulationArchive::content(battle));
        assert(replay.verified() && replay.tick==battle.model.time() && replay.actual==battle.model.diagnosticHash());
        assert(SimulationArchive::capture(battle,live) && SimulationArchive::capture(resumed,loaded) && live==loaded);
        assert(roundTrip(battle).model.phase()==Phase::Completed);
        auto partial=game;
        const auto early=measureOpening(partial,2,2,96);
        assert(!early.ended && early.ticks==96 && !early.capture && !early.research && !early.assault);
        assert(game.time()==1 && game.state().size()==16);
        // Additional idle West units are outside the battle and must not change its result.
        for (int count:{16,64,256}) {
            Model trial=game;
            for (int i=16;i<count;++i) {
                const Vector3 pos{5000.+200*(i%16),5000.+200*(i/16),0};
                assert(trial.submit({Action::SpawnAt,7,1,0,{pos,{}}}));
            }
            const auto begin=std::chrono::steady_clock::now();
            const auto report=measureOpening(trial,2,2);
            const auto elapsed=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin);
            assert(report.ended && report.winner==2 && report.ticks==(hill ? 341u : 704u));
            assert(report.capture==97 && report.research==101 && report.assault==301);
            assert(report.hold==(hill ? 100 : 0) && report.peak==count+4);
            assert(report.trained==2 && !report.rejected && !trial.step() && !trial.queued());
            std::printf("RTS balance %s initial=%d peak=%d ticks=%d us/step=%.2f\n",
                hill ? "SummitRush" : "SummitSiege",count,report.peak,static_cast<int>(report.ticks),
                elapsed.count()/(report.ticks-1));
        }
    }
    std::puts("RTS strategy integration tests passed");
}

static void strategicAITests() {
    using namespace rts;
    for (int wave:{1,2}) {
        Model m;
        assert(m.configure(20,referenceTypes(),{},referenceObstacles(),160,2,headquarters) && configureNativeEconomy(m.economy()));
        Faction side;
        side.id=side.title="Academy";
        side.resources={{1,1100},{2,400}};
        side.technologies={"Metallurgy","Armaments"};
        TechnologyCatalog catalog;
        assert(catalog.add(m.economy(),{"Metallurgy",{{1,50},{2,25}},40}).empty());
        assert(catalog.add(m.economy(),{"Armaments",{{1,100},{2,50}},60,{"Metallurgy"},{5}}).empty());
        assert(side.resolve(catalog).empty() && side.assign(m,7) && side.assign(m,2));
        assert(m.bindSight({1400,1000,40,false},7,2));
        AIProfile plan{"Marshal",10,3,1400,{{400,-2050,0}},wave,{-700,1300,0},{-850,250,0},{0,550,0},side.technologies};
        if (wave==2) integrationBalanceTests(m,plan);
        auto bad=plan;
        bad.posts.front()={400,-2540,0};
        assert(!m.bindAI(bad,2));
        bad=plan;
        bad.wave=-1;
        assert(!m.bindAI(bad,2));
        bad=plan;
        bad.research.pop_back();
        assert(!m.bindAI(bad,2));
        bad=plan;
        std::reverse(bad.research.begin(),bad.research.end());
        assert(!m.bindAI(bad,2));
        bad=plan;
        bad.research.push_back("metallurgy");
        assert(!m.bindAI(bad,2));
        bad=plan;
        bad.budget=1;
        assert(!m.bindAI(bad,2));
        bad=plan;
        bad.outpost=bad.factory;
        assert(!m.bindAI(bad,2));
        bad=plan;
        bad.rally.z=100001;
        assert(!m.bindAI(bad,2));
        assert(m.bindAI(plan,2) && deployBases(m,7,2));
        m.setPaused(true);
        const auto& stats=m.computerStats();
        // No funds means no holds or free purchases. Workers can still
        // bootstrap research by actually delivering both resource types.
        Model poor=m;
        assert(poor.economy().adjust(2,1,-1100) && poor.economy().adjust(2,2,-400));
        for (int i=0;i<12;++i) assert(poor.step());
        assert(poor.computerStats().gathers && !poor.computerStats().studies &&
            !poor.computerStats().training && !poor.computerStats().builds);
        for (int i=0;i<250;++i) assert(poor.step());
        assert(poor.computerStats().studies && !poor.computerStats().rejected);
        assert(poor.economy().find(7)->available==side.resources);
        for (int i=0;i<1000 && !m.outcome().ended;++i) {
            assert(m.step() && m.queued()<=3);
            if (!i) assert(m.queued()==2 && !stats.studies && !stats.gathers);
            if (i==1) {
                const auto& wallet=*m.economy().find(2);
                assert(wallet.available.at(1)==1050 && wallet.held.at(1)==50);
                assert(wallet.available.at(2)==375 && wallet.held.at(2)==25);
            }
            if (i==299 && wave==2) assert(stats.training==2 && !stats.attacking);
            if (i==449) {
                Model losses=m;
                int deployed=0;
                for (const auto& pair:losses.state()) {
                    if (pair.second.owner!=2 || pair.second.key!=5) continue;
                    ++deployed;
                    assert(losses.damage(pair.first,150));
                }
                assert(deployed==wave && stats.attacking);
                for (int j=0;j<12;++j) assert(losses.step());
                assert(!losses.computerStats().attacking);
                if (wave==1) assert(losses.computerStats().training==2);
            }
            if (stats.attacking) assert(stats.training>=static_cast<Id>(wave));
        }
        assert(m.outcome().winner==2 && !m.step() && !m.queued());
        assert(stats.gathers>=2 && stats.studies==2 && stats.builds==2 && !stats.rejected);
        assert(stats.training==static_cast<Id>(wave) && stats.attacks && m.research(2)->completed.size()==2);
    }
    std::puts("RTS strategic AI tests passed");
}

static void aiFrameworkTests() {
    using namespace rts;
    AIProfile guard{"Sentinel",10,1,5000,{{0,900,0}}};
    assert(guard.valid({}));
    auto bad=guard; bad.interval=0;
    assert(!bad.valid({}));
    bad=guard; bad.budget=17;
    assert(!bad.valid({}));
    bad=guard; bad.posts.push_back(bad.posts.front());
    assert(!bad.valid({}));
    bad=guard; bad.posts[0].z=100001;
    assert(!bad.valid({}));
    bad=guard; bad.posts.clear();
    assert(!bad.valid({}));
    AIPlanner planner;
    AIObservation board{{{10,{},false,false},{12,{},false,false}},{{9,{100,0,0}},{2,{-100,0,0}}}};
    auto first=planner.decide(guard,board);
    assert(first.size()==1 && first.front().unit==10 && first.front().target==2);
    assert(planner.decide(guard,board).front().unit==12);
    board.contacts.clear();
    board.units[0].engaged=true;
    board.units[1].moving=true;
    assert(planner.decide(guard,board).empty());

    auto prepare=[&](Model& m,bool wall,bool sealed) {
        std::vector<Barrier> blocks;
        if (sealed) blocks.push_back({-100000,1400,100000,1450});
        assert(m.configure(20,referenceTypes(),{},blocks,0,2,headquarters) && configureNativeEconomy(m.economy()));
        Faction side;
        side.id=side.title="Patrol";
        side.starters={3,3,5};
        assert(side.assign(m,7) && side.assign(m,2));
        assert(!m.bindAI(guard,2) && m.bindTeams({"A","B"},7,2,true));
        SightRules sight{1400,1000,40,false};
        if (wall) sight.walls.push_back({{-10000,500,10000,700},500});
        assert(m.bindSight(sight,7,2) && !m.bindAI(guard,99) && m.bindAI(guard,2) && !m.bindAI(guard,7));
        assert(deployBases(m,7,2,side.starters,side.starters));
        m.setPaused(true);
    };
    Model open,hidden;
    prepare(open,false,false);
    prepare(hidden,true,false);
    for (auto* m:{&open,&hidden}) {
        assert(m->step() && m->queued()==1 && !m->route(12));
        m->advance(10);
        assert(m->time()==1 && m->computerStats().decisions==1);
        for (int i=1;i<60;++i) assert(m->step());
        const auto& stats=m->computerStats();
        assert(stats.moves==1 && !stats.attacks && stats.decisions==6 && stats.lastTick==51);
        assert(m->state().at(12).transform.position.y==900);
        assert(m->submit({Action::Teleport,7,0,4,{{0,450,0},{}}}));
        assert(m->step() && !stats.attacks);
    }
    assert(open.queued()==1 && !hidden.queued());
    assert(open.step() && open.state().at(4).health==135 && open.computerStats().attacks==1);
    assert(hidden.step() && hidden.state().at(4).health==150 && !hidden.computerStats().attacks);
    assert(open.submit({Action::Teleport,7,0,4,{{0,-2050,0},{}}}) && open.step());
    // The old location is still in sight, so the marker is cleared immediately.
    assert(!open.state().at(12).attackTarget && !open.sight(2)->live.count(4) && !open.sight(2)->contacts.count(4));
    for (int i=0;i<10;++i) assert(open.step());
    assert(!open.queued() && open.computerStats().attacks==1);
    assert(open.requestTreaty(7,2) && open.submit({Action::Teleport,7,0,4,{{0,450,0},{}}}));
    for (int i=0;i<20;++i) assert(open.step());
    assert(open.computerStats().attacks==1 && open.state().at(4).health==135);
    assert(open.damage(9,150) && open.step() && open.outcome().ended && !open.queued() && !open.step());

    // Depart before the next decision. Even a retained sighting is not a live target.
    Model memory;
    prepare(memory,false,false);
    for (int i=0;i<51;++i) assert(memory.step());
    assert(memory.submit({Action::Teleport,7,0,4,{{0,-400,0},{}}}) && memory.step());
    assert(memory.sight(2)->live.count(4));
    assert(memory.submit({Action::Teleport,2,0,12,{{0,2050,0},{}}}) && memory.step());
    for (int i=0;i<10;++i) assert(memory.step());
    assert(memory.sight(2)->contacts.count(4) && !memory.sight(2)->live.count(4));
    assert(memory.computerStats().moves==2 && !memory.computerStats().attacks && !memory.computerStats().rejected);

    // Fixed-step decisions do not depend on how many ticks a render frame processes.
    Model stepped,batched;
    prepare(stepped,false,false);
    prepare(batched,false,false);
    batched.setPaused(false);
    for (int frame=0;frame<20;++frame) {
        batched.advance(.25);
        for (int i=0;i<5;++i) assert(stepped.step());
        assert(stepped.time()==batched.time() && stepped.queued()==batched.queued());
        assert(stepped.computerStats().lastTick==batched.computerStats().lastTick);
        assert(stepped.computerStats().decisions==batched.computerStats().decisions);
        assert(pathLength(stepped.state().at(12).transform.position,batched.state().at(12).transform.position)==0);
    }
    // A later order cannot make another player's soldier an AI-controlled unit.
    assert(stepped.submit({Action::Move,2,0,4,{{0,0,0},{}}}) && stepped.step());
    assert(stepped.computerStats().rejected==1 && !stepped.route(4));
    assert(stepped.damage(12,150) && stepped.step());
    for (int i=0;i<20;++i) assert(stepped.step());
    assert(!stepped.state().count(12) && !stepped.queued() && stepped.computerStats().moves==1);

    // A valid post beyond an impassable map barrier must use normal path validation.
    Model sealed;
    prepare(sealed,false,true);
    for (int i=0;i<12;++i) assert(sealed.step());
    assert(sealed.computerStats().rejected==2 && !sealed.computerStats().moves && !sealed.route(12));
    assert(sealed.state().at(12).transform.position.y==2050);
    std::puts("RTS AI framework tests passed");
}

static void formationTests() {
    using namespace rts;
    std::vector<ScriptLine> ops;
    assert(compileScript("RTSAddSelection 2\nRTSFormation Line",ops).empty());
    assert(!compileScript("RTSFormation Scatter",ops).empty());
    Shape mode;
    assert(parseShape("wEDge",mode) && mode==Shape::Wedge && !parseShape("Unknown",mode));
    auto east=formationSlots({{-100,0,0},{-200,0,600},{-300,0,0}},{900,0,0},Shape::Column,300);
    assert(east.size()==3 && east[0].x==1200 && east[1].x==900 && east[1].z==600 && east[2].x==600);
    // A queued mixed group keeps the assigned planes and counts against the
    // same admission budget as individual orders.
    Model mixed;
    assert(mixed.configure(20,referenceTypes()) && mixed.bindNavigation({5,600,90,4}));
    assert(mixed.bindFormation({Shape::Line,300}));
    mixed.setPaused(true);
    assert(mixed.submit({Action::SpawnAt,0,3,0,{{-150,0,0},{}}}));
    assert(mixed.submit({Action::SpawnAt,0,5,0,{{150,0,0},{}}}) && mixed.step());
    assert(mixed.submitFormation({0,{1,2},{0,500,0},Shape::Line,false,1}));
    assert(mixed.step() && mixed.route(1)->back().position.z==0 && mixed.route(2)->back().position.z==600);
    for (size_t i=0;i<Model::commandLimit-1;++i) assert(mixed.submit({Action::Stop,0,0,1}));
    assert(!mixed.submitFormation({0,{1,2},{0,800,0},Shape::Line,true,2}));
    assert(mixed.queued()==Model::commandLimit-1);
    for (auto shape:{Shape::Line,Shape::Wedge,Shape::Column}) {
        std::vector<Vector3> starts(64);
        const auto slots=formationSlots(starts,{50,-25,0},shape,300);
        assert(slots.size()==64);
        double x=0,y=0;
        for (size_t i=0;i<slots.size();++i) {
            x+=slots[i].x;
            y+=slots[i].y;
            for (size_t j=0;j<i;++j) assert(pathLength(slots[i],slots[j])>299.99);
        }
        assert(std::abs(x/64-50)<1.e-6 && std::abs(y/64+25)<1.e-6);
        starts.push_back({});
        assert(formationSlots(starts,{},shape,300).empty());
    }
    for (bool wide:{false,true}) for (auto shape:{Shape::Line,Shape::Wedge,Shape::Column}) {
        Model m;
        NavigationRules lanes{5,600,90,4,{{-3500,-120,-220,120},{220,-120,3500,120}}};
        assert(m.configure(20,referenceTypes(),{},{},160) && !m.bindFormation({shape,300}));
        assert(m.bindNavigation(lanes) && !m.bindFormation({shape,179}) && m.bindFormation({shape,300}));
        assert(!m.bindFormation({shape,300}));
        m.setPaused(true);
        if (wide) {
            for (double x:{0.,-300.,300.}) assert(m.submit({Action::SpawnAt,0,3,0,{{x,-1000,0},{}}}));
        } else {
            for (double y:{-1150.,-1600.,-2050.}) assert(m.submit({Action::SpawnAt,0,3,0,{{0,y,0},{}}}));
        }
        assert(m.step());
        verifyOrderReplay(m,[&](Model& copy) {
            assert(copy.submitFormation({0,{1,2},{0,900,0},shape,false,1}));
        });
        assert(!m.submitFormation({1,{1,2},{0,900,0},shape,false,1}));
        assert(!m.submitFormation({0,{1,1},{0,900,0},shape,false,1}));
        assert(!m.submitFormation({0,{2,1},{0,900,0},shape,false,1}));
        assert(!m.submitFormation({0,{1,2},{0,900,0},Shape::Free,false,1}));
        assert(m.submitFormation({0,{1,2,3},{0,900,0},Shape::Default,false,1}));
        assert(m.queued()==3 && m.step() && !m.queued());
        assert(m.submitFormation({0,{1,2,3},{800,0,0},Shape::Line,false,2}));
        assert(m.step());
        auto results=m.drain();
        assert(std::any_of(results.begin(),results.end(),[](auto e){return e.request==2 && e.result==Result::Blocked;}));
        std::set<Id> crossed;
        for (int i=0;i<210;++i) {
            assert(m.step());
            for (const auto& pair:m.state()) {
                const auto p=pair.second.transform.position;
                assert(std::abs(p.x)<=300);
                if (std::abs(p.y)<=280) {
                    assert(std::abs(p.x)<60);
                    crossed.insert(pair.first);
                }
            }
        }
        assert(crossed.size()==3);
        const auto a=m.state().at(1).transform.position,b=m.state().at(2).transform.position,c=m.state().at(3).transform.position;
        assert(a.x==0 && a.y==(shape==Shape::Line ? 900 : shape==Shape::Wedge ? 1100 : 1200));
        assert(b.x==(shape==Shape::Column ? 0 : -300) && c.x==-b.x && a.y+b.y+c.y==2700);
        assert(m.submitFormation({0,{1,2,3},{0,1700,0},shape,false,3}));
        assert(m.submitFormation({0,{1,2,3},{0,2500,0},shape,true,4}));
        assert(m.step() && m.route(1)->size()==2 && m.route(1)->back().position.y==a.y+1600);
        assert(m.submit({Action::Destroy,0,0,2}) && m.submitFormation({0,{1,2,3},{0,4000,0},shape,false,5}));
        assert(m.step() && m.route(1)->back().position.y==a.y+1600);
    }
    std::puts("RTS formation tests passed");
}

static void navigationTests() {
    using namespace rts;
    NavigationRules rules{5,600,90,4,{{-250,-120,250,120}},{{650,-120,1100,120}}};
    Model lanes;
    assert(lanes.configure(20,referenceTypes(),{},{},160));
    auto bad=rules;
    bad.airType=3;
    assert(!lanes.bindNavigation(bad));
    bad=rules; bad.ground[0].x0=300;
    assert(!lanes.bindNavigation(bad));
    bad=rules; bad.yieldTicks=0;
    assert(!lanes.bindNavigation(bad));
    bad=rules; bad.altitude=0;
    assert(!lanes.bindNavigation(bad));
    bad=rules; bad.air.resize(13,bad.air.front());
    assert(!lanes.bindNavigation(bad));
    assert(lanes.bindNavigation(rules) && !lanes.bindNavigation(rules));
    assert(validDeployment(lanes,-1,{3,3,5}));
    assert(!lanes.clearFor(3,{0,0,0}) && lanes.clearFor(5,{0,0,600}));
    assert(lanes.clearFor(3,{800,0,0}) && !lanes.clearFor(5,{800,0,600}));
    lanes.setPaused(true);
    for (int key:{3,5}) assert(lanes.submit({Action::SpawnAt,0,key,0,{{0,-1000,0},{}}}));
    assert(lanes.step() && lanes.state().at(2).transform.position.z==600);
    for (Id id:{1,2}) assert(lanes.submit({Action::Move,0,0,id,{{0,1000,0},{}}}));
    assert(lanes.step() && lanes.route(1)->size()==3 && lanes.route(2)->size()==1);
    assert(lanes.submit({Action::Move,0,0,1,{{0,0,0},{}}}));
    assert(lanes.submit({Action::Teleport,0,0,2,{{0,0,0},{}}}));
    assert(lanes.submit({Action::AppendMove,0,0,2,{{800,0,0},{}}}));
    for (int i=0;i<160;++i) {
        assert(lanes.step());
        for (Id id:{1,2}) {
            const auto& e=lanes.state().at(id);
            assert(lanes.clearFor(e.key,e.transform.position));
            assert(e.transform.position.z==(id==1 ? 0 : 600));
        }
    }
    assert(lanes.state().at(1).transform.position.y==1000 && lanes.state().at(2).transform.position.y==1000);
    Model crowd;
    assert(crowd.configure(20,referenceTypes()) && crowd.bindNavigation({5,600,90,4}));
    crowd.setPaused(true);
    for (double x:{-300.,0.}) assert(crowd.submit({Action::SpawnAt,0,3,0,{{x,0,0},{}}}));
    assert(crowd.submit({Action::Move,0,0,1,{{300,0,0},{}}}));
    assert(crowd.submit({Action::AppendMove,0,0,1,{{300,150,0},{}}}));
    for (int i=0;i<80;++i) {
        assert(crowd.step());
        auto p=crowd.state().at(1).transform.position;
        assert(std::abs(p.x)>90 || std::abs(p.y)>90);
    }
    assert(!crowd.route(1) && crowd.state().at(1).transform.position.y==150);
    const auto notes=crowd.drainNotices();
    assert(notes.size()==1 && notes[0].text=="Traffic detour #1");
    crowd.drain();
    assert(crowd.submit({Action::Move,0,0,1,{{0,0,0},{}}}));
    for (int i=0;i<80;++i) assert(crowd.step());
    const auto events=crowd.drain();
    assert(!crowd.route(1) && events.back().result==Result::Blocked);
    assert(crowd.submit({Action::Destroy,0,0,2}) && crowd.submit({Action::Move,0,0,1,{{0,0,0},{}}}));
    for (int i=0;i<20;++i) assert(crowd.step());
    assert(!crowd.route(1) && pathLength(crowd.state().at(1).transform.position,{})==0);
    // Opposing orders must resolve in both axes, with no overlapping centers.
    for (bool horizontal:{false,true}) {
        Model crossing;
        assert(crossing.configure(20,referenceTypes()) && crossing.bindNavigation({5,600,90,4}));
        crossing.setPaused(true);
        auto point=[&](double v){return Vector3{horizontal?v:0,horizontal?0:v,0};};
        for (double v:{-500.,500.})
            assert(crossing.submit({Action::SpawnAt,0,3,0,{point(v),{}}}));
        for (Id id:{1,2})
            assert(crossing.submit({Action::Move,0,0,id,{point(id==1?500:-500),{}}}));
        for (int n=0;n<220;++n) {
            assert(crossing.step());
            const auto a=crossing.state().at(1).transform.position,b=crossing.state().at(2).transform.position;
            assert(std::abs(a.x-b.x)>90 || std::abs(a.y-b.y)>90);
        }
        for (Id id:{1,2}) assert(pathLength(crossing.state().at(id).transform.position,point(id==1?500:-500))==0);
    }
    Model factory;
    assert(factory.configure(20,referenceTypes()) && configureNativeEconomy(factory.economy()));
    assert(factory.economy().open(0) && factory.bindNavigation(rules));
    factory.setPaused(true);
    assert(factory.submit({Action::SpawnAt,0,4,0,{{420,-800,0},{}}}));
    assert(factory.submit({Action::Rally,0,0,1,{{800,800,0},{}}}));
    assert(factory.submit({Action::Produce,0,0,1}));
    for (int n=0;n<40;++n) assert(factory.step());
    assert(factory.route(2) && factory.route(2)->size()>1 && factory.state().at(2).transform.position.z==600);
    for (int n=0;n<100;++n) assert(factory.step());
    assert(pathLength(factory.state().at(2).transform.position,{800,800,600})==0);
    std::puts("RTS navigation tests passed");
}

static void territoryTests() {
    using namespace rts;
    TerritorySpec ridge{"Ridge",{{-100,-100,-50},{100,100,50}},3,20,1,25};
    auto bad=ridge;
    bad.id="riDGe";
    assert(!validTerritories({ridge,bad},{}));
    std::vector<TerritorySpec> limit;
    for (int i=0;i<9;++i) {
        auto box=ridge;
        box.id+=std::to_string(i);
        limit.push_back(box);
        assert(validTerritories(limit,{})==(i<8));
    }
    bad=ridge; bad.captureTicks=0;
    assert(!validTerritories({bad},{}));
    bad=ridge; bad.period=19;
    assert(!validTerritories({bad},{}));
    bad=ridge; bad.box.upper.z=100001;
    assert(!validTerritories({bad},{}));
    bad=ridge; bad.amount=-1;
    assert(!validTerritories({bad},{}));
    bad=ridge; bad.resource=3;
    assert(!validTerritories({bad},{}));
    Model m;
    assert(m.configure(20,referenceTypes(),{},{},0,2,headquarters) && configureNativeEconomy(m.economy()));
    Faction side;
    side.id=side.title="Guard";
    assert(side.assign(m,0) && side.assign(m,1) && m.bindTeams({"A","B"},0,1));
    TerritorySpec base{"Base",{{300,-2600,-100},{500,-2400,100}},1,20,2,10};
    assert(!m.bindTerritories({ridge,bad},0,1) && m.territories().empty());
    assert(!m.bindTerritories({ridge},0,0) && m.bindTerritories({ridge,base},0,1));
    assert(!m.bindTerritories({ridge},0,1) && deployBases(m,0,1));
    m.setPaused(true);
    auto steps=[&](int n){while (n-->0) assert(m.step());};
    auto jump=[&](int player,Id id,double y){assert(m.submit({Action::Teleport,player,0,id,{{0,y,0},{}}}));};
    auto funds=[&](int player){return m.economy().find(player)->available.at(1);};
    const auto& z=m.territories()[0];
    steps(1);
    assert(z.owner==-1 && m.territories()[1].owner==-1);
    // An airborne unit outside the slab cannot claim it. The upper face counts.
    assert(m.submit({Action::Teleport,0,0,4,{{400,-2540,101},{}}}));
    steps(1);
    assert(m.territories()[1].owner==-1);
    assert(m.submit({Action::Teleport,0,0,4,{{400,-2540,100},{}}}));
    steps(1);
    assert(m.territories()[1].owner==0);
    assert(m.damage(4,80));
    steps(20);
    assert(!m.state().count(4) && m.economy().find(0)->available.at(2)==260);
    assert(m.drainNotices().size()==1);
    jump(0,2,-100); jump(0,3,0); steps(2);
    assert(z.progress==2 && z.claimant==0);
    m.advance(10);
    assert(z.progress==2);
    jump(1,10,100); steps(3);
    assert(z.contested && !z.progress && z.owner==-1);
    jump(1,10,101); steps(3);
    assert(z.owner==0 && !z.contested && z.elapsed==0);
    jump(0,2,-500); jump(0,3,-600); steps(19);
    assert(funds(0)==500 && z.elapsed==19);
    jump(1,10,0); steps(2);
    assert(z.claimant==1 && z.elapsed==19 && funds(0)==500);
    jump(1,10,500); steps(1);
    assert(funds(0)==525 && funds(1)==500 && !z.progress);
    assert(m.requestTreaty(0,2) && m.requestTreaty(1,2));
    jump(1,10,0); steps(4);
    assert(z.owner==0 && !z.progress && z.elapsed==4);
    assert(m.requestTreaty(0,0)); steps(3);
    assert(z.owner==1 && z.elapsed==0);
    assert(m.economy().credit(1,1,1498));
    steps(19);
    assert(funds(1)==1998);
    steps(21);
    assert(funds(1)==2000 && funds(0)==525);
    auto notices=m.drainNotices();
    assert(std::count_if(notices.begin(),notices.end(),[](const auto& notice){
        return notice.player==1 && notice.text=="Territory Ridge +2 Metal";
    })==1);
    assert(std::count_if(notices.begin(),notices.end(),[](const auto& notice){
        return notice.text.find("Territory Ridge ")==0;
    })==2);
    steps(19);
    assert(m.damage(1,150) && m.step() && m.outcome().ended && z.elapsed==19 && !m.step());
    std::puts("RTS territory tests passed");
}

static void intelligenceTests() {
    using namespace rts;
    SightView view;
    view.live={1,2};
    view.contacts.emplace(3,Sighting{5,false,{1,2,3},42});
    Intelligence policy{false,false};
    assert(!policy.permits(nullptr,1) && policy.permits(&view,1) && !policy.permits(&view,3));
    Entity unit{7,3,0,0};
    unit.harvest.cargo=25;
    unit.harvest.cargoKey=1;
    unit.harvest.source=3;
    unit.harvest.destination=1;
    unit.site.builder=3;
    unit.attackTarget=3;
    unit.nextFire=100;
    unit.production.hasRally=true;
    unit.production.orders={42};
    unit.statuses.push_back({{},1,90,0});
    const auto own=policy.report(view,7,unit);
    assert(!own.harvest.source && !own.site.builder && !own.attackTarget && own.harvest.destination==1);
    assert(own.nextFire==100 && own.production.hasRally && own.production.orders.size()==1 &&
           own.harvest.cargo==25 && !own.statuses.empty());
    const auto limited=policy.report(view,2,unit);
    assert(!limited.harvest.cargo && !limited.harvest.cargoKey && limited.statuses.empty());
    assert(!limited.production.hasRally && limited.production.orders.empty() && !limited.nextFire);
    policy={true,true};
    view.live.insert(3);
    const auto detailed=policy.report(view,2,unit);
    assert(detailed.harvest.cargo==25 && detailed.harvest.cargoKey==1 && detailed.statuses.size()==1);
    assert(!detailed.attackTarget && !detailed.harvest.source && !detailed.harvest.destination);
    assert(detailed.production.orders.empty() && !detailed.production.hasRally);
    assert(policy.report(view,7,unit).attackTarget==3 && unit.harvest.source==3);
    Script script;
    std::ifstream input("Scripts/SilentWatch.rts");
    std::ostringstream source;
    source<<input.rdbuf();
    assert(!source.str().empty() && compileScript(source.str(),script.code).empty());
    std::puts("RTS intelligence tests passed");
}

static void visibilityTests() {
    using namespace rts;
    SightRules rules{1400,1000,3,true};
    assert(rules.valid() && !SightRules{}.valid());
    auto bad=rules;
    bad.memory=-1;
    assert(!bad.valid());
    bad=rules;
    bad.walls={{{0,0,0,1},200}};
    assert(!bad.valid());
    assert(rules.reaches({},{300,400,0},500) && !rules.reaches({},{300,400,1},500));
    SightRules ridge{3000,800,0,false,{{{-100,-10,100,10},200}}};
    assert(ridge.valid() && !ridge.reaches({0,-500,100},{0,500,100},3000));
    assert(ridge.reaches({0,-500,101},{0,500,101},3000));
    assert(ridge.reaches({0,-500,0},{0,500,300},3000));
    assert(!ridge.reaches({0,500,200},{0,-500,0},3000));
    assert(ridge.reaches({101,-500,0},{101,500,0},3000));
    Model m;
    assert(m.configure(20,referenceTypes(),{},{},0,2,headquarters) && configureNativeEconomy(m.economy()));
    Faction side;
    side.id=side.title="Scouts";
    side.abilities={"Shot"};
    side.book={{"shot",{"Shot",5,AbilityEffect::EnemyDamage,10,5000,5,1,{{2,10}}}}};
    assert(side.assign(m,0) && side.assign(m,1));
    assert(!m.bindSight(rules,0,1) && m.bindTeams({"A","B"},0,1));
    assert(!m.bindSight(bad,0,1) && m.bindSight(rules,0,1) && !m.bindSight(rules,0,1));
    assert(deployBases(m,0,1,{3,3,5},{3,3,5}));
    m.setPaused(true);
    assert(m.step());
    {
        SimulationState fog;
        fog.model=m;
        assert(fog.participants.assign(0,"West") && fog.participants.assign(1,"East"));
        CommandHistory history;
        assert(history.begin(fog,"Fog"));
        auto jumpScout=[&](double y) {
            assert(fog.model.submit({Action::Teleport,0,0,2,{{0,y,0},{}}}));
            history.beforeTick(fog.model);
            assert(fog.model.step());
            history.afterTick(fog.model,fog.mission);
        };
        jumpScout(850);
        jumpScout(-1800);
        SimulationArchive::Bytes bytes;
        ReplayViewer viewer;
        assert(history.exportBytes(bytes) && viewer.open(bytes,"Fog",fog,0));
        assert(!viewer.entities().count(12) && viewer.entities().count(4));
        assert(viewer.seek(2) && viewer.entities().count(12));
        assert(viewer.seek(3) && !viewer.entities().count(12));
        assert(viewer.seek(2) && viewer.entities().count(12));
        assert(viewer.seek(1) && !viewer.entities().count(12));
        auto wrong=fog;
        wrong.participants={};
        assert(wrong.participants.assign(0,"East") && !viewer.open(bytes,"Fog",wrong,0));
        assert(viewer.open(bytes,"Fog",fog,1) && viewer.entities().count(12) && !viewer.entities().count(4));
    }
    const auto& west=*m.sight(0);
    const auto& east=*m.sight(1);
    assert(!m.sight(3) && west.live.count(4) && !west.live.count(12) && !east.live.count(4));
    assert(!west.live.count(14) && !east.live.count(6));
    const int tile=18*SightView::width+12;
    assert(!west.ground[tile] && east.ground[tile]==2);
    Command attack{Action::Attack,0,0,4,{},false,0,12};
    assert(m.submit(attack) && m.requestAbility(0,4,"Shot",12) && m.step());
    assert(!m.state().at(4).attackTarget && !m.casting(4));
    auto jump=[&](int player,Id id,double y){assert(m.submit({Action::Teleport,player,0,id,{{0,y,0},{}}}));};
    jump(0,2,850);
    assert(m.requestAbility(0,4,"Shot",12) && m.step() && m.casting(4));
    assert(west.live.count(12) && west.ground[tile]==2);
    jump(0,2,-1150);
    assert(m.step() && !m.casting(4) && m.economy().find(0)->available.at(2)==250);
    assert(!west.live.count(12) && west.ground[tile]==1 && west.contacts.at(12).seen==3);
    jump(1,12,2700);
    assert(m.step() && west.contacts.at(12).point.y==2050);
    m.advance(5);
    assert(m.time()==5 && m.step() && west.contacts.count(12));
    assert(m.step() && !west.contacts.count(12) && m.sightChanged()==7);
    assert(m.requestTreaty(0,2) && m.requestTreaty(1,2) && m.step());
    assert(west.live.count(12) && east.live.count(4));
    assert(m.requestTreaty(1,0) && m.step() && !west.live.count(12));
    jump(0,2,1400);
    assert(m.submit(attack) && m.step() && m.state().at(4).attackTarget==12);
    jump(0,2,-1150);
    assert(m.step() && !m.state().at(4).attackTarget && !m.route(4));
    assert(m.damage(12,999) && m.step() && west.contacts.count(12));
    jump(0,2,1400);
    assert(m.step() && !west.contacts.count(12));
    Script script;
    std::ifstream input("Scripts/ScoutWatch.rts");
    std::ostringstream source;
    source<<input.rdbuf();
    assert(compileScript(source.str(),script.code).empty());
    jump(0,4,-8000);
    assert(m.step() && west.live.count(4));
    assert(m.damage(4,999) && m.step() && !west.contacts.count(4));
    std::puts("RTS visibility tests passed");
}

static void diplomacyTests() {
    using namespace rts;
    TeamRules rules{"Dawn","Dusk",0,true};
    assert(rules.valid());
    assert((!TeamRules{"A","a"}.valid() && !TeamRules{"","B"}.valid() &&
            !TeamRules{"A","B",3}.valid()));
    auto setup=[&](Model& m,bool practice=false) {
        assert(m.configure(20,referenceTypes(),{},{},0,2,headquarters) && configureNativeEconomy(m.economy()));
        Faction side;
        side.id=side.title="Envoys";
        side.abilities={"Heal","Shot"};
        side.book={{"heal",{"Heal",3,AbilityEffect::FriendlyHeal,10,5000,1,1,{{2,1}}}},
                   {"shot",{"Shot",5,AbilityEffect::EnemyDamage,10,5000,5,1,{{2,10}}}}};
        assert(side.assign(m,7) && side.assign(m,0));
        assert(!m.bindTeams(rules,7,7) && !m.bindTeams(rules,7,3));
        assert(m.bindTeams(rules,7,0,practice) && !m.bindTeams(rules,7,0));
        assert(!m.requestTreaty(7,2));
        assert(deployBases(m,7,0,{3,3,5},{3,3,5}));
        m.setPaused(true);
        assert(m.step() && m.outcome().started);
    };
    Model m;
    setup(m);
    verifyOrderReplay(m,[](Model& copy){ assert(copy.requestTreaty(7,2)); });
    assert(!m.requestTreaty(9,2) && !m.requestTreaty(7,-1) && !m.requestTreaty(0,4));
    Command attack{Action::Attack,7,0,4,{},false,0,12};
    assert(m.submit(attack) && m.requestTreaty(7,2) && m.step());
    assert(m.diplomacy().agreement()==0 && m.state().at(4).attackTarget==12);
    assert(m.requestAbility(0,12,"Shot",4) && m.step() && m.casting(12));
    assert(m.requestTreaty(0,1) && m.diplomacy().agreement()==0 && m.step());
    assert(m.diplomacy().agreement()==1 && !m.state().at(4).attackTarget && !m.route(4));
    assert(!m.casting(12) && m.economy().find(0)->available.at(2)==250);
    assert(m.damage(12,40) && m.requestAbility(7,2,"Heal",12) && m.step());
    assert(m.state().at(12).health==110);
    assert(m.requestTreaty(0,2) && m.submit(attack) && m.requestAbility(7,2,"Heal",12));
    assert(m.submit({Action::Destroy,7,0,12}) && m.step());
    assert(m.state().at(12).health==120 && !m.state().at(4).attackTarget && !m.outcome().ended);
    assert(m.requestTreaty(7,0) && m.step() && m.diplomacy().eastOffer==0);
    assert(m.requestTreaty(7,3) && m.step() && !m.outcome().ended);
    assert(m.requestTreaty(0,3) && m.step() && m.outcome().ended);
    assert(m.outcome().winner==7 && m.outcome().coWinner==0 && !m.requestTreaty(0,0));
    Model loss;
    setup(loss,true);
    assert(!loss.requestTreaty(0,3) && loss.requestTreaty(7,3) && loss.damage(1,999) && loss.step());
    assert(loss.outcome().ended && loss.outcome().winner==0 && loss.outcome().coWinner==-1);
    rules={"River","Hill",1,false};
    Model truce;
    setup(truce);
    assert(!truce.requestTreaty(0,3) && truce.diplomacy().between(7,0)==Relation::Neutral);
    Script script;
    std::ifstream input("Scripts/TreatyTrials.rts");
    std::ostringstream source;
    source<<input.rdbuf();
    assert(compileScript(source.str(),script.code).empty());
    assert(!compileScript("RTSTreaty 4",script.code).empty());
    std::puts("RTS diplomacy tests passed");
}

static void statusTests() {
    using namespace rts;
    using Effect=AbilityEffect;
    Model m;
    assert(m.configure(20,referenceTypes()) && configureNativeEconomy(m.economy()));
    StatusEffect poison{"Venom",8,2,2,-5,0,0,true};
    StatusEffect slow{"Chill",4,1,0,0,-50,0,true};
    StatusEffect ward{"Sanctuary",6,1,2,10,0,50,false};
    assert(poison.valid() && slow.valid() && ward.valid());
    auto reject=[&](auto fn){auto invalid=poison;fn(invalid);assert(!invalid.valid());};
    reject([](auto& s){s.duration=0;});
    reject([](auto& s){s.maxStacks=33;});
    reject([](auto& s){s.maxStacks=0;});
    reject([](auto& s){s.interval=s.duration;});
    reject([](auto& s){s.interval=0;});
    reject([](auto& s){s.pulse=5;});
    reject([](auto& s){s.speedPercent=-101;});
    reject([](auto& s){s.protection=50;});
    reject([](auto& s){s.id="bad id";});
    reject([](auto& s){s.schema=2;});
    Faction side;
    side.id=side.title="Alchemists";
    side.abilities={"Dart","Frost","Guard","Clean"};
    side.book={{"dart",{"Dart",5,Effect::ApplyStatus,0,2000,1,1,{{2,1}},0,1,poison}},
               {"frost",{"Frost",5,Effect::ApplyStatus,0,2000,1,1,{},0,1,slow}},
               {"guard",{"Guard",3,Effect::ApplyStatus,0,2000,1,1,{},0,1,ward}},
               {"clean",{"Clean",3,Effect::Cleanse,0,2000,1,1,{{2,1}}}}};
    auto bad=side;
    bad.book.at("guard").status={};
    assert(!bad.assign(m,0));
    bad=side;
    bad.book.at("clean").status=ward;
    assert(!bad.assign(m,0));
    Technology tech{"Drill",{{1,20}},1};
    tech.upgrades={{"Training",5,{{Stat::Speed,0,10}}}};
    side.technologies={"Drill"};
    side.tree.emplace("drill",tech);
    assert(side.assign(m,0) && side.assign(m,1));
    m.setPaused(true);
    for (int player:{0,1}) {
        assert(m.submit({Action::SpawnAt,player,5,0,{{500.*player,0,0},{}}}));
        assert(m.submit({Action::SpawnAt,player,3,0,{{500.*player,100,0},{}}}));
    }
    assert(m.step());
    auto cast=[&](Id caster,const char* ability,Id target) {
        assert(m.requestAbility(m.state().at(caster).owner,caster,ability,target));
    };
    auto step=[&](int count=1){while (count-->0) assert(m.step());};
    const auto& unit=m.state().at(3);
    cast(1,"Dart",1); cast(2,"Guard",3); cast(4,"Clean",3);
    step();
    assert(unit.statuses.empty() && m.economy().find(0)->available.at(2)==250 &&
           m.economy().find(1)->available.at(2)==250);
    cast(1,"Dart",3); step();
    const auto first=m.time();
    m.advance(8);
    assert(m.time()==first && unit.statuses.at(0).expires==first+8);
    cast(1,"Dart",3); step();
    assert(unit.statuses.at(0).stacks==2 && unit.statuses.at(0).nextPulse==first+2);
    cast(1,"Dart",3); step();
    assert(unit.health==140 && unit.statuses.at(0).stacks==2 && unit.statuses.at(0).expires==first+10);
    step(7);
    assert(unit.health==110 && unit.statuses.size()==1);
    step();
    assert(unit.health==110 && unit.statuses.empty());
    cast(1,"Frost",3); step();
    assert(m.requestResearch(1,"Drill"));
    assert(m.submit({Action::Move,1,0,3,{{500,1000,0},{}}}));
    step();
    assert(unit.transform.position.y==12.5);
    SimulationState slowed;
    slowed.model=m;
    auto loaded=roundTrip(slowed);
    assert(loaded.model.step() && loaded.model.step());
    step(2);
    assert(loaded.model.diagnosticHash()==m.diagnosticHash());
    assert(unit.transform.position.y==40 && m.effectiveDefinition(1,5)->speed==550);
    step();
    assert(unit.statuses.empty() && unit.transform.position.y==67.5);
    cast(1,"Dart",3); cast(4,"Guard",3); step();
    assert(unit.statuses.size()==2 && protectionPercent(unit.statuses)==50);
    assert(m.damage(3,20));
    cast(4,"Clean",3); step();
    assert(unit.health==100 && unit.statuses.size()==1 && unit.statuses.front().effect.id=="Sanctuary");
    step(5);
    assert(unit.health==120 && unit.statuses.empty());
    // A lethal pulse removes the record safely even while other targets remain active.
    assert(m.submit({Action::Stop,1,0,3}) && m.damage(3,119));
    cast(1,"Dart",3); cast(3,"Dart",1); step();
    cast(1,"Dart",4); step(2);
    assert(!m.state().count(3) && m.state().at(1).health==145 && m.state().at(4).statuses.size()==1);
    step(10);
    assert(m.state().at(1).health==135 && m.state().at(4).statuses.empty());
    assert(m.startMatch(0));
    cast(2,"Guard",1);
    step();
    assert(m.outcome().started && m.state().at(1).statuses.size()==1);
    assert(m.damage(4,999));
    step();
    assert(m.outcome().ended && m.outcome().winner==0 && m.state().at(1).statuses.empty());
    ClientView view;
    Entity sample=m.state().at(1);
    sample.statuses.push_back({slow,1,100,0});
    assert(view.receive(1,1,sample) && view.visible.at(1).statuses.size()==1);
    sample.statuses.clear();
    assert(view.receive(1,2,sample) && view.visible.at(1).statuses.empty());
    Script script;
    std::ifstream input("Scripts/StatusTrials.rts");
    std::ostringstream source;
    source<<input.rdbuf();
    assert(compileScript(source.str(),script.code).empty());
    std::puts("RTS status effect tests passed");
}

static void abilityTests() {
    using namespace rts;
    using Effect=AbilityEffect;
    Model m;
    assert(m.configure(20,referenceTypes()) && configureNativeEconomy(m.economy()));
    Faction side;
    side.id=side.title="Wardens";
    side.abilities={"Shot","Wind","Mend"};
    side.book={{"shot",{"Shot",5,Effect::EnemyDamage,90,500,3,5,{{1,20},{2,40}}}},
               {"wind",{"Wind",5,Effect::PassiveHeal,15,0,0,10,{},50}},
               {"mend",{"Mend",3,Effect::FriendlyHeal,30,500,1,3,{{2,20}}}}};
    auto reject=[&](auto change){
        auto bad=side;
        change(bad.book);
        assert(!bad.assign(m,0) && !m.economy().find(0));
    };
    Model basic;
    assert(basic.configure(20,referenceTypes(),{}, {},0,0,0,{true,false,true}));
    assert(configureNativeEconomy(basic.economy()) && side.assign(basic,0) && basic.setPaused(true));
    assert(basic.submit({Action::Spawn,0,5,0}) && basic.step());
    assert(!basic.abilities(0) && !basic.requestAbility(0,1,"Shot",1));
    const int hp=basic.state().at(1).health;
    assert(basic.damage(1,hp-1) && basic.step() && basic.state().at(1).health==1);
    reject([](auto& b){b.erase("shot");});
    reject([](auto& b){b.at("wind").threshold=101;});
    reject([](auto& b){b.at("wind").costs={{2,1}};});
    reject([](auto& b){b.at("mend").unit=9;});
    reject([](auto& b){b.at("shot").castTicks=0;});
    reject([](auto& b){b.at("shot").amount=0;});
    reject([](auto& b){b.at("shot").rangeCm=-1;});
    reject([](auto& b){b.at("shot").cooldownTicks=0;});
    reject([](auto& b){b.at("shot").costs={{2,1001}};});
    assert(side.assign(m,0) && side.assign(m,1));
    m.setPaused(true);
    auto spawn=[&](int owner,int key,double x){
        assert(m.submit({Action::SpawnAt,owner,key,0,{{x,0,0},{}}}));
    };
    spawn(0,5,0); spawn(1,5,500); spawn(1,3,450); spawn(0,5,-800); spawn(1,6,100);
    assert(m.step());
    verifyOrderReplay(m,[](Model& copy){ assert(copy.requestAbility(0,1,"Shot",2)); });
    auto wallet=m.economy().find(0);
    auto cast=[&](int player,Id id,const std::string& name,Id target){
        assert(m.requestAbility(player,id,name,target));
    };
    auto receipt=[&](const std::string& text) {
        const auto notices=m.drainNotices();
        assert(std::any_of(notices.begin(),notices.end(),[&](const auto& n){return n.text==text;}));
    };
    assert(!m.requestAbility(2,1,"Shot",2) && !m.requestAbility(0,1,"Shot",0));
    cast(1,1,"Shot",2); cast(0,1,"Shot",4); cast(0,1,"Shot",5); cast(0,1,"Mend",1);
    cast(0,1,"Wind",1); cast(0,4,"Shot",2); cast(1,3,"Mend",2); cast(0,1,"Missing",2);
    assert(m.step() && !m.casting(1) && wallet->available==side.resources);
    auto invalid=m.drainNotices();
    assert(invalid.size()==8 && invalid[0].text=="Ability forbidden #1" &&
        invalid[1].text=="Ability invalid target Shot #1" && invalid[2].text==invalid[1].text &&
        invalid[3].text=="Ability unavailable #1" && invalid[4].text=="Ability passive Wind #1" &&
        invalid[5].text=="Ability out of range Shot #4" && invalid[6].text=="Ability full health Mend #3");
    cast(0,1,"SHOT",2); cast(0,1,"Shot",2);
    assert(m.step() && m.casting(1) && wallet->held.at(1)==20 && wallet->held.at(2)==40);
    receipt("Ability busy Shot #1");
    m.advance(10);
    assert(m.casting(1)->finish==m.time()+2);
    cast(1,1,"",0);
    assert(m.step() && m.casting(1));
    cast(0,1,"",0);
    assert(m.step() && !m.casting(1) && wallet->available==side.resources && !m.cooldown(1,"shot"));
    cast(0,1,"Shot",2);
    assert(m.step() && m.damage(1,1) && m.step() && !m.casting(1));
    cast(0,1,"Shot",2);
    assert(m.step() && m.submit({Action::Move,1,0,2,{{900,0,0},{}}}) && m.step());
    assert(!m.casting(1) && wallet->available==side.resources);
    assert(m.submit({Action::Teleport,1,0,2,{{500,0,0},{}}}) && m.step());
    cast(0,1,"Shot",2); cast(1,2,"Shot",1);
    assert(m.step() && m.step() && m.step());
    // Lower entity ID completes first, interrupting the other cast and triggering its passive.
    assert(m.state().at(2).health==75 && m.state().at(1).health==149);
    assert(m.cooldown(1,"Shot")==5 && m.cooldown(2,"Wind")==10 && !m.cooldown(2,"Shot"));
    assert(wallet->available.at(2)==210 && wallet->held.at(2)==0 && m.economy().find(1)->available==side.resources);
    cast(0,1,"Shot",2);
    assert(m.damage(2,10) && m.step() && m.state().at(2).health==65);
    receipt("Ability cooldown Shot #1");
    cast(1,3,"Mend",2);
    assert(m.step() && m.state().at(2).health==95);
    assert(m.step() && m.step() && m.cooldown(1,"Shot")==1);
    cast(0,1,"Shot",2);
    assert(m.step() && m.casting(1) && m.damage(2,95) && m.step());
    assert(!m.casting(1) && !m.state().count(2) && !m.cooldown(2,"wind") && wallet->available.at(2)==210);
    assert(m.economy().adjust(0,2,-200));
    cast(0,1,"Shot",3);
    assert(m.step() && wallet->available.at(1)==480 && !m.casting(1));
    receipt("Ability unaffordable Shot #1");
    assert(m.economy().credit(0,2,40));
    cast(0,1,"Shot",3);
    assert(m.step() && m.damage(1,999) && m.step() && !m.casting(1) && wallet->available.at(2)==50);
    Model end;
    assert(end.configure(20,referenceTypes(),{},{},160,2,headquarters));
    assert(configureNativeEconomy(end.economy()) && side.assign(end,0) && side.assign(end,1));
    end.setPaused(true);
    assert(end.submit({Action::SpawnAt,0,headquarters,0,{{-900,0,0},{}}}));
    assert(end.submit({Action::SpawnAt,1,headquarters,0,{{900,0,0},{}}}));
    assert(end.submit({Action::SpawnAt,0,5,0}));
    assert(end.submit({Action::SpawnAt,1,5,0,{{400,0,301},{}}}) && end.step());
    assert(end.requestAbility(0,3,"Shot",4) && end.step() && !end.casting(3));
    assert(end.drainNotices().back().text=="Ability out of range Shot #3");
    assert(end.submit({Action::Teleport,1,0,4,{{400,0,300},{}}}));
    assert(end.requestAbility(0,3,"Shot",4) && end.step() && end.casting(3));
    assert(end.submit({Action::Stop,0,0,3}) && end.step() && !end.casting(3));
    assert(end.requestAbility(0,3,"Shot",4) && end.step() && end.casting(3));
    assert(end.damage(2,999) && end.step() && end.outcome().ended && !end.casting(3));
    assert(end.economy().find(0)->available==side.resources && !end.requestAbility(0,3,"Shot",4));
    Script script;
    for (const auto* bad:{"RTSCast Shot 0","RTSCast ../x 2","RTSCast Shot 2 extra","RTSCast Shot"})
        assert(!compileScript(bad,script.code).empty());
    std::ifstream input("Scripts/AbilityTrials.rts");
    std::ostringstream source;
    source<<input.rdbuf();
    assert(compileScript(source.str(),script.code).empty());
    std::puts("RTS ability tests passed");
}

static void upgradeTests() {
    using namespace rts;
    Model m;
    assert(m.configure(20,referenceTypes()) && configureNativeEconomy(m.economy()));
    Upgrade steel{"SteelKit",5,{{Stat::MaxHealth,30},{Stat::Damage,5}}};
    Upgrade drill{"FieldTraining",5,{{Stat::MaxHealth,0,20},{Stat::Damage,0,25},{Stat::Speed,0,10}}};
    Upgrade tools{"Tools",3,{{Stat::BuildRate,1},{Stat::GatherRate,0,100}}};
    auto rejects=[&](Upgrade u){assert(!validUpgrade(u,m.definition(u.unit)));};
    rejects({"NoTarget",999,{{Stat::Damage,1}}});
    rejects({"Stationary",4,{{Stat::MaxHealth,1}}});
    rejects({"Invalid",3,{{Stat::Damage,1}}});
    rejects({"Duplicate",5,{{Stat::Speed,1},{Stat::Speed,2}}});
    rejects({"Empty",5,{}});
    rejects({"Zero",5,{{Stat::Damage,0}}});
    rejects({"Bad",5,{{Stat::Count,5}}});
    rejects({"Bad",5,{{Stat::Damage,0,1001}}});
    rejects({"Bad",5,{{Stat::Speed,0,-101}}});
    assert((StatTotals{-500,0}.value(150)==1 && StatTotals{1000000,1000}.value(150)==1000000));
    TechnologyCatalog catalog;
    Technology a{"Tempering",{{1,50}},2}, b{"Drill",{{1,100}},1};
    a.upgrades={steel,tools};
    b.upgrades={drill};
    assert(catalog.add(m.economy(),a).empty() && catalog.add(m.economy(),b).empty());
    Faction faction;
    faction.id=faction.title="Vanguard";
    faction.technologies={"Tempering","Drill"};
    assert(faction.resolve(catalog).empty());
    auto bad=faction;
    bad.tree.at("drill").upgrades.push_back(steel);
    assert(!bad.assign(m,0));
    bad=faction;
    bad.tree.at("drill").upgrades[0].unit=1;
    assert(!bad.assign(m,0));
    assert(faction.assign(m,0) && faction.assign(m,1));
    m.setPaused(true);
    assert(m.submit({Action::SpawnAt,0,5,0,{{0,0,0},{}}}));
    assert(m.submit({Action::SpawnAt,1,5,0,{{400,0,0},{}}}));
    assert(m.step() && m.damage(1,20) && m.step());
    assert(!m.requestUpgrade(2,"SteelKit",true) && !m.requestUpgrade(0,"bad id",true));
    verifyOrderReplay(m,[](Model& copy) {
        assert(copy.requestUpgrade(0,"SteelKit",true) && copy.requestResearch(0,"Tempering"));
    });
    assert(m.requestUpgrade(0,"SteelKit",true) && m.requestResearch(0,"Tempering") && m.step());
    assert(!m.upgradeActive(0,"SteelKit") && m.state().at(1).maxHealth==150);
    assert(m.requestResearch(0,"",true) && m.step() && !m.upgradeActive(0,"SteelKit"));
    assert(m.requestResearch(0,"Tempering") && m.step());
    m.drain();
    assert(m.step());
    int changes=0;
    presentChanges(m,m.drain(),[&](Id id,const Entity* e){
        assert(id==1 && e && e->health==130 && e->maxHealth==180);
        ++changes;
    });
    assert(changes==1 && m.state().at(2).maxHealth==150 && m.definition(5)->attributes.maxHealth==150);
    assert(m.effectiveDefinition(0,3)->attributes.buildRate==3 && m.effectiveDefinition(0,3)->attributes.gatherRate==10);
    assert(m.requestResearch(0,"Drill") && m.step());
    assert(m.requestUpgrade(0,"STEELKIT",true) && m.step());
    assert(m.state().at(1).maxHealth==216 && m.state().at(1).health==130);
    assert(m.submit({Action::Attack,0,0,1,{},false,0,2}) && m.step());
    assert(m.state().at(2).health==125);
    assert(m.submit({Action::Move,0,0,1,{{0,500,0},{}}}) && m.step());
    assert(m.state().at(1).transform.position.y==27.5);
    assert(m.submit({Action::SpawnAt,0,5,0,{{-500,0,0},{}}}) && m.step());
    assert(m.state().at(3).health==216);
    // Reverse research order on the other seat. Both sets converge.
    assert(m.requestResearch(1,"Drill") && m.step() && m.requestResearch(1,"Tempering") && m.step() && m.step());
    assert(m.state().at(2).maxHealth==216 && m.effectiveDefinition(1,5)->attributes.damage==25);
    assert(m.requestUpgrade(0,"steelkit",false) && m.step());
    assert(m.state().at(3).health==180 && m.effectiveDefinition(0,5)->attributes.damage==18);
    assert(m.requestUpgrade(0,"FieldTraining",false) && m.step());
    assert(m.state().at(3).maxHealth==150 && m.effectiveDefinition(0,5)->speed==500);
    assert(m.requestUpgrade(0,"FieldTraining",true) && m.requestUpgrade(0,"SteelKit",true) && m.step());
    assert(m.state().at(3).health==150 && m.state().at(3).maxHealth==216);
    assert(m.economy().find(0)->available.at(1)==350);

    // A newly spawned worker uses both rates. Removing Tools mid-job
    // changes the next increment without resetting accumulated work.
    assert(m.submit({Action::SpawnAt,0,3,0,{{1800,0,0},{}}}));
    assert(m.submit({Action::SpawnAt,0,6,0,{{1900,0,0},{}}}) && m.step());
    assert(m.submit({Action::Gather,0,0,4,{},false,0,5}));
    for (int i=0;i<20 && !m.state().at(4).harvest.cargo;++i) assert(m.step());
    assert(m.state().at(4).harvest.cargo==10);
    assert(m.submit({Action::Stop,0,0,4}) && m.step());
    assert(m.submit({Action::Build,0,11,4,{{2400,0,0},{}}}) && m.step());
    for (int i=0;i<60 && !m.state().at(6).site.done;++i) assert(m.step());
    assert(m.state().at(6).site.done==3);
    assert(m.requestUpgrade(0,"Tools",false) && m.step());
    assert(m.state().at(6).site.done==5);
    Script script;
    assert(!compileScript("RTSEnableUpgrade bad/id",script.code).empty());
    std::ifstream input("Scripts/FieldTrials.rts");
    std::ostringstream source;
    source<<input.rdbuf();
    assert(compileScript(source.str(),script.code).empty());
    std::puts("RTS upgrade tests passed");
}

static void researchTests() {
    using namespace rts;
    Model m;
    assert(m.configure(20,referenceTypes(),{},{},160,2,headquarters));
    assert(configureNativeEconomy(m.economy()));
    TechnologyCatalog catalog;
    auto add=[&](Technology t){return catalog.add(m.economy(),t).empty();};
    assert(!add({"Bad ID",{{1,1}},1}) && !add({"Free",{},1}) && !add({"Instant",{{1,1}},0}));
    assert(!add({"Bad",{{1,2001}},1}) && !add({"Bad",{{2,-1}},1}) && !add({"Bad",{{3,1}},1}));
    assert(!add({"Bad",{{1,1}},1,{"A","a"}}) && !add({"Bad",{{1,1}},1,{},{5,5}}));
    assert(add({"Armaments",{{1,100},{2,50}},3,{"metallurgy"},{5}}));
    assert(!catalog.validate().empty());
    assert(add({"Metallurgy",{{1,50},{2,25}},2}) && catalog.validate().empty());
    assert(!add({"METALLURGY",{{1,1}},1}));
    auto cycle=catalog;
    cycle.entries.at("metallurgy").prerequisites={"Armaments"};
    assert(!cycle.validate().empty());
    Faction academy;
    academy.id=academy.title="Academy";
    academy.technologies={"Armaments"};
    assert(academy.resolve(catalog).empty() && !academy.assign(m,1));
    academy.technologies={"Missing"};
    assert(!academy.resolve(catalog).empty());
    academy.technologies={"Armaments","METALLURGY"};
    assert(academy.resolve(catalog).empty());
    auto invalid=academy;
    invalid.starters={3,5};
    assert(!invalid.assign(m,1));
    invalid=academy;
    invalid.products.clear();
    assert(!invalid.assign(m,1));
    invalid=academy;
    invalid.tree.at("metallurgy").unlocks={5};
    assert(!invalid.assign(m,1));
    assert(academy.assign(m,0));
    academy.resources[2]=24;
    assert(academy.assign(m,1) && deployBases(m,0,1,academy.starters,academy.starters));
    m.setPaused(true);
    assert(m.step() && !m.requestResearch(2,"Metallurgy") && !m.requestResearch(0,".."));
    assert(m.requestResearch(0,"Unknown") && m.requestResearch(0,"Armaments"));
    assert(m.requestResearch(1,"Metallurgy"));
    assert(m.submit({Action::SpawnAt,0,4,0,{{-800,-1150,0},{}}}));
    assert(m.submit({Action::SpawnAt,0,5,0}));
    assert(m.step() && m.state().size()==17);
    auto notices=m.drainNotices();
    assert(notices.size()==3 && notices[0].text=="Research unknown Unknown" &&
        notices[1].text=="Research prerequisites missing Armaments" && notices[2].text=="Research unaffordable Metallurgy");
    auto wallet=m.economy().find(0);
    assert(m.economy().find(1)->available==academy.resources && wallet->available.at(1)==500);
    assert(m.requestResearch(0,"metallurgy") && m.requestResearch(0,"Metallurgy"));
    assert(m.submit({Action::Produce,0,0,17}) && m.step());
    assert(m.state().at(17).production.orders.empty() && wallet->held.at(1)==50 && wallet->held.at(2)==25);
    assert(m.drainNotices().back().text=="Research busy Metallurgy");
    m.advance(10);
    assert(m.research(0)->progress==1 && m.requestResearch(0,"",true) && m.step());
    assert(wallet->available.at(1)==500 && wallet->held.at(2)==0 && m.research(0)->completed.empty());
    assert(m.requestResearch(0,"Metallurgy") && m.step() && m.step());
    assert(m.requestResearch(0,"Metallurgy") && m.requestResearch(0,"Armaments") && m.step() && m.step());
    assert(wallet->available.at(1)==350 && wallet->held.at(1)==100 && m.research(0)->locked(5));
    assert(m.submit({Action::Produce,0,0,17}) && m.step() && m.state().at(17).production.orders.empty());
    assert(!m.research(0)->locked(5) && m.research(1)->locked(5) && wallet->held.at(1)==0);
    assert(m.submit({Action::Produce,0,0,17}) && m.step() && m.state().at(17).production.orders.size()==1);
    for (int i=0;i<40;++i) assert(m.step());
    assert(m.state().at(18).key==5 && wallet->available.at(1)==50 && wallet->held.at(1)==0);
    assert(m.economy().credit(1,2,1) && m.requestResearch(1,"Metallurgy"));
    assert(m.damage(9,1000000) && m.step() && m.outcome().ended);
    assert(!m.requestResearch(1,"Armaments") && m.economy().find(1)->held.at(1)==0 &&
        m.economy().find(1)->available.at(2)==25 && m.research(1)->active.empty());
    Script script;
    assert(!compileScript("RTSResearch ../x",script.code).empty());
    assert(!compileScript("RTSResearch X Y",script.code).empty());
    std::ifstream input("Scripts/ArmsRace.rts");
    std::ostringstream source;
    source<<input.rdbuf();
    assert(compileScript(source.str(),script.code).empty());
    std::puts("RTS research tests passed");
}

static void factionTests() {
    using namespace rts;
    Model m;
    assert(m.configure(20,referenceTypes(),{},{},160,2,headquarters));
    assert(configureNativeEconomy(m.economy()));
    Faction west;
    west.id="Fey";
    west.title="Fey";
    west.starters={3,3,1};
    west.builds={4};
    west.buildings={4,8,12};
    west.resources={{1,650},{2,350}};
    Faction east;
    east.id="Infernal";
    east.title="Infernal";
    east.units={3,5};
    east.starters={3,5};
    east.resources={{1,700},{2,250}};
    FactionCatalog catalog;
    assert(catalog.add(m,west).empty() && catalog.add(m,east).empty());
    assert(catalog.find("FeY")->title=="Fey" && !catalog.find("Unknown"));
    auto bad=west;
    bad.id="fey";
    assert(!catalog.add(m,bad).empty() && catalog.entries.size()==2);
    auto rejects=[&](auto change) {
        auto copy=west;
        change(copy);
        assert(!copy.validate(m).empty() && !copy.assign(m,3) && !m.economy().find(3));
    };
    rejects([](auto& f){f.id="../Bad";});
    rejects([](auto& f){f.schema=2;});
    rejects([](auto& f){f.title=" ";});
    rejects([](auto& f){f.units.push_back(99);});
    rejects([](auto& f){f.units.push_back(3);});
    rejects([](auto& f){f.buildings={4,8};});
    rejects([](auto& f){f.buildings.push_back(6);});
    rejects([](auto& f){f.starters={5};});
    rejects([](auto& f){f.starters={3,3,3,3};});
    rejects([](auto& f){f.resources[1]=2001;});
    rejects([](auto& f){f.resources[2]=-1;});
    rejects([](auto& f){f.builds={11};});
    rejects([](auto& f){f.products={3};});
    rejects([](auto& f){f.abilities={"Dash","dash"};});
    rejects([](auto& f){f.technologies={"Bad ID"};});
    // Disable training independently of catalog membership.
    west.products.clear();
    assert(west.assign(m,10) && east.assign(m,20) && !east.assign(m,10));
    assert(deployBases(m,10,20,west.starters,east.starters));
    m.setPaused(true);
    assert(m.step() && m.state().size()==15 && m.state().at(4).key==1 && m.state().at(11).key==5);
    assert(!west.assign(m,30) && !m.economy().find(30));
    assert(m.preview(10,2,11,{-600,-1150,0})==Result::Restricted);
    assert(m.preview(20,2,11,{-600,-1150,0})==Result::Forbidden);
    assert(m.preview(20,10,11,{-600,1150,0})==Result::Started);
    m.drain();
    assert(m.submit({Action::Build,10,11,2,{{-600,-1150,0},{}}}));
    assert(m.submit({Action::SpawnAt,20,1,0}));
    assert(m.submit({Action::SpawnAt,10,4,0,{{-800,-1150,0},{}}}));
    assert(m.submit({Action::SpawnAt,20,4,0,{{-800,1150,0},{}}}));
    assert(m.step());
    auto events=m.drain();
    assert(std::count_if(events.begin(),events.end(),[](const Event& e){return e.result==Result::Restricted;})==2);
    assert(m.state().size()==17 && m.submit({Action::Produce,10,0,16}) && m.submit({Action::Produce,20,0,17}));
    assert(m.step());
    events=m.drain();
    assert(std::any_of(events.begin(),events.end(),[](const Event& e){return e.id==16 && e.result==Result::Restricted;}));
    assert(m.state().at(16).production.orders.empty() && m.state().at(17).production.orders.size()==1);
    assert(m.economy().find(10)->available==west.resources && m.economy().find(10)->held.at(1)==0);
    assert(m.economy().find(20)->available.at(1)==400 && m.economy().find(20)->held.at(1)==300);
}

static void referenceTests() {
    using namespace rts;
    for (auto size:{std::pair<int,int>{800,600},{1280,720},{2560,1080},{3840,2160}}) {
        CommandLayout ui(size.first,size.second);
        assert(ui.hit(size.first/2,ui.top+1)==0 && ui.hit(size.first/2,size.second/2)==-1);
        for (int i=0;i<5;++i) {
            assert(ui.hit(ui.left+(620+132*i)*ui.scale,ui.bottom+48*ui.scale)==i+1);
            assert(ui.hit(ui.left+(682+132*i)*ui.scale,ui.bottom+48*ui.scale)==0);
        }
    }
    Model m;
    assert(m.configure(20,referenceTypes(),{},{{255,-2685,545,-2395},{255,2395,545,2685}},160,2,headquarters));
    m.setPaused(true);
    auto& bank=m.economy();
    assert(bank.configure({{1,500,2000},{2,250,1000}},{{4,{{1,600},{2,200}}},{5,{{1,300},{2,100}}}}));
    bank.open(1);
    bank.open(2);
    assert(!deployBases(m,1,1) && deployBases(m,1,2) && !deployBases(m,1,2));
    auto advance=[&](int ticks) {
        while (ticks-- && !m.outcome().ended) assert(m.step());
    };
    advance(1);
    assert(m.state().size()==16 && m.canPlay(1) && m.canPlay(2));
    for (Id i=1;i<=8;++i) {
        const auto& a=m.state().at(i);
        const auto& b=m.state().at(i+8);
        assert(a.key==b.key && a.owner==1 && b.owner==2 && a.transform.position.y==-b.transform.position.y);
    }
    for (Id i=2;i<=4;++i) assert(m.submit({Action::Gather,1,0,i,{},false,0,i+4}));
    advance(500);
    auto funds=bank.find(1);
    assert(funds->available.at(1)==1300 && funds->available.at(2)==450);
    assert(m.preview(1,2,4,{400,-2540,0})==Result::Occupied);
    assert(m.submit({Action::Build,1,4,2,{{-600,-1150,0},{}}}));
    advance(180);
    assert(m.state().at(17).site.complete());
    assert(m.submit({Action::Move,1,0,2,{{-1250,-1150,0},{}}}));
    advance(1);
    assert(m.route(2) && m.route(2)->size()>1);
    advance(119);
    assert(!m.route(2) && m.state().at(2).transform.position.x==-1250);
    for (int i=0;i<2;++i) assert(m.submit({Action::Produce,1,0,17}));
    advance(1);
    assert(m.state().at(17).production.orders.size()==2 && funds->available.at(1)==100);
    assert(m.submit({Action::CancelProduction,1,0,17,{},false,0,2}));
    advance(71);
    assert(m.state().at(18).key==5 && funds->available.at(1)==400 && funds->available.at(2)==150);
    assert(m.submit({Action::Attack,1,0,18,{},false,0,9}));
    advance(400);
    assert(m.outcome().winner==1 && m.outcome().ended && !m.state().count(9));
    assert(bank.find(2)->available.at(1)==500);
    std::puts("RTS reference match tests passed");
}

static void missionTests() {
    using namespace rts;
    Model model;
    assert(model.configure(20,prototypeTypes()));
    model.setPaused(true);
    assert(model.step());
    MissionDefinition good{"Patrol","Border Patrol","Two scouts","/Engine/Maps/Entry",1,
        {{"West","WestScout",1,{0,-600,0}},{"East","EastScout",1,{0,600,0}}}};
    MissionRuntime runtime;
    auto reject=[&](auto change) {
        auto bad=good;
        change(bad);
        assert(!runtime.initialize(bad,model,good.map).empty());
        assert(!runtime.active() && !model.queued());
    };
    reject([](auto& d){d.id.clear();});
    reject([](auto& d){d.id="../Map";});
    reject([](auto& d){d.title="  ";});
    reject([](auto& d){d.map="/Game/Other";});
    reject([](auto& d){d.schema=99;});
    reject([](auto& d){d.slots.clear();});
    reject([](auto& d){d.slots.resize(9);});
    reject([](auto& d){d.slots[1].starter="WESTSCOUT";});
    reject([](auto& d){d.slots[0].starter="East";});
    reject([](auto& d){d.slots[1].id="west";});
    reject([](auto& d){d.slots[0].type=999;});
    reject([](auto& d){d.slots[0].type=6;});
    reject([](auto& d){d.slots[0].position.x=1e12;});
    reject([](auto& d){d.slots[0].position.z=std::numeric_limits<double>::quiet_NaN();});
    assert(!runtime.admit(1,model));
    assert(runtime.initialize(good,model,good.map).empty());
    good.slots.clear();
    assert(!runtime.initialize(good,model,good.map).empty());
    assert(runtime.elapsed(model.time())==0 && !runtime.admit(-1,model));
    assert(runtime.admit(41,model)->id=="West" && !runtime.admit(41,model));
    assert(runtime.admit(42,model)->id=="East" && !runtime.admit(43,model));
    assert(runtime.occupied()==2 && model.queued()==2);
    model.advance(5);
    assert(!runtime.elapsed(model.time()));
    assert(model.step() && runtime.elapsed(model.time())==1);
    assert(model.state().at(1).owner==41 && model.state().at(2).owner==42);
    assert(model.state().at(2).transform.position.y==600);
    std::puts("RTS mission foundation tests passed");
}

static void rosterTests() {
    using namespace rts;
    Model m;
    assert(m.configure(20,referenceTypes(),{},{{-3000,-3000,-2800,-2800}},160));
    assert(m.economy().configure({{1,500,2000},{2,250,1000}},{{5,{{1,300},{2,100}}}}));
    MissionDefinition d{"Front","Front","","/Map",2,{
        {"North","Home",12,{0,1500,0},false,{0,1100,0},{{1,0}},
            {{"Builder",3,{0,800,0}},{"Ore",6,{500,800,0},77}}},
        {"South","Enemy",12,{0,-1500,0},false,{0,-1100,0},{{1,800},{2,400}},
            {{"Works",4,{0,-800,0}}}}},true};
    MissionRuntime runtime;
    auto reject=[&](auto mutate) {
        auto bad=d;
        mutate(bad);
        assert(!runtime.initialize(bad,m,d.map).empty());
        assert(!runtime.active() && m.canPlay(10) && !m.economy().find(10) && m.state().empty());
    };
    reject([](auto& x){x.slots[0].camera.z=1e12;});
    reject([](auto& x){x.slots[1].resources[1]=2001;});
    reject([](auto& x){x.slots[0].resources[1]=-1;});
    reject([](auto& x){x.slots[0].resources[9]=0;});
    reject([](auto& x){x.slots[0].additions[0].stock=9;});
    reject([](auto& x){x.slots[0].additions[1].type=999;});
    reject([](auto& x){x.slots[0].additions[1].id="wORks";});
    reject([](auto& x){x.slots[1].additions[0].position={-2900,-2900,0};});
    reject([](auto& x){x.slots[1].additions[0].position={0,900,0};});
    reject([](auto& x){x.slots[1].type=1;});
    reject([](auto& x){for (auto& slot:x.slots) slot.passive=true;});
    assert(runtime.initialize(d,m,d.map).empty());
    assert(runtime.admit(10,m) && !runtime.admit(10,m) && runtime.waiting());
    assert(m.phase()==Phase::WaitingForPlayers && !m.beginCapture());
    SimulationState lobby;
    lobby.model=m;
    lobby.mission=runtime;
    auto joined=roundTrip(lobby);
    assert(joined.mission.waiting() && joined.mission.admit(20,joined.model));
    assert(joined.model.state().size()==5 && !joined.mission.waiting());
    m.advance(5);
    m.setPaused(true);
    assert(!m.step() && !m.time() && !m.startMatch(0) && !m.submit({Action::Spawn,10,1,0}));
    assert(!m.economy().find(10) && m.state().empty());
    assert(runtime.admit(20,m) && !runtime.waiting() && !runtime.admit(30,m));
    assert(m.time()==1 && m.isPaused() && m.outcome().started==1 && m.state().size()==5);
    assert(m.economy().find(10)->available.at(1)==0 && m.economy().find(10)->available.at(2)==250);
    assert(m.economy().find(20)->available.at(1)==800 && !m.economy().find(30));
    assert(runtime.resolve("ORE")==3 && m.state().at(3).harvest.remaining==77 && !runtime.resolve("unknown"));
    assert(m.state().at(5).owner==20 && m.state().at(5).site.complete() && m.barriers().size()==4);
    assert(validateMission(d,m,d.map).empty());
    assert(m.submit({Action::Produce,20,0,5}) && m.step());
    assert(m.state().at(5).production.orders.size()==1);
    assert(m.damage(5,600) && m.step() && !m.state().count(5) && m.barriers().size()==3);
    assert(runtime.resolve("Works")==5 && m.economy().find(20)->available.at(1)==800);

    Model single;
    assert(single.configure(20,referenceTypes(),{},{},160));
    assert(single.economy().configure({{1,500,2000},{2,250,1000}},{}));
    MissionRuntime practice;
    d.slots[0].passive=true;
    assert(practice.initialize(d,single,d.map).empty());
    assert(practice.admit(42,single)->id=="South" && practice.owner(1)==42);
    assert(single.state().at(1).owner==practice.owner(0) && practice.owner(0)!=42);
    assert(single.state().at(4).owner==42 && !practice.admit(99,single));
    std::puts("RTS mission roster tests passed");
}

static void missionViewTests() {
    using namespace rts;
    Model model;
    assert(model.configure(20,prototypeTypes(),{},{},160));
    assert(model.economy().configure({{1,500,2000},{2,250,1000}},{}));
    model.setPaused(true);
    MissionDefinition d{"View","View","","/Engine/Maps/Entry",2,
        {{"West","W",1,{}},{"East","E",1,{600,0,0}}}};
    d.objectives={{"Shared","Supply","West",ObjectiveKind::Deliver,1,1,1},
        {"Orders","Orders","East",ObjectiveKind::Deliver,1,1,0,false,{},Audience::Owner,true,{400,0,0}},
        {"Secret","Hidden","West",ObjectiveKind::Deliver,1,1,0,false,{},Audience::Server},
        {"Later","Next","West",ObjectiveKind::Deliver,1,1,0,false,{"Shared"}}};
    d.objectives[0].marked=d.objectives[3].marked=true;
    d.variables={{{"Balance"},ValueKind::Integer,"10"},{{"WestOnly",Audience::Owner,"West"},ValueKind::Integer,"2"},
        {{"SecretValue",Audience::Server},ValueKind::Integer,"1"}};
    d.timers={{{"EastOnly",Audience::Owner,"East"},20,false,true}};
    d.triggers={{"Grant",TriggerEvent::Start,"",true,0,{},{{TriggerOp::Add,"Balance","5"}}}};
    auto bad=d;
    bad.objectives[0].marker.z=100001;
    assert(!validateMission(bad,model,d.map).empty());
    bad=d;
    bad.objectives[1].visibility=static_cast<Audience>(42);
    assert(!validateMission(bad,model,d.map).empty());
    MissionRuntime runtime;
    assert(runtime.initialize(d,model,d.map).empty() && runtime.admit(17,model));
    auto view=[&](int player){
        std::string s;
        runtime.visitView(player,[&](const auto& goal,const auto&,bool marked){
            s+=goal.id+(marked?"* ":" ");
        },[&](const StateField& field,const MissionValue* value,const Countdown* clock){
            s+=field.id+"="+(clock?std::to_string(clock->remaining):valueText(*value))+" ";
        });
        return s;
    };
    assert(view(17).empty() && runtime.admit(29,model));
    auto update=[&](){
        runtime.advanceObjectives(model);
        runtime.advanceTriggers(model,runtime.state().advance(model.time()));
    };
    update();
    assert(view(17)=="Shared* Later Balance=15 WestOnly=2 ");
    assert(view(29)=="Shared* Orders* Later EastOnly=19 Balance=15 ");
    assert(view(-1)=="Shared* Later Balance=15 ");
    assert(model.step());
    update();
    assert(view(99)=="Shared Later Balance=15 " && view(99)==view(-1));
    assert(view(29)=="Shared Orders* Later EastOnly=18 Balance=15 ");
    assert(runtime.triggers().at(0).fired==1 && model.time()==2);
}

static void missionOutcomeTests() {
    using namespace rts;
    using W=OutcomeWhen;
    using R=MissionResult;
    Model base;
    assert(base.configure(20,prototypeTypes(),{},{},160));
    assert(base.economy().configure({{1,500,2000},{2,250,1000}},{}));
    base.setPaused(true);
    MissionDefinition d{"Race","Race","","/Engine/Maps/Entry",2,{{"West","Scout",1,{}}}};
    d.variables={{{"Safe"},ValueKind::Boolean,"false"}};
    d.timers={{{"Deadline"},2,false,true}};
    d.triggers={{"Rescue",TriggerEvent::Expired,"Deadline",true,0,{},{{TriggerOp::Set,"Safe","true"}}},
                {"Later",TriggerEvent::Start,"",true,5,{},{{TriggerOp::Set,"Safe","false"}}}};
    d.outcomes={{"Timeout",0,W::TimerExpired,R::Defeat,"deadline"},
                {"Saved",10,W::VariableEquals,R::Victory,"Safe","true","west"}};
    auto reject=[&](auto edit){
        auto bad=d;
        edit(bad);
        assert(!validateMission(bad,base,d.map).empty());
    };
    reject([](auto& b){b.outcomes[0].source="Missing";});
    reject([](auto& b){b.outcomes[1].value="maybe";});
    reject([](auto& b){b.outcomes[1].id="timeout";});
    reject([](auto& b){b.outcomes[1].winner="Scout";});
    reject([](auto& b){b.outcomes[0].winner="West";});
    reject([](auto& b){b.outcomes[0].when=W::EntityLost;});
    reject([](auto& b){b.outcomes[0]={"Empty",0,W::AllRequiredCompleted,R::Draw};});
    for (int variant=0;variant<3;++variant) {
        Model model=base;
        auto data=d;
        if (variant) data.outcomes[1].priority=0;
        if (variant==2) data.outcomes[0].result=R::Draw;
        MissionRuntime runtime;
        assert(runtime.initialize(data,model,d.map).empty());
        assert(!runtime.resolveMissionOutcome(model,{}) && runtime.admit(19,model));
        auto update=[&](){
            const auto events=runtime.state().advance(model.time());
            runtime.advanceTriggers(model,events);
            return runtime.resolveMissionOutcome(model,events);
        };
        const auto& result=model.outcome();
        assert(!update() && result.started==1 && !model.startMatch(0));
        SimulationState checkpoint;
        checkpoint.model=model;
        checkpoint.mission=runtime;
        CommandHistory history;
        assert(history.begin(checkpoint,"Mission"));
        auto loaded=roundTrip(checkpoint);
        history.beforeTick(loaded.model);
        assert(loaded.mission.triggers().at(1).pending==1 && loaded.model.step());
        auto expired=loaded.mission.state().advance(loaded.model.time());
        loaded.mission.advanceTriggers(loaded.model,expired);
        assert(loaded.mission.resolveMissionOutcome(loaded.model,expired));
        history.afterTick(loaded.model,loaded.mission);
        SimulationArchive::Bytes log;
        assert(history.exportBytes(log));
        assert(CommandHistory::verifyBytes(log,"Mission",SimulationArchive::content(checkpoint)).verified());
        assert(runtime.triggers().at(1).pending==1 && model.step() && update());
        assert(loaded.model.diagnosticHash()==model.diagnosticHash());
        assert(result.ended==2 && result.rule==(variant?"Timeout":"Saved"));
        assert(result.winner==(variant?-1:19) && result.defeated.count(19)==(variant==1));
        assert(!runtime.triggers().at(1).pending && !runtime.state().set("Safe","false"));
        assert(!runtime.state().control("Deadline",TimerAction::Start,2));
        assert(!model.submit({Action::Destroy,19,0,1}) && !model.step() && !update());
        model.setPaused(false);
        model.advance(1);
        assert(model.time()==2 && model.state().size()==1);
    }
    d.triggers.clear();
    d.timers.clear();
    d.outcomes={{"Loss",1,W::EntityLost,R::Victory,"scout","","East"}};
    d.slots.push_back({"East","Other",1,{600,0,0}});
    MissionRuntime returning;
    Model fresh=base;
    assert(returning.initialize(d,fresh,d.map).empty());
    assert(!returning.admit(7,fresh,"Unknown") && returning.admit(7,fresh,"east"));
    assert(!returning.admit(8,fresh,"East") && !returning.admit(7,fresh,"West"));
    assert(returning.waiting() && fresh.state().empty() && returning.admit(8,fresh,"West"));
    assert(returning.owner(0)==8 && returning.owner(1)==7 && fresh.state().size()==2);
    assert(!returning.admit(9,fresh,"West") && fresh.state().size()==2);
    MissionRuntime duel;
    Model model=base;
    assert(duel.initialize(d,model,d.map).empty() && duel.admit(90,model) && duel.waiting());
    assert(duel.admit(20,model) && model.submit({Action::Destroy,90,0,1}) && model.step());
    assert(!model.outcome().ended && duel.resolveMissionOutcome(model,{}));
    assert(model.outcome().winner==20 && model.outcome().defeated.count(90));
    d.objectives={{"Goal","Supply","West",ObjectiveKind::Deliver,1,1,1}};
    d.outcomes={{"Failed",0,W::AnyRequiredFailed,R::Defeat}};
    MissionRuntime goals;
    assert(goals.initialize(d,base,d.map).empty() && goals.admit(4,base) && goals.admit(7,base));
    goals.advanceObjectives(base);
    if (goals.objective(0).phase!=ObjectivePhase::Failed) {
        assert(base.step());
        goals.advanceObjectives(base);
    }
    assert(goals.resolveMissionOutcome(base,{}) && base.outcome().defeated.size()==2);
}

static void missionAttackTests() {
    using namespace rts;
    Model model;
    assert(model.configure(20,prototypeTypes(),{},{},160));
    assert(model.economy().configure({{1,500,2000},{2,250,1000}},{}));
    model.setPaused(true);
    MissionDefinition d{"Raid","Raid","","/Engine/Maps/Entry",2,
        {{"West","Post",4,{}},{"East","Raider",5,{600,0,0},true}}};
    d.slots[0].additions.push_back({"Worker",3,{0,500,0}});
    d.outcomes={{"Lost",0,OutcomeWhen::EntityLost,MissionResult::Defeat,"Post"}};
    d.triggers={{"Raid",TriggerEvent::Start,"",true,0,{},{{TriggerOp::Attack,"raider","POST"}}}};
    Model peaceful;
    assert(peaceful.configure(20,prototypeTypes(),{},{},160,0,0,{false,false,false}));
    assert(peaceful.economy().configure({{1,500,2000},{2,250,1000}},{}));
    assert(!validateMission(d,peaceful,d.map).empty());
    d.triggers.clear();
    assert(validateMission(d,peaceful,d.map).empty());
    d.triggers={{"Raid",TriggerEvent::Start,"",true,0,{},{{TriggerOp::Attack,"raider","POST"}}}};
    for (auto action:std::vector<TriggerAction>{{TriggerOp::Attack,"Raider","Raider"},
             {TriggerOp::Attack,"Post","Raider"},{TriggerOp::Attack,"Unknown","Post"},
             {TriggerOp::Attack,"Raider","Unknown"}}) {
        auto bad=d;
        bad.triggers[0].actions[0]=action;
        assert(!validateMission(bad,model,d.map).empty());
    }
    MissionRuntime runtime;
    assert(runtime.initialize(d,model,d.map).empty() && runtime.admit(42,model));
    assert(!model.submit({Action::Attack,runtime.owner(1),0,3,{},false,0,1}));
    assert(runtime.advanceTriggers(model,{}) && model.state().at(3).attackTarget==1);
    assert(model.step() && model.state().at(1).health==585);
    assert(model.submit({Action::Destroy,42,0,2}) && model.step());
    MissionActions actions;
    assert(actions.configure(d.slots,{},model).empty());
    auto error=actions.execute({{TriggerOp::AdjustResource,"West","10",{},1},
        {TriggerOp::Attack,"Raider","Worker"}},model,{42,runtime.owner(1)},runtime.namedEntities());
    assert(error=="action-2-missing-combatant" && model.economy().find(42)->available.at(1)==500);
}

static void missionActionTests() {
    using namespace rts;
    using A=TriggerOp;
    using E=TriggerEvent;
    Model model;
    assert(model.configure(20,prototypeTypes(),{},{},160));
    assert(model.economy().configure({{1,500,2000},{2,250,1000}},{{5,{{1,300}}}}));
    MissionDefinition d{"Escort","Escort","","/Engine/Maps/Entry",2,{{"West","Scout",1,{}}}};
    d.slots[0].additions.push_back({"Blocker",1,{-600,700,0}});
    d.groups={{"Patrol","West",{{5,{-600,400,0}},{5,{-600,700,0}}}}};
    d.regions={{"Gate",{{200,-100,-100},{400,100,100}}},
               {"Landing",{{-700,300,-100},{-500,800,100}},"west",5}};
    d.variables={{{"Sent"},ValueKind::Boolean,"false"}};
    d.triggers={
        {"Send",E::Enter,"Gate",false,0,{},{{A::Notify,"West","Go"},{A::Set,"Sent","true"},
            {A::AdjustResource,"west","100",{},1},{A::SpawnGroup,"patrol",""},
            {A::Move,"Patrol","",{0,400,0}},{A::QueueMove,"Patrol","",{400,400,0}}}},
        {"Fee",E::Enter,"Landing",true,0,{},{{A::AdjustResource,"West","-10",{},1}}}};
    MissionRuntime runtime;
    auto reject=[&](auto edit){
        auto bad=d;
        edit(bad);
        assert(!runtime.initialize(bad,model,d.map).empty() && !runtime.active());
    };
    reject([](auto& b){b.regions[0].markerVariable="Unknown";});
    reject([](auto& b){b.regions[0].markerVariable="Sent";});
    reject([](auto& b){b.groups[0].slot="Missing";});
    reject([](auto& b){b.groups[0].id="scout";});
    reject([](auto& b){b.groups[0].members[0].type=4;});
    reject([](auto& b){b.groups[0].members[0].position.z=100001;});
    reject([](auto& b){b.groups[0].members.resize(17);});
    reject([](auto& b){b.triggers[0].actions[0].value="";});
    reject([](auto& b){b.triggers[0].actions[2].resource=9;});
    reject([](auto& b){b.triggers[0].actions[3].target="Unknown";});
    reject([](auto& b){b.triggers[0].actions[4].destination.y=99999;});
    assert(runtime.initialize(d,model,d.map).empty() && runtime.admit(7,model));
    model.setPaused(true);
    auto update=[&](){
        runtime.advanceRegions(model);
        assert(runtime.advanceTriggers(model,{}));
        assert(!runtime.advanceTriggers(model,{}));
    };
    auto step=[&](){assert(model.step());update();};
    auto metal=[&](){return model.economy().find(7)->available.at(1);};
    auto teleport=[&](Id id,double x,double y){
        assert(model.submit({Action::Teleport,7,0,id,{{x,y,0},{}}}));
    };
    update();
    teleport(1,300,0);
    step();
    assert(runtime.triggers().trace().at(0).result=="action-4-spawn-blocked");
    assert(model.state().size()==2 && metal()==500 && runtime.actions().messages().empty());
    assert(!std::get<bool>(*runtime.state().variable("Sent")) && runtime.actions().groups().empty());
    assert(runtime.regions().at(1).entries==0);
    teleport(1,0,0);
    teleport(2,-1200,700);
    step();
    teleport(1,300,0);
    step();
    assert(runtime.actions().groups().at("patrol")==std::vector<Id>({3,4}));
    assert(runtime.actions().messages().size()==2 && runtime.actions().messages()[0].text=="Go");
    assert(metal()==600 && runtime.regions().at(1).members.size()==2);
    step();
    assert(metal()==590 && runtime.triggers().at(1).fired==1);
    teleport(1,0,0);
    step();
    teleport(1,300,0);
    step();
    assert(runtime.triggers().trace().at(0).result=="action-4-group-active");
    for (int i=0;i<45;++i) step();
    assert(model.state().size()==4 && metal()==590);
    assert(model.state().at(3).transform.position.x==400 && model.state().at(4).transform.position.y==700);
    assert(model.economy().reserveJob(JobKind::Production,77,7,5));
    assert(!model.economy().adjust(7,1,-291) && !model.economy().adjust(7,1,1411));
    assert(!model.economy().adjust(7,1,std::numeric_limits<int>::min()));
    assert(model.economy().adjust(7,1,-290) && metal()==0);
    assert(model.economy().settleJob(JobKind::Production,77,true) && metal()==300);

    // No variable or timer declarations are needed to issue orders.
    Model orders;
    orders.configure(20,prototypeTypes());
    orders.economy().configure({{1,500,2000}},{});
    MissionDefinition plain{"Route","Route","","/Engine/Maps/Entry",2,{{"West","Scout",1,{}}}};
    plain.triggers={{"Go",E::Start,"",true,0,{},{{A::Move,"Scout","",{300,0,0}}}},
                    {"Hold",E::Start,"",true,1,{},{{A::Stop,"Scout",""}}}};
    MissionRuntime patrol;
    assert(patrol.initialize(plain,orders,plain.map).empty() && patrol.admit(7,orders));
    orders.setPaused(true);
    assert(patrol.advanceTriggers(orders,{}));
    assert(orders.step() && patrol.advanceTriggers(orders,{}));
    assert(orders.step() && orders.state().at(1).transform.position.x==25);
    std::puts("RTS mission action tests passed");
}

static void missionTriggerTests() {
    using namespace rts;
    using E=TriggerEvent;
    using C=TriggerCompare;
    using A=TriggerOp;
    MissionState state;
    assert(state.configure({{{"Score"},ValueKind::Integer,"0"},{{"Ready"},ValueKind::Boolean,"false"},
        {{"Scale"},ValueKind::Fixed,"1.500"}},{{{"Pulse"},2,true,false}},{},{}).empty());
    MissionTriggers engine;
    std::vector<TriggerSpec> rules{
        {"First",E::Enter,"Gate",false,0,{{"Ready",C::Equal,"true"}},{{A::Add,"Score","1"}}},
        {"Bonus",E::Enter,"gate",true,2,{{"Score",C::AtLeast,"1"}},{{A::Add,"Score","10"}}},
        {"Enable",E::Start,"",true,0,{{"Scale",C::AtMost,"1.5"}},{{A::Set,"Ready","true"}}},
        {"Outside",E::Exit,"Gate",false,0,{{"Ready",C::NotEqual,"false"}},{{A::Set,"Ready","false"}}},
        {"Clock",E::Expired,"Pulse",false,0,{},{{A::Add,"Score","1"}}}};
    auto configure=[&](){return engine.configure(rules,state,{"gate"},{"goal"});};
    assert(configure().empty());
    auto value=[&](const char* name){return valueText(*state.variable(name));};
    auto enter=[](auto send){send(E::Enter,"GaTe");};
    auto idle=[](auto){};
    assert(engine.advance(1,false,rules,state,enter));
    assert(engine.at(1).skipped==1 && !engine.at(1).claimed);
    assert(!engine.advance(1,false,rules,state,enter));
    engine.advance(2,false,rules,state,[](auto send){send(E::Start,"");send(E::Enter,"Gate");});
    assert(engine.at(1).pending==1 && engine.trace().back().due==4);
    engine.advance(3,false,rules,state,[](auto send){send(E::Enter,"gate");send(E::Exit,"gate");});
    assert(value("Score")=="2" && value("Ready")=="false" && engine.at(1).pending==1);
    engine.advance(4,false,rules,state,[](auto send){send(E::Expired,"pulse");});
    assert(engine.trace().front().rule==1 && value("Score")=="13" && engine.at(1).fired==1);
    auto invalid=[&](TriggerSpec bad){
        auto copy=rules;
        copy[0]=bad;
        assert(!engine.configure(copy,state,{"gate"},{"goal"}).empty() && engine.at(1).fired==1);
    };
    auto rule=rules[0];
    rule.id="bOnUs"; invalid(rule);
    rule=rules[0]; rule.source="Missing"; invalid(rule);
    rule=rules[0]; rule.delay=-1; invalid(rule);
    rule=rules[0]; rule.conditions[0].comparison=C::AtLeast; invalid(rule);
    rule=rules[0]; rule.conditions[0].value="bad"; invalid(rule);
    rule=rules[0]; rule.actions.clear(); invalid(rule);
    rule=rules[0]; rule.actions.resize(9); invalid(rule);
    rule=rules[0]; rule.actions={{A::StartTimer,"Pulse","0"}}; invalid(rule);
    rule.actions={{A::Add,"Ready","true"}}; invalid(rule);
    rule.actions={{A::Set,"Missing","0"}}; invalid(rule);
    rule.actions={{A::ResetTimer,"Pulse","1"}}; invalid(rule);
    rules={{"Rollback",E::Start,"",true,0,{},{{A::Set,"Ready","true"},{A::Add,"Score","2147483647"}}}};
    assert(configure().empty());
    engine.advance(1,false,rules,state,[](auto send){send(E::Start,"");});
    assert(value("Ready")=="false" && value("Score")=="13" && engine.at(0).errors==1);
    assert(engine.trace().at(0).result=="action-2-rejected");
    rules={{"Reset",E::Start,"",true,1,{},{{A::Set,"Score","5"}}},
           {"Increment",E::Start,"",true,1,{},{{A::Add,"Score","2"}}}};
    assert(configure().empty());
    engine.advance(1,false,rules,state,[](auto send){send(E::Start,"");});
    engine.advance(2,false,rules,state,idle);
    assert(value("Score")=="7");
    rules={{"Flood",E::Enter,"Gate",false,5,{},{{A::Add,"Score","1"}}}};
    assert(configure().empty());
    engine.advance(1,false,rules,state,[](auto send){
        for (int i=0;i<300;++i) if (!send(E::Enter,"Gate")) break;
    });
    assert(engine.at(0).pending==256 && engine.trace().back().result=="tick-limit");
    engine.advance(2,false,rules,state,enter);
    assert(engine.trace().back().result=="queue-full" && engine.at(0).errors==2);
    engine.advance(3,true,rules,state,idle);
    assert(!engine.at(0).pending && !engine.advance(6,false,rules,state,enter) && value("Score")=="7");

    // Real objective transitions feed the same scheduler on committed ticks.
    Model model;
    assert(model.configure(20,prototypeTypes(),{},{},160));
    model.economy().configure({{1,500,2000},{2,250,1000}},{});
    MissionDefinition d{"Deadline","Deadline","","/Engine/Maps/Entry",2,{{"West","Worker",3,{}}}};
    d.variables={{{"Score"},ValueKind::Integer,"0"}};
    d.objectives={{"Goal","Supply","West",ObjectiveKind::Deliver,1,1,1}};
    d.triggers={{"Penalty",E::Failed,"Goal",true,0,{},{{A::Add,"Score","-1"}}},
                {"Win",E::Completed,"Goal",true,0,{},{{A::Add,"Score","1"}}}};
    MissionRuntime runtime;
    auto bad=d;
    bad.triggers[0].source="Unknown";
    assert(!runtime.initialize(bad,model,bad.map).empty());
    assert(runtime.initialize(d,model,d.map).empty() && runtime.admit(7,model));
    model.setPaused(true);
    runtime.advanceObjectives(model);
    runtime.advanceTriggers(model,{});
    assert(model.step());
    runtime.advanceObjectives(model);
    runtime.advanceTriggers(model,{});
    assert(runtime.triggers().at(0).fired==1 && runtime.triggers().at(1).fired==0);
    assert(valueText(*runtime.state().variable("Score"))=="-1");
    std::puts("RTS mission trigger tests passed");
}

static void missionRegionTests() {
    using namespace rts;
    Model model;
    assert(model.configure(20,prototypeTypes(),{},{},160));
    model.economy().configure({{1,500,2000},{2,250,1000}},{});
    MissionDefinition data{"Range","Range","","/Engine/Maps/Entry",2,
        {{"West","Scout",1,{}},{"East","Guard",1,{0,600,0}}}};
    data.regions={
        {"Goal",{{25,-2,-1},{50,2,1}}},
        {"Strip",{{10,-1,-1},{12,1,1}}},
        {"Pad",{{-5,-5,-5},{5,5,5}}},
        {"Sky",{{0,-1,100},{100,1,200}},"west",1},
        {"Team",{{-100,-700,-500},{100,700,500}},"East"},
        {"All",{{-100,-700,-500},{100,700,500}}},
        {"Bend",{{24,4,-1},{26,6,1}}}};
    MissionRuntime runtime;
    auto reject=[&](auto edit) {
        auto bad=data;
        edit(bad);
        assert(!runtime.initialize(bad,model,data.map).empty() && !runtime.active());
    };
    reject([](auto& d){ d.schema=1; });
    reject([](auto& d){ d.regions[0].id="pAd"; });
    reject([](auto& d){ d.regions[0].id="Bad Id"; });
    reject([](auto& d){ d.regions[0].slot="Unknown"; });
    reject([](auto& d){ d.regions[0].type=999; });
    reject([](auto& d){ d.regions[0].box.upper.x=25; });
    reject([](auto& d){ d.regions[0].box.lower.z=3; });
    reject([](auto& d){ d.regions[0].box.lower.y=-100001; });
    reject([](auto& d){ d.regions[0].box.upper.z=std::numeric_limits<double>::quiet_NaN(); });
    reject([](auto& d){ d.regions.resize(65); });
    assert(runtime.initialize(data,model,data.map).empty());
    assert(runtime.admit(42,model) && !runtime.advanceRegions(model));
    assert(runtime.admit(43,model) && runtime.advanceRegions(model));
    const auto& regions=runtime.regions();
    assert(regions.at(2).members.count(1) && regions.at(4).members==std::set<Id>{2});
    assert(regions.at(5).members.size()==2);
    model.setPaused(true);
    model.advance(1);
    assert(!runtime.advanceRegions(model) && regions.at(2).entries==1);
    auto step=[&](){
        assert(model.step() && runtime.advanceRegions(model));
        model.drain();
    };
    auto order=[&](Action a,Vector3 p){ assert(model.submit({a,42,0,1,{p,{}}})); };
    order(Action::Move,{25,0,0});
    step();
    const auto& hits=regions.events();
    assert(hits.size()==4 && hits[0].region==2 && !hits[0].entered);
    assert(hits[1].region==1 && hits[1].entered && hits[2].region==1 && !hits[2].entered);
    assert(hits[3].region==0 && hits[3].entered && hits[3].tick==2);
    assert(regions.at(1).members.empty() && regions.at(0).members.count(1));
    step();
    assert(hits.empty());
    // Follow both legs of a right angle, never the chord between endpoints.
    order(Action::Move,{25,10,0});
    order(Action::AppendMove,{35,10,0});
    step();
    assert(regions.at(6).entries==1 && regions.at(6).exits==1);
    order(Action::Teleport,{-50,0,0});
    order(Action::Teleport,{50,0,0});
    step();
    assert(regions.at(1).entries==1 && regions.at(2).entries==1);
    order(Action::Teleport,{50,0,100});
    order(Action::Teleport,{50,0,200});
    step();
    assert(regions.at(3).entries==1 && regions.at(3).members.count(1));
    assert(model.submit({Action::Teleport,43,0,1,{{0,0,0},{}}}));
    assert(model.submit({Action::SpawnAt,42,3,0,{{50,0,150},{}}}));
    step();
    assert(regions.at(3).members==std::set<Id>{1} && regions.at(5).members.size()==3);
    order(Action::Teleport,{50,0,201});
    order(Action::Teleport,{50,0,150});
    step();
    assert(hits.size()==2 && !hits[0].entered && hits[1].entered && hits[1].cause==SpatialChange::Teleport);
    assert(model.damage(1,10000));
    step();
    assert(regions.at(3).members.empty() && hits.size()==2 && hits[0].cause==SpatialChange::Remove);
    step();
    assert(hits.empty() && regions.at(3).exits==2);
    MissionRegions tangent;
    assert(tangent.configure({{"Cube",{{0,0,0},{1,1,1}}}},model,{}).empty());
    tangent.advance(1,{},{{SpatialChange::Travel,1,1,1,{-1,1,0},{1,-1,0}}});
    assert(tangent.events().empty());
    tangent.advance(2,{},{{SpatialChange::Travel,1,1,1,{0.5,0.5,3},{0.5,0.5,-3}}});
    assert(tangent.events().size()==2 && tangent.at(0).members.empty());
    std::puts("RTS mission region tests passed");
}

static void missionObjectiveTests() {
    using namespace rts;
    Model model;
    assert(model.configure(20,prototypeTypes()));
    model.economy().configure({{1,500,2000},{2,250,1000}},{});
    MissionDefinition d;
    d.schema=2;
    MissionSlot slot;
    slot.id="West";
    d.slots.push_back(slot);
    d.objectives={
        {"Train","Soldier","West",ObjectiveKind::Produce,5,1,0,false,{"Build","Ore"}},
        {"Build","Factory","West",ObjectiveKind::Construct,4,1,0,false,{"ore"}},
        {"Ore","Metal","west",ObjectiveKind::Deliver,1,60,2},
        {"Bonus","Extra","West",ObjectiveKind::Deliver,1,100,1,true}};
    MissionObjectives goals;
    assert(goals.configure(d,model).empty());
    const std::vector<int> players{12};
    goals.advance(1,d.objectives,players,{});
    assert(goals.at(2).phase==ObjectivePhase::Active && goals.at(1).phase==ObjectivePhase::Locked);
    std::vector<Event> events{{2,Result::Delivered,1,12,0,1,50},{2,Result::Delivered,1,13,0,1,25},
        {2,Result::Delivered,1,12,0,2,25},{2,Result::Completed,3,12,0,4,1}};
    goals.advance(2,d.objectives,players,events);
    goals.advance(2,d.objectives,players,events);
    assert(goals.at(2).count==50 && goals.at(3).phase==ObjectivePhase::Failed);
    events.push_back({3,Result::Delivered,1,12,0,1,20});
    events.push_back({3,Result::Completed,3,12,0,4,1});
    goals.advance(3,d.objectives,players,events);
    assert(goals.at(2).count==60 && goals.at(2).phase==ObjectivePhase::Completed);
    assert(goals.at(1).started==3 && goals.at(1).count==0);
    goals.advance(4,d.objectives,players,{{4,Result::Cancelled,3,12},{4,Result::Completed,4,12,0,11,1}});
    assert(goals.at(1).count==0);
    goals.advance(5,d.objectives,players,{{5,Result::Completed,5,12,0,4,1}});
    assert(goals.at(0).started==5);
    goals.advance(6,d.objectives,players,{{6,Result::Created,6,12},{6,Result::Training,5,12}});
    assert(goals.at(0).count==0);
    goals.advance(7,d.objectives,players,{{7,Result::Produced,5,12,0,5,1}});
    assert(goals.at(0).phase==ObjectivePhase::Completed);
    auto invalid=[&](ObjectiveSpec o) {
        auto bad=d;
        bad.objectives[2]=o;
        assert(!goals.configure(bad,model).empty());
        assert(goals.at(0).phase==ObjectivePhase::Completed);
    };
    for (auto name:{"Train","Ore","Absent","Bonus"}) {
        auto o=d.objectives[2];
        o.requiresIds={name};
        invalid(o);
    }
    auto o=d.objectives[2];
    o.slot="East"; invalid(o);
    o=d.objectives[2]; o.id="bUiLd"; invalid(o);
    o=d.objectives[2]; o.key=9; invalid(o);
    o=d.objectives[2]; o.target=0; invalid(o);
    o=d.objectives[2]; o.limit=-1; invalid(o);
    o=d.objectives[2]; o.kind=ObjectiveKind::Construct; invalid(o);
    o.kind=ObjectiveKind::Produce; invalid(o);
    assert(goals.configure(d,model).empty());
    for (Id t=1;t<=4;++t) goals.advance(t,d.objectives,players,{});
    assert(goals.at(2).phase==ObjectivePhase::Failed && goals.at(0).blocked && goals.at(0).changed==3);
    d.schema=1;
    assert(!goals.configure(d,model).empty());
    std::puts("RTS mission objective tests passed");
}

static void missionStateTests() {
    using namespace rts;
    const std::vector<VariableSpec> vars{
        {{"Ready"},ValueKind::Boolean,"false"},
        {{"Score",Audience::Owner,"West"},ValueKind::Integer,"2147483647"},
        {{"Factor"},ValueKind::Fixed,"-0.005"},
        {{"Flag",Audience::Server},ValueKind::Name,"Open"},
        {{"Base"},ValueKind::Entity,"Home"},
        {{"Leader"},ValueKind::Player,"West"}};
    const std::vector<TimerSpec> timers{
        {{"Pulse"},2,true,true},{{"Alarm",Audience::Server},4,false,true},
        {{"Signal",Audience::Owner,"West"},3,false,false}};
    MissionState state;
    auto configure=[&](const auto& v,const auto& t){return state.configure(v,t,{"west","east"},{"home","enemy"});};
    assert(configure(vars,timers).empty());
    auto value=[&](const char* name){return valueText(*state.variable(name));};
    assert(value("READY")=="false" && state.set("ready","true") && !state.set("ready","1"));
    assert(!state.set("ready","true",true) && !state.set("unknown","3"));
    assert(!state.set("Score","1",true) && value("score")=="2147483647");
    assert(state.set("Score","-2147483648") && !state.set("Score","-1",true));
    assert(!state.set("Score","1.5") && !state.set("Score","2147483648"));
    assert(state.set("Factor","0.006",true) && value("factor")=="0.001");
    for (auto input:{"1.2345","1e6","1.","nan","-",".3","2147483.648","-2147483.649","1.2.0"})
        assert(!state.set("Factor",input));
    assert(state.set("Factor","-2147483.648") && value("factor")=="-2147483.648");
    assert(!state.set("Factor","-0.001",true) && !state.set("Flag","Bad Name"));
    assert(!state.set("Base","West") && state.set("Base","ENEMY") && value("Base")=="enemy");
    assert(!state.set("Leader","Home") && state.set("Leader","East"));
    auto visible=[&](bool clock,const char* seat,bool host=false) {
        std::set<std::string> ids;
        state.visit(clock,"",seat,host,[&](const StateField& f,const MissionValue*,const Countdown*){ ids.insert(f.id); });
        return ids;
    };
    assert(visible(false,"",true).size()==6 && visible(false,"West").size()==5);
    assert(!visible(false,"East").count("Score") && !visible(false,"").count("Flag"));
    assert(visible(true,"West").count("Signal") && visible(true,"").size()==1);
    for (int i=0;i<6;++i) {
        auto v=vars;
        auto t=timers;
        if (i==0) t[0].field.id="score";
        if (i==1) t[0].duration=0;
        if (i==2) v[0].field.visibility=Audience::Owner;
        if (i==3) v[1].field.slot="North";
        if (i==4) v[4].initial="Missing";
        if (i==5) v[0].initial="wrong";
        assert(!configure(v,t).empty() && value("Ready")=="true");
    }
    assert(state.advance(1).empty() && state.advance(1).empty());
    assert(state.timer("pulse")->remaining==1);
    assert(!state.control("Signal",TimerAction::Start,0) && !state.control("Signal",TimerAction::Resume));
    assert(state.control("Signal",TimerAction::Start,2));
    assert(state.control("Signal",TimerAction::Pause));
    assert(state.advance(2).at(0).id=="Pulse" && state.timer("Signal")->remaining==2);
    assert(state.control("Signal",TimerAction::Resume) && state.advance(3).empty());
    auto events=state.advance(4);
    assert(events.size()==3 && events[0].id=="Alarm" && events[1].id=="Pulse" &&
        events[1].occurrence==2 && events[2].id=="Signal" && events[2].tick==4);
    assert(state.timer("alarm")->phase==TimerPhase::Expired && state.advance(5).empty());
    assert(state.control("signal",TimerAction::Reset) && state.timer("signal")->remaining==3);
    assert(state.control("pulse",TimerAction::Stop) && state.timer("pulse")->remaining==0);
    assert(state.advance(6,true).empty() && !state.control("Pulse",TimerAction::Start,2));
    assert(!state.set("Ready","false") && state.advance(7).empty());
    assert(configure(vars,timers).empty() && value("Ready")=="false" && state.timer("Pulse")->fires==0);
    std::puts("RTS mission variable and timer tests passed");
}

static void gamepadTests() {
    using namespace rts;
    namespace p=pad;
    assert(p::analog(-.1,.18)==0 && p::analog(.59,.18)>.49);
    assert(p::analog(2,.18)==1 && p::radius(.34,.35)==0 && p::radius(5,.35)==320);
    p::State s;
    s.edges.sample(1);
    assert(s.edges.hit(p::Select));
    s.edges.sample(1);
    assert(!s.edges.pressed);
    s.selecting=true;
    s.tool=p::Tool::Confirm;
    s.cancel();
    s.edges.sample(1);
    s.edges.sample(0);
    assert(!s.edges.released && !s.selecting && s.tool==p::Tool::None);
    s.prefs.bind(p::Order,p::Back);
    assert(s.prefs.keys[p::Back]==p::Order && s.prefs.keys[p::Order]==p::Back);
    Entity unit{},target{};
    assert(p::intent(nullptr,&target,true)==p::Intent::None);
    assert(p::intent(&unit,nullptr,false)==p::Intent::Move);
    assert(p::intent(&unit,&target,true)==p::Intent::Attack);
    target.harvest.depositKey=1;
    assert(p::intent(&unit,&target,true)==p::Intent::Gather);
    target.harvest={};
    target.harvest.storage=true;
    assert(p::intent(&unit,&target,false)==p::Intent::Deliver);
    unit.production.product=5;
    assert(p::intent(&unit,&target,false)==p::Intent::Rally);
}

static void sharedPlaybackTests() {
    using namespace rts;
    assert(std::abs(SharedPlayback::localStart(1,100,100.35,0)-1.35)<1e-6);
    assert(std::abs(SharedPlayback::localStart(1,101,100.35,0)-1.35)<.026);
    assert(std::abs(SharedPlayback::localStart(1,99,100.35,100)-1.30)<.026);
    SharedPlayback group;
    assert(group.status(0)==CameraState::Idle && !group.begin(0,0,1) && !group.begin(9,0,1));
    assert(!group.begin(2,0,61) && !group.begin(2,0,std::numeric_limits<double>::quiet_NaN()));
    assert(group.begin(2,10,6) && !group.begin(2,10,6));
    assert(!group.prepare(-1,11) && !group.prepare(2,11) && group.prepare(1,11));
    assert(!group.prepare(1,12) && !group.vote(1,12) && group.start()<0);
    auto stalled=group;
    assert(!stalled.prepare(0,18) && stalled.status(18)==CameraState::Interrupted);
    assert(group.prepare(0,13) && group.start()>13 && !group.vote(1,13));
    const double start=group.start();
    assert(!group.vote(-1,start) && !group.vote(2,start));
    assert(group.vote(0,start) && !group.vote(0,start+1) && group.voted()==1);
    auto partial=group;
    assert(partial.status(start+5)==CameraState::Playing && !partial.vote(1,start+6));
    assert(partial.status(start+6)==CameraState::Completed);
    assert(group.vote(1,start+2) && group.status(start+2)==CameraState::Skipped);
    assert(!group.prepare(0,start+3) && group.voted()==2);
}

static void campaignTests() {
    using namespace rts;
    CampaignDefinition d{1,"NorthernFront","Northern Front","", "IndustrialExpansion",
        {"IndustrialExpansion","HoldTheLine","OperationNorthernPass"}};
    auto resolve=[](const std::string& id)->std::string { return id=="Missing" ? "Unknown mission" : ""; };
    CampaignRuntime run;
    assert(run.phase()==CampaignPhase::Empty && !run.abort() && !run.start(d.entry));
    assert(run.load(d,resolve).empty() && run.phase()==CampaignPhase::Loaded);
    auto reject=[&](const CampaignDefinition& bad) {
        assert(!run.load(bad,resolve).empty());
        assert(run.phase()==CampaignPhase::Loaded && run.definition().missions==d.missions);
    };
    CameraRig rig;
    rig.reset({120,-90,17});
    rig.yaw=72; rig.pitch=-62; rig.distance=1340;
    CameraOverride mode;
    bool visible=false;
    CameraShot shot{4,45,-30,2800,55};
    assert(!mode.release(rig,visible) && !mode.acquire(rig,true,{}));
    assert(mode.acquire(rig,true,shot) && !mode.acquire(rig,false,shot));
    assert(mode.view(rig).yaw==45 && mode.view(rig).pitch==-30 && mode.fov()==55);
    assert(mode.view(rig).distance==2800 && mode.view(rig).focus.z==17);
    rig.reset({});
    assert(!mode.advance(std::numeric_limits<double>::quiet_NaN(),rig,visible));
    assert(!mode.advance(3.9,rig,visible) && mode.active());
    assert(mode.advance(.2,rig,visible) && !mode.active() && visible);
    assert(mode.fov()==75 && rig.yaw==72 && rig.pitch==-62 && rig.distance==1340);
    assert(rig.focus.x==120 && rig.focus.y==-90 && rig.focus.z==17);
    assert(mode.acquire(rig,false,shot) && mode.release(rig,visible) && !visible);
    assert(!mode.release(rig,visible));
    CameraSequence cuts{{1,45,-50,3000,70},{2,90,-20,1000,45},{3,-45,-55,2000,65}};
    CameraOverride playback;
    assert(playback.status()==CameraState::Idle && playback.number()==0);
    assert(!playback.play(rig,true,{}) && playback.play(rig,true,cuts));
    assert(!playback.play(rig,false,cuts) && playback.number()==1);
    assert(!playback.advance(-1,rig,visible) && playback.number()==1);
    assert(!playback.advance(1,rig,visible) && playback.number()==2);
    assert(playback.view(rig).yaw==90 && playback.fov()==45);
    assert(!playback.advance(2.5,rig,visible) && playback.number()==3);
    assert(playback.view(rig).yaw==-45 && playback.fov()==65);
    assert(playback.advance(2.5,rig,visible) && playback.status()==CameraState::Completed);
    assert(visible && rig.yaw==72 && rig.focus.z==17 && !playback.advance(1,rig,visible));
    for (auto stop:{CameraState::Cancelled,CameraState::Skipped,CameraState::Interrupted}) {
        assert(playback.play(rig,false,cuts));
        assert(!playback.advance(3.5,rig,visible) && playback.number()==3);
        rig.reset({});
        assert(playback.release(rig,visible,stop) && !visible && rig.yaw==72);
        assert(!playback.release(rig,visible) && playback.status()==stop);
    }
    assert(playback.play(rig,true,cuts) && playback.advance(100,rig,visible));
    assert(validSequence(CameraSequence(16,CameraShot{1})));
    assert(!validSequence(CameraSequence(17,CameraShot{1})));
    assert(validSequence({{30},{30}}) && !validSequence({{30},{30},{.25}}));
    auto briefed=d;
    briefed.briefings.push_back({"industrialexpansion","Title","Orders","Won","Lost","Draw"});
    assert(validateCampaign(briefed,resolve).empty() && briefed.briefing("IndustrialExpansion"));
    assert(!briefed.briefing("HoldTheLine"));
    auto badBrief=briefed;
    badBrief.briefings.front().mission="Other"; reject(badBrief);
    badBrief=briefed; badBrief.briefings.push_back(briefed.briefings.front()); reject(badBrief);
    badBrief=briefed; badBrief.briefings.front().title.assign(65,'x'); reject(badBrief);
    badBrief=briefed; badBrief.briefings.front().orders.assign(241,'x'); reject(badBrief);
    badBrief=briefed; badBrief.briefings.front().draw="   "; reject(badBrief);
    badBrief=briefed; badBrief.briefings.front().defeat="a\nb"; reject(badBrief);
    assert(briefResult(1,-1,false)==BriefResult::Draw && briefResult(1,-1,true)==BriefResult::Defeat);
    assert(briefResult(1,1,true)==BriefResult::Victory && briefResult(2,1,true)==BriefResult::Defeat);
    auto filmed=d;
    filmed.cameras={{"industrialexpansion",shot}};
    assert(validateCampaign(filmed,resolve).empty());
    auto& dialogue=filmed.cameras.front().dialogue;
    dialogue={{0,1,"Scout","On station."},{1,2,"HQ","Copy."},{3,4,"Scout","Ready."}};
    assert(validateCampaign(filmed,resolve).empty());
    assert(dialogueAt(dialogue,0)==0 && dialogueAt(dialogue,1)==1);
    assert(dialogueAt(dialogue,2)==-1 && dialogueAt(dialogue,3.9)==2);
    assert(dialogueAt(dialogue,4)==-1 && dialogueAt(dialogue,0)==0);
    for (auto cue:DialogueTrack{{-1,1,"A","B"},{1,1,"A","B"},{0,4.1,"A","B"},
         {0,1," ","B"},{0,1,"A",""},{0,1,"A","Bad\nline"},{0,1,"A",std::string(241,'x')},
         {0,1,std::string(49,'A'),"B"},{0,std::numeric_limits<double>::quiet_NaN(),"A","B"}}) {
        dialogue={cue};
        reject(filmed);
    }
    dialogue={{0,2,"Scout","Hello"},{1,4,"HQ","Copy"}};
    reject(filmed);
    dialogue.clear();
    for (int i=0;i<32;++i) dialogue.push_back({i*.125,(i+1)*.125,"A","B"});
    assert(validDialogue(dialogue,5));
    dialogue.push_back({4,5,"A","B"});
    assert(!validDialogue(dialogue,5));
    dialogue.clear();
    filmed.cameras.front().sequenceId="Approach";
    assert(validateCampaign(filmed,resolve).empty());
    for (const auto& id:{"../Approach","/Game/Cinematics/Approach","A.B","1invalid","bad name"}) {
        filmed.cameras.front().sequenceId=id;
        reject(filmed);
    }
    filmed.cameras.front().sequenceId.clear();
    filmed.cameras.front().shots=cuts;
    assert(validateCampaign(filmed,resolve).empty());
    filmed.cameras.front().shots.back().seconds=0;
    reject(filmed);
    filmed.cameras.front().shots=cuts;
    filmed.cameras.push_back({"IndustrialExpansion",shot}); reject(filmed);
    filmed.cameras={{"Unknown",shot}}; reject(filmed);
    for (auto invalid:std::vector<CameraShot>{{31},{1,181},{1,0,-9},{1,0,-55,299},
         {1,0,-55,300,111},{1,0,-55,300,std::numeric_limits<double>::infinity()}}) {
        filmed.cameras={{d.entry,invalid}};
        reject(filmed);
    }
    auto bad=d; bad.schema=2; reject(bad);
    bad=d; bad.id="../bad"; reject(bad);
    bad=d; bad.title="   "; reject(bad);
    bad=d; bad.entry="HoldTheLine"; reject(bad);
    bad=d; bad.missions.clear(); reject(bad);
    bad=d; bad.missions.resize(65); reject(bad);
    bad=d; bad.missions.back()="holdtheline"; reject(bad);
    bad=d; bad.missions.back()="Missing"; reject(bad);
    bad=d; bad.missions.back()="../Escape"; reject(bad);
    assert(!run.start("HoldTheLine") && run.start("industrialexpansion"));
    assert(!run.start(d.entry) && !run.load(d,resolve).empty() && run.next().empty());
    assert(!run.finish("Other","IndustryOnline",1,7,7));
    assert(!run.finish(d.entry,"IndustryOnline",0,7,7));
    assert(!run.finish(d.entry,"",381,7,7));
    assert(!run.finish(d.entry,"IndustryOnline",381,-1,-1));
    assert(run.finish(d.entry,"IndustryOnline",381,7,7));
    assert(!run.finish(d.entry,"ContractExpired",400,-1,7));
    assert(run.phase()==CampaignPhase::BetweenMissions && run.next()=="HoldTheLine");
    assert(run.endTick()==381 && run.winnerId()==7 && run.rule()=="IndustryOnline");
    assert(run.abort() && run.next().empty() && !run.abort());
    d.missions.resize(1);
    for (int winner:{-1,8,7}) {
        assert(run.load(d,resolve).empty() && !run.endTick() && run.rule().empty());
        assert(run.start(d.entry) && run.finish(d.entry,"Finish",42,winner,7));
        assert(run.phase()==(winner==7 ? CampaignPhase::Completed : CampaignPhase::Failed));
        assert(run.next().empty() && !run.abort());
    }
    assert(run.load(d,resolve).empty() && run.abort() && !run.start(d.entry));
    assert(run.load(d,resolve).empty() && run.start(d.entry) && run.abort());
    assert(!run.finish(d.entry,"Finish",42,7,7));
    CampaignDefinition fork{2,"ForkedPass","Forked Pass","","FinalStand",
        {"FinalStand","HoldTheLine","OperationNorthernPass"},
        {{"FinalStand","Captured","OperationNorthernPass"},{"FinalStand","Timeout","HoldTheLine"},
         {"HoldTheLine","LineHeld","OperationNorthernPass"}}};
    assert(!run.retry() && !run.advance());
    assert(run.load(fork,resolve).empty() && !run.advance() && !run.retry());
    auto invalid=[&](CampaignDefinition candidate) {
        assert(!run.load(candidate,resolve).empty() && run.definition().id==fork.id);
        assert(run.phase()==CampaignPhase::Loaded);
    };
    bad=fork; bad.schema=1; invalid(bad);
    bad=fork; bad.links[1].source="Missing"; invalid(bad);
    bad=fork; bad.links[0].target="Missing"; invalid(bad);
    bad=fork; bad.links[0].rule=""; invalid(bad);
    bad=fork; bad.links.push_back({"finalstand","CAPTURED","HoldTheLine"}); invalid(bad);
    bad=fork; bad.links[2].target="HoldTheLine"; invalid(bad);
    bad=fork; bad.links[2].target="FinalStand"; invalid(bad);
    bad=fork; bad.links.erase(bad.links.begin()+1); invalid(bad);
    assert(run.start(fork.entry) && !run.advance() && run.retry());
    assert(run.finish("finalstand","TIMEOUT",601,-1,4) && run.next()=="HoldTheLine");
    assert(run.retry() && run.history().empty() && run.next().empty());
    assert(run.finish("FinalStand","Captured",2,4,4) && run.next()=="OperationNorthernPass");
    assert(run.advance() && !run.advance() && run.current()=="OperationNorthernPass");
    assert(run.history().size()==1 && run.history().front().rule=="Captured");
    assert(!run.finish("FinalStand","Timeout",601,-1,4) && !run.endTick() && run.rule().empty());
    assert(run.finish(run.current(),"Lost",31,-1,4) && run.phase()==CampaignPhase::Failed);
    assert(!run.advance() && run.retry() && run.history().size()==1);
    assert(run.finish(run.current(),"PassSecured",43,5,5) && run.phase()==CampaignPhase::Completed);
    assert(run.history().size()==2 && !run.advance());
    std::reverse(fork.links.begin(),fork.links.end());
    assert(run.load(fork,resolve).empty() && run.history().empty() && run.start(fork.entry));
    assert(run.finish(run.current(),"Timeout",601,-1,4) && run.advance());
    assert(run.current()=="HoldTheLine" && run.finish(run.current(),"LineHeld",400,5,5));
    assert(run.advance() && run.current()=="OperationNorthernPass" && run.history().size()==2);
    assert(run.abort() && !run.advance() && !run.retry());
    d.missions=fork.missions;
    d.entry=d.missions.front();
    assert(run.load(d,resolve).empty() && run.start(d.entry));
    for (size_t i=0;i<3;++i) {
        assert(run.current()==d.missions[i] && run.finish(run.current(),"Won",2,7,7));
        assert(run.advance()==(i<2));
    }
    assert(run.phase()==CampaignPhase::Completed && run.history().size()==3);
    std::puts("RTS campaign tests passed");
}

static void checkpointTests() {
    using namespace rts;
    CampaignDefinition d{2,"ReliefWatch","Relief Watch","","FinalStand",
        {"FinalStand","IndustrialExpansion","HoldTheLine"},
        {{"FinalStand","Captured","HoldTheLine"},{"FinalStand","Timeout","IndustrialExpansion"},
         {"IndustrialExpansion","IndustryOnline","HoldTheLine"}}};
    auto resolve=[](const std::string&)->std::string { return {}; };
    auto rule=[](const CampaignResult& row) {
        return (row.rule=="Timeout" && row.winner==-1) || (row.rule=="Captured" && row.winner>=0) ||
               (row.rule=="IndustryOnline" && row.winner>=0) || (row.rule=="Lost" && row.winner==-1);
    };
    CampaignRuntime run;
    assert(encodeCheckpoint(run).empty());
    assert(run.load(d,resolve).empty() && encodeCheckpoint(run).empty() && run.start(d.entry));
    auto roundTrip=[&]() {
        CampaignCheckpoint saved;
        const auto bytes=encodeCheckpoint(run);
        assert(!bytes.empty() && decodeCheckpoint(bytes,saved).empty());
        CampaignRuntime copy;
        assert(copy.load(d,resolve).empty() && restoreCheckpoint(saved,copy,rule).empty());
        assert(encodeCheckpoint(copy)==bytes && copy.next()==run.next());
        return saved;
    };
    roundTrip();
    assert(run.finish("FinalStand","Timeout",601,-1,5));
    const auto good=roundTrip();
    const auto bytes=encodeCheckpoint(run);
    auto broken=bytes;
    broken[20]^=1;
    CampaignCheckpoint scratch=good;
    auto wrap=[](const std::string& body) { return body+"#"+std::to_string(campaignChecksum(body)); };
    for (const auto& bad:std::vector<std::string>{"",broken,bytes+"x",bytes.substr(0,20),
        std::string(campaignSaveLimit+1,'a'),wrap("RTSCampaign 3 X 1 Y Active 0"),
        wrap("RTSCampaign 1 X 1 Y Active 65"),wrap("RTSCampaign 1 X 1 Y Active 0 extra"),
        wrap("RTSCampaign 1 ../X 1 Y Active 0"),wrap("RTSCampaign 1 X 1 Y Active 1 Y R 0 1"),
        wrap("RTSCampaign 1 X 1 Y Active 1 Y R 18446744073709551616 1")}) {
        assert(!decodeCheckpoint(bad,scratch).empty() && scratch.campaign==good.campaign);
    }
    auto rejected=[&](const CampaignCheckpoint& saved,const CampaignDefinition& def) {
        CampaignRuntime copy;
        assert(copy.load(def,resolve).empty());
        assert(!restoreCheckpoint(saved,copy,rule).empty());
        assert(copy.phase()==CampaignPhase::Loaded && copy.history().empty());
    };
    auto changed=d; changed.revision++; rejected(good,changed);
    changed=d; changed.links[0].target="IndustrialExpansion"; rejected(good,changed);
    changed=d; changed.title="Translated"; std::reverse(changed.links.begin(),changed.links.end());
    assert(campaignLayout(changed)==good.layout);
    changed.revision=0; assert(!validateCampaign(changed,resolve).empty());
    auto bad=good; bad.campaign="Missing"; rejected(bad,d);
    bad=good; bad.current="HoldTheLine"; rejected(bad,d);
    bad=good; bad.phase="Completed"; rejected(bad,d);
    bad=good; bad.history.front().rule="Retired"; rejected(bad,d);
    bad=good; bad.history.front().winner=2; rejected(bad,d);
    bad=good; bad.history.push_back(bad.history.front()); rejected(bad,d);
    assert(run.advance()); roundTrip();
    assert(run.finish("IndustrialExpansion","IndustryOnline",391,7,7) && run.advance());
    assert(roundTrip().history.size()==2);
    assert(run.finish("HoldTheLine","Lost",12,-1,8)); roundTrip();
    assert(run.retry() && run.finish("HoldTheLine","Captured",21,9,9));
    assert(roundTrip().phase=="Completed");
    assert(run.retry() && run.abort() && encodeCheckpoint(run).empty());
    auto routes=d;
    routes.briefings.push_back({"FinalStand","Pass","Orders","Won","Lost","Draw"});
    routes.links[0].choice="Defend";
    routes.links[0].label="Hold the line";
    routes.links.push_back({"FinalStand","Captured","IndustrialExpansion","Supply","Build a factory"});
    auto invalidRoute=[&](const CampaignDefinition& input){ assert(!validateCampaign(input,resolve).empty()); };
    auto wrong=routes; wrong.briefings.clear(); invalidRoute(wrong);
    wrong=routes; wrong.links.pop_back(); invalidRoute(wrong);
    wrong=routes; wrong.links.back().choice="DEFEND"; invalidRoute(wrong);
    wrong=routes; wrong.links.back().target="HoldTheLine"; invalidRoute(wrong);
    wrong=routes; wrong.links.back().label=" "; invalidRoute(wrong);
    wrong=routes; wrong.links.back().label.assign(65,'x'); invalidRoute(wrong);
    wrong=routes; wrong.links.back().choice="Bad ID"; invalidRoute(wrong);
    wrong=routes; wrong.links.back().choice.clear(); wrong.links.back().label.clear(); invalidRoute(wrong);
    std::reverse(wrong.links.begin(),wrong.links.end()); invalidRoute(wrong);
    wrong=routes;
    for (const char* id:{"Third","Fourth","Fifth"}) {
        wrong.missions.push_back(id);
        wrong.links.push_back({"FinalStand","Captured",id,id,id});
        assert(validateCampaign(wrong,resolve).empty()==(wrong.missions.size()<=5));
    }
    for (bool transfer:{false,true}) {
        CampaignRuntime choice;
        CampaignGrants funds;
        if (transfer) {
            routes.seats={"West"};
            routes.metalCap=100;
            funds["west"]={75,0};
        }
        assert(choice.load(routes,resolve).empty() && choice.start(routes.entry));
        assert(!choice.choose("Supply") && choice.finish(routes.entry,"Captured",2,7,7,funds));
        assert(choice.phase()==CampaignPhase::AwaitingChoice && choice.options().size()==2);
        assert(choice.next().empty() && !choice.advance() && !choice.choose("Unknown"));
        auto replay=[&]() {
            CampaignCheckpoint slot;
            auto data=encodeCheckpoint(choice);
            assert(decodeCheckpoint(data,slot).empty() && slot.decisions && slot.transfers==transfer);
            CampaignRuntime restored;
            assert(restored.load(routes,resolve).empty() && restoreCheckpoint(slot,restored,rule).empty());
            assert(encodeCheckpoint(restored)==data && restored.next()==choice.next());
            return slot;
        };
        auto pending=replay();
        auto retry=choice;
        assert(retry.retry() && retry.history().empty() && retry.options().empty());
        assert(retry.finish(routes.entry,"Timeout",3,-1,7,funds) && !retry.choose("Defend"));
        assert(retry.next()=="IndustrialExpansion");
        assert(choice.choose("sUPPLy") && !choice.choose("Defend") && !choice.choose("Supply"));
        assert(choice.history().size()==1 && choice.history()[0].choice=="Supply");
        auto selected=replay();
        pending.history[0].choice="Supply"; rejected(pending,routes);
        selected.history[0].choice="Missing"; rejected(selected,routes);
        selected.history[0].choice.clear(); rejected(selected,routes);
        wrong=routes; wrong.links.back().label="Translated"; std::reverse(wrong.links.begin(),wrong.links.end());
        assert(campaignLayout(wrong)==campaignLayout(routes));
        wrong.links[0].choice="Build"; rejected(replay(),wrong);
        assert(choice.advance() && choice.current()=="IndustrialExpansion" && !choice.advance());
        assert(choice.retry() && !choice.choose("Defend") && replay().history.size()==1);
        if (transfer) assert(choice.incoming()->at("west").metal==75);
        assert(choice.finish(choice.current(),"IndustryOnline",4,7,7,funds));
        assert(replay().history.size()==2 && choice.advance() && choice.current()=="HoldTheLine");
    }
    CampaignDefinition convoy{1,"Convoy","Convoy","","A",{"A","B","C"}};
    convoy.metalCap=150;
    convoy.energyCap=60;
    convoy.seats={"West"};
    auto grant=campaignGrant(convoy,87,900);
    assert(grant.metal==87 && grant.energy==60);
    assert(campaignOpening(1950,grant.metal,2000)==2000);
    assert(campaignOpening(300,grant.energy,1000)==360);
    CampaignRuntime trip;
    auto invalidPolicy=convoy;
    invalidPolicy.energyCap=-1;
    assert(!trip.load(invalidPolicy,resolve).empty());
    invalidPolicy=convoy; invalidPolicy.seats.push_back("WEST");
    assert(!trip.load(invalidPolicy,resolve).empty());
    assert(trip.load(convoy,resolve).empty() && trip.start("A") && !trip.incoming());
    assert(!trip.finish("A","Captured",2,7,7));
    assert(!trip.finish("A","Captured",2,7,7,{{"east",grant}}));
    assert(!trip.finish("A","Captured",2,7,7,{{"west",{151,2}}}));
    assert(trip.finish("A","Captured",2,7,7,{{"west",grant}}));
    assert(!trip.finish("A","Captured",3,7,7,{{"west",grant}}));
    SimulationState travel;
    assert(travel.model.configure(20,prototypeTypes()));
    travel.campaign=trip;
    auto savedTrip=::roundTrip(travel);
    assert(savedTrip.campaign.advance() && savedTrip.campaign.incoming()->at("west").metal==87);
    CampaignCheckpoint carry;
    assert(decodeCheckpoint(encodeCheckpoint(trip),carry).empty() && carry.transfers);
    auto expanded=convoy;
    expanded.resources[17]={"Parts",80,100,30};
    CampaignRuntime migrated;
    assert(migrated.load(expanded,resolve).empty() && restoreCheckpoint(carry,migrated,rule).empty());
    assert(migrated.advance() && migrated.incoming()->at("west").extra.at(17)==0);
    assert(migrated.incoming()->at("west").metal==87);
    CampaignRuntime freight;
    assert(freight.load(expanded,resolve).empty() && freight.start("A"));
    auto shipment=campaignGrant(expanded,{{1,90},{2,70},{17,80}});
    assert(shipment.extra.at(17)==30 && campaignOpening(80,30,100)==100);
    assert(freight.finish("A","Captured",2,7,7,{{"west",shipment}}));
    auto bytes4=encodeCheckpoint(freight);
    CampaignCheckpoint keyed;
    assert(bytes4.find("RTSCampaign 4 ")==0 && decodeCheckpoint(bytes4,keyed).empty());
    CampaignRuntime fresh;
    assert(fresh.load(expanded,resolve).empty() && restoreCheckpoint(keyed,fresh,rule).empty() && fresh.advance());
    assert(fresh.incoming()->at("west").extra.at(17)==30);
    travel.campaign=fresh;
    assert(SimulationArchive::versionFor(travel)==5);
    assert(::roundTrip(travel).campaign.incoming()->at("west").extra.at(17)==30);
    keyed.history[0].grants.at("west").extra[17]=31;
    rejected(keyed,expanded);
    auto forged=carry;
    forged.history.front().grants.at("west").energy=61;
    rejected(forged,convoy);
    invalidPolicy=convoy; invalidPolicy.metalCap=155;
    rejected(carry,invalidPolicy);
    CampaignRuntime resumed;
    assert(resumed.load(convoy,resolve).empty() && restoreCheckpoint(carry,resumed,rule).empty());
    assert(resumed.advance() && resumed.incoming()->at("west").metal==87);
    assert(resumed.finish("B","Lost",5,-1,9,{{"west",{1,2}}}) && resumed.retry());
    assert(resumed.incoming()->at("west").metal==87 && resumed.history().size()==1);
    assert(resumed.retry() && resumed.incoming()->at("west").energy==60);
    assert(resumed.finish("B","Captured",5,9,9,{{"west",{4,5}}}) && resumed.advance());
    assert(resumed.incoming()->at("west").metal==4 && resumed.incoming()->at("west").energy==5);
    convoy.seats.push_back("east");
    assert(validGrants(convoy,{{"west",grant},{"east",{2,3}}}));
    assert(!validGrants(convoy,{{"west",grant}}));
    std::puts("RTS carryover tests passed");
    std::puts("RTS checkpoint tests passed");
}

static void lobbyTests() {
    using namespace rts;
    Lobby room;
    auto act=[&](int id,int action){return room.apply(id,room.revision,action,3);};
    assert(!room.join(-1) && room.join(4) && !room.join(4));
    assert(room.leader==4 && !act(4,Lobby::Start));
    assert(act(4,Lobby::Observers) && !room.join(5,true));
    assert(room.join(5) && !room.join(6) && !act(5,Lobby::Observers));
    assert(act(4,Lobby::Observers) && room.join(6));
    assert(!act(6,Lobby::Ready) && !act(6,Lobby::Start) && !act(4,Lobby::Observers));
    assert(!act(5,Lobby::Map) && !act(4,Lobby::East) && !act(4,255));
    assert(act(4,Lobby::Ready) && act(5,Lobby::Ready) && room.approved());
    const int old=room.revision;
    assert(act(5,Lobby::East) && !room.approved() && !room.seats[0].ready);
    assert(!room.apply(4,old,Lobby::Ready,3));
    assert(act(4,Lobby::Swap) && room.side(4)==1 && room.seats[0].faction==1);
    assert(act(4,Lobby::Map) && act(4,Lobby::Teams) && act(4,Lobby::Fog));
    assert(act(5,Lobby::Role) && room.side(5)<0 && act(6,Lobby::Role) && room.side(6)==0);
    assert(act(6,Lobby::Ready) && act(4,Lobby::Ready));
    room.leave(4);
    assert(room.leader==6 && !room.approved() && act(5,Lobby::Role));
    assert(act(5,Lobby::Ready) && act(6,Lobby::Ready) && !act(5,Lobby::Start));
    assert(act(5,Lobby::Wait) && !act(6,Lobby::Start) && act(5,Lobby::Ready));
    Faction faction{"Demo","Demo"};
    Model game;
    assert(room.prepare(game,faction,faction) && game.time()==1 && game.state().size()==16);
    assert(game.state().at(1).owner==6 && game.state().at(9).owner==5 && !game.sight(6));
    assert(game.diplomacy().between(6,5)==Relation::Neutral && !game.clearFor(5,{0,0,0}));
    assert(act(6,Lobby::Start) && !act(6,Lobby::Start) && !act(6,Lobby::Map) && !room.join(88));
    Lobby locked;
    locked.open=false;
    locked.reserved=true;
    assert(locked.join(2) && locked.join(1) && !locked.join(3) && locked.side(1)==0);
    assert(!locked.allowed(1,Lobby::Role) && !locked.allowed(2,Lobby::Swap));
    assert(locked.apply(1,locked.revision,Lobby::Ready,3));
    locked.leave(2);
    assert(!locked.seats[0].ready && locked.join(2) && locked.side(2)==1);
    for (int id:{1,2}) assert(locked.apply(id,locked.revision,Lobby::Ready,3));
    Model fog;
    assert(locked.prepare(fog,faction,faction) && fog.sight(1) && !fog.sight(1)->live.count(12));
    Faction invalid=faction;
    invalid.starters.clear();
    Model failed;
    assert(!locked.prepare(failed,invalid,faction) && !locked.started);
    std::puts("RTS lobby tests passed");
}

static void reconnectionTests() {
    using namespace rts;
    const std::string a(64,'A'),b(64,'B');
    PlayerSessions sessions;
    Participants owners;
    assert(sessions.configure({a,b},{"West","East"}));
    assert(!sessions.reconnectVerified(a,"unknown",owners));
    assert(sessions.bindVerified(a,"first") && sessions.bindVerified(b,"other"));
    assert(owners.assign(1,"West") && owners.assign(2,"East"));
    assert(!sessions.reconnectVerified(a,"concurrent",owners));
    Model game;
    assert(game.configure(20,prototypeTypes()) && configureNativeEconomy(game.economy()));
    assert(game.economy().open(1) && game.setPaused(true));
    assert(game.submit({Action::Spawn,1,1,0}) && game.step());
    assert(game.submit({Action::Move,1,0,1,{{2000,0,0},{}}}) && game.step() && game.route(1));
    assert(game.submitTrade(1,5,3,false));
    const auto paused=game.diagnosticHash();
    assert(sessions.disconnect(a,"first",17));
    Participants wrong;
    assert(wrong.assign(1,"East"));
    assert(!sessions.reconnectVerified(a,"replacement",wrong));
    assert(!sessions.reconnectVerified(b,"replacement",owners));
    assert(!sessions.reconnectVerified(a,"other",owners));
    assert(!sessions.reconnectVerified(a,"first",owners));
    assert(!sessions.reconnectVerified(a,"",owners));
    assert(game.diagnosticHash()==paused);
    auto uninterrupted=game;
    for (int i=0;i<4;++i) assert(game.step() && uninterrupted.step());
    const auto* restored=sessions.reconnectVerified(a,"second",owners);
    assert(restored && restored->owner==1 && restored->seat=="West" && restored->lastRequest==17);
    assert(!sessions.disconnect(a,"first",200) && restored->connected && restored->lastRequest==17);
    assert(game.route(1) && game.state().size()==1 && game.diagnosticHash()==uninterrupted.diagnosticHash());
    assert(!game.submitTrade(1,5,3,false) && game.submitTrade(1,5,4,true));
    assert(sessions.disconnect(a,"second",19));
    assert(sessions.reconnectVerified(a,"third",owners)->lastRequest==19);
    std::puts("RTS reconnection tests passed");
}

static void sessionTests() {
    using namespace rts;
    const std::string a(64,'A'),b(64,'B'),c(64,'C');
    PlayerSessions sessions;
    assert(!sessions.configure({},{}));
    assert(!sessions.configure({a,a},{"West","East"}));
    assert(!sessions.configure({a,b},{"West","West"}));
    assert(!sessions.configure({a,b},{"West"}));
    assert(!sessions.configure({"invalid"},{"East"}));
    assert(!sessions.configure({a},{"Observer"}));
    assert(sessions.configure({a,b},{"West","East"}));
    assert(!sessions.configure({c},{"South"}));
    assert(!sessions.bindVerified(c,"other") && !sessions.bindVerified(b,""));
    const auto* east=sessions.bindVerified(b,"connection1");
    assert(east && east->owner==2 && east->seat=="East" && east->connected);
    assert(!sessions.bindVerified(b,"connection2") && !sessions.bindVerified(a,"connection1"));
    const auto* west=sessions.bindVerified(a,"connection2");
    assert(west && west->owner==1 && west->seat=="West");
    assert(!sessions.disconnect(b,"connection2") && east->connected);
    assert(sessions.disconnect(b,"connection1") && !east->connected);
    assert(!sessions.disconnect(b,"connection1") && !sessions.bindVerified(b,"new"));
    assert(sessions.lookup(b)->owner==2 && west->connected);
    PlayerSessions next;
    assert(next.configure({b},{"West"}) && next.bindVerified(b,"fresh")->owner==1);
    std::puts("RTS player session tests passed");
}

static void runtimeContractTests() {
    using namespace rts;
    assert(runtimeVersion.archiveWire()==65793 && runtimeVersion.wire()==327937 && !runtimeVersion.mismatch({1,5,1}));
    assert(std::string(runtimeVersion.mismatch({2,5,1}))=="simulation");
    assert(std::string(runtimeVersion.mismatch({1,4,1}))=="protocol");
    assert(std::string(runtimeVersion.mismatch({1,5,0}))=="content");
    Participants roster;
    const int first=roster.allocate(), second=roster.allocate();
    assert(first==1 && second==2 && roster.seatFor(second)=="Observer");
    assert(roster.assign(first,"West") && roster.assign(first,"West"));
    assert(!roster.assign(first,"East") && !roster.assign(second,"West"));
    assert(roster.assign(second,"East") && roster.seatFor(first)=="West");
    assert(roster.assign(std::numeric_limits<int>::max(),"Computer"));
    assert(roster.allocate()==3 && !roster.assign(-1,"Invalid"));

    Model game;
    assert(game.phase()==Phase::Uninitialized && !game.beginCapture() && !game.endCapture());
    assert(!game.setPaused(true) && !game.shutdown() && !game.configure(0,prototypeTypes()));
    assert(game.configure(20,prototypeTypes()) && configureNativeEconomy(game.economy()));
    assert(game.economy().open(first) && game.phase()==Phase::Running);
    const Command spawn{Action::Spawn,first,1,0};
    assert(game.submit(spawn) && game.submitTrade(first,5,1,false));
    assert(!game.submitTrade(first,5,1,false) && game.lastSequence()==2);
    assert(game.damage(1,10) && game.commandStamp(0).sequence==1 && game.commandStamp(1).sequence==3);
    assert(game.commandStamp(1).admitted==0 && game.commandStamp(1).execution==1);
    assert(game.setPaused(true) && game.phase()==Phase::Paused);
    auto copy=game;
    const auto before=game.diagnosticHash();
    assert(game.beginCapture() && game.phase()==Phase::Saving && !game.beginCapture());
    assert(!game.setPaused(false) && !game.submit(spawn) && !game.submitTrade(first,5,2,true));
    assert(!game.step() && !game.shutdown() && !game.damage(1,1));
    game.advance(3);
    assert(game.endCapture() && game.phase()==Phase::Paused && game.diagnosticHash()==before);
    assert(game.step() && game.state().at(1).health==90 && game.processedSequence()==3);
    assert(game.diagnosticHash()!=copy.diagnosticHash() && copy.step());
    assert(game.diagnosticHash()==copy.diagnosticHash() && !game.commandStamp(0).sequence);
    game.drain();
    assert(game.diagnosticHash()==copy.diagnosticHash());
    assert(copy.economy().adjust(first,1,1) && copy.diagnosticHash()!=game.diagnosticHash());
    copy=game;
    assert(game.submit({Action::Move,first,0,1,{{100,0,0},{}}}));
    assert(copy.submit({Action::Move,first,0,1,{{200,0,0},{}}}));
    assert(game.diagnosticHash()!=copy.diagnosticHash() && game.step() && copy.step());
    assert(game.diagnosticHash()!=copy.diagnosticHash());
    assert(game.submit({Action::Destroy,first,0,1}) && game.submit(spawn) && game.step());
    assert(!game.state().count(1) && game.state().count(2) && game.nextEntityId()==3);
    assert(game.setPaused(false) && game.beginCapture() && game.endCapture() && game.phase()==Phase::Running);
    assert(game.shutdown() && game.phase()==Phase::Shutdown && !game.submit(spawn) && !game.shutdown());
    const auto last=game.time();
    game.advance(1);
    assert(game.time()==last && !game.setPaused(true) && !game.step() && !game.beginCapture());
    std::puts("RTS runtime contract tests passed");
}

static void trafficIndexTests() {
    using namespace rts;
    // Extra remote movers trigger the indexed path without affecting the local encounter.
    Model small,large;
    for (Model* m:{&small,&large}) {
        auto types=referenceTypes();
        for (auto& type:types) if (type.key==3) type.speed=6000;
        assert(m->configure(20,types) && m->bindNavigation({5,600,90,2}));
        m->setPaused(true);
        auto spawn=[&](int owner,int key,double x,double y) {
            assert(m->submit({Action::SpawnAt,owner,key,0,{{x,y,0},{}}}));
        };
        spawn(1,3,0,-300);
        spawn(1,3,-300,0);
        spawn(1,3,400,60);
        spawn(1,3,400,-60); // higher ID, earlier row
        spawn(1,3,100,-90);
        spawn(2,3,-200,0);
        spawn(1,5,-100,0);
        if (m==&large)
            for (int i=0;i<20;++i) spawn(1,3,10000+i*300.,-15000);
        assert(m->step());
        m->drain();
        auto move=[&](Id id,double x,double y) {
            assert(m->submit({Action::Move,1,0,id,{{x,y,0},{}}}));
        };
        move(1,0,1500);
        move(2,1700,0);
        move(5,950,-90);
        if (m==&large) for (Id i=0;i<20;++i) move(i+8,10000+i*300.,35000);
    }
    for (int step=0;step<70;++step) {
        assert(small.step() && large.step());
        if (!step) assert(large.state().at(2).transform.position.x==-300); // 1 entered its path
        auto a=small.drain(),b=large.drain();
        b.erase(std::remove_if(b.begin(),b.end(),[](const auto& event){return event.id>7;}),b.end());
        assert(a.size()==b.size());
        for (size_t i=0;i<a.size();++i)
            assert(a[i].id==b[i].id && a[i].result==b[i].result && a[i].tick==b[i].tick);
        for (Id id=1;id<=7;++id) {
            const auto p=small.state().at(id).transform.position,q=large.state().at(id).transform.position;
            assert(p.x==q.x && p.y==q.y && p.z==q.z);
            const auto *left=small.route(id),*right=large.route(id);
            assert(bool(left)==bool(right));
            if (!left) continue;
            assert(left->size()==right->size());
            for (size_t j=0;j<left->size();++j) {
                const auto& l=left->at(j);
                const auto& r=right->at(j);
                assert(l.destination==r.destination && pathLength(l.position,r.position)==0);
            }
        }
    }
    std::puts("RTS indexed traffic tests passed");
}

static void largeScaleTests() {
    using namespace rts;
    SimulationState seed;
    seed.matchId="Scale";
    assert(seed.participants.assign(seed.participants.allocate(),"West"));
    auto& m=seed.model;
    assert(m.configure(20,referenceTypes()) && m.bindNavigation({5,600,90,4}) && m.setPaused(true));
    for (int i=0;i<1024;++i)
        assert(m.submit({Action::SpawnAt,1,3,0,{{(i%32-16)*256.,(i/32-16)*256.,0},{}}}));
    assert(m.step() && m.drain().size()==1024);
    for (int i=0;i<1024;++i)
        assert(m.submit({Action::Move,1,0,Id(i+1),{{(i%32-16)*256.+700.,(i/32-16)*256.,0},{}}}));
    assert(!m.submit({Action::Stop,1,0,1}) && m.lastSequence()==2048);
    for (int tick=0;tick<14;++tick) {
        assert(m.step());
        m.drain();
    }
    // The next step crosses cell boundaries. A restored world must rebuild
    // its index from live positions and agree through arrival.
    auto restored=roundTrip(seed);
    for (int tick=14;tick<40;++tick) {
        assert(m.step() && restored.model.step());
        assert(m.diagnosticHash()==restored.model.diagnosticHash());
        assert(m.drain().size()==restored.model.drain().size());
    }
    for (Id id=1;id<=1024;++id) assert(!m.route(id));

    // A single very long diagonal segment must still hit an intervening blocker.
    Model sweep;
    auto types=referenceTypes();
    for (auto& type:types) if (type.key==3) type.speed=200000;
    assert(sweep.configure(20,types) && sweep.bindNavigation({5,600,90,4}) && sweep.setPaused(true));
    for (int i=0;i<16;++i) {
        const double y=-3000.+i*300.;
        assert(sweep.submit({Action::SpawnAt,1,3,0,{{-3000,y,0},{}}}));
        assert(sweep.submit({Action::Move,1,0,Id(i+1),{{3000,y+6000,0},{}}}));
    }
    assert(sweep.submit({Action::SpawnAt,1,3,0,{{0,0,0},{}}}) && sweep.step());
    assert(sweep.state().at(1).transform.position.x==-3000 && sweep.route(1));
    assert(sweep.state().at(2).transform.position.x==3000 && !sweep.route(2));
    std::puts("RTS large scale tests passed");
}

static void terrainTests() {
    using namespace rts;
    const Bounds box{{-2000,-2000,-500},{2000,2000,1500}};
    GroundSurface ground{8,8,500,50,5,5000,-2000,-2000,{}};
    assert(!ground.valid(box));
    // A ridge along the internal diagonal is invisible to grid-edge-only sampling.
    GroundSurface diagonal{1,1,500,50,5,3000,100,200,{200,0,0,200}};
    const Bounds shifted{{100,200,-50},{600,700,300}};
    assert(diagonal.valid(shifted));
    assert(!diagonal.clearSight({600,200,0},{100,700,0}));
    assert(!diagonal.clearSight({100,700,0},{600,200,0}));
    assert(diagonal.project({350,450,0}).z==200);
    assert(!diagonal.permits(0,0,50)); // two 40% components exceed 50% together
    diagonal.heights={0,250,0,250};
    assert(diagonal.permits(0,0,50) && !diagonal.permits(0,0,49));
    assert(diagonal.project({350,600,0}).z==125);
    assert(!diagonal.buildable({99,200,600,700}));
    diagonal.heights[0]=301;
    assert(!diagonal.valid(shifted));
    diagonal.heights[0]=0;
    diagonal.walkGrade=4;
    assert(!diagonal.valid(shifted));
    ground.heights.assign(81,0);
    ground.heights[4*9+4]=600;
    ground.heights[6*9+6]=150;
    assert(ground.valid(box) && ground.exclusions().size()==1);
    auto fragmented=ground;
    fragmented.columns=fragmented.rows=32;
    fragmented.heights.assign(33*33,0);
    for (int i=1;i<32;i+=4) for (int j=1;j<32;j+=4) fragmented.heights[i*33+j]=600;
    assert(fragmented.exclusions().size()==64);
    auto crowded=std::make_unique<Model>();
    assert(crowded->configure(20,{{1,0}},{{-2000,-2000,-500},{14000,14000,1500}}));
    assert(!crowded->bindSurface(fragmented,2) && !crowded->ground().enabled());
    assert(ground.project({0,0,0}).z==600 && ground.project({2000,2000,4}).z==0);
    assert(ground.project({250,125,0}).z==300);
    assert(!ground.permits(4,4,ground.walkGrade) && ground.permits(6,6,ground.walkGrade));
    assert(!ground.buildable({900,900,1100,1100}) && ground.buildable({-1500,900,-1300,1100}));
    assert(!ground.clearSight({0,-1200,0},{0,1200,0}));
    assert(ground.clearSight({0,-1200,600},{0,1200,600}));
    Vector3 pick;
    assert(ground.hit({0,0,1800},{0,0,-1},pick) && pick.z==600);
    assert(!ground.hit({0,0,1800},{0,0,1},pick));
    assert(!ground.hit({2001,0,1800},{0,0,-1},pick));
    assert(ground.hit({2000,2000,1800},{0,0,-1},pick) && pick.z==0);
    assert(ground.hit({0,-1500,900},{0,1,-.5},pick) && std::abs(pick.z-ground.project(pick).z)<1e-6);
    auto state=std::make_unique<SimulationState>();
    auto& m=state->model;
    assert(m.configure(20,{{1,0}},box) && m.bindSurface(ground,2));
    assert(!m.bindSurface(ground,2));
    SimulationState quiet;
    assert(quiet.model.configure(20,{{1,0}},box,{},0,0,0,{false,false,false}));
    assert(quiet.model.bindSurface(ground,2) && SimulationArchive::versionFor(quiet.model)==4);
    assert(!roundTrip(quiet).model.systems().combat);
    m.setPaused(true);
    m.submit({Action::SpawnAt,1,1,0,{{0,-1200,200},{}}});
    m.submit({Action::SpawnAt,2,1,0,{{0,1200,0},{}}});
    m.submit({Action::SpawnAt,1,1,0,{{0,0,0},{}}});
    assert(m.step() && m.state().size()==2 && m.state().at(1).transform.position.z==0);
    assert(!m.sight(1)->live.count(2));
    m.submit({Action::Move,1,0,1,{{0,1200,0},{}}});
    assert(m.step() && m.route(1) && m.route(1)->size()>1);
    for (int i=0;i<140;++i) assert(m.step());
    assert(!m.route(1) && m.sight(1)->live.count(2));
    m.submit({Action::Move,1,0,1,{{1000,1000,0},{}}});
    for (int i=0;i<55;++i) {
        assert(m.step());
        const auto location=m.state().at(1).transform.position;
        assert(location.z==ground.project(location).z);
    }
    assert(m.state().at(1).transform.position.z==150);
    state->matchId="Hill";
    SimulationArchive::Bytes bytes;
    const auto content=SimulationArchive::content(*state);
    assert(SimulationArchive::capture(*state,bytes));
    auto restored=std::make_unique<SimulationState>();
    assert(SimulationArchive::restore(bytes,content,*restored));
    assert(restored->model.ground().heights==ground.heights);
    ground.heights[0]=1;
    Model other;
    assert(other.configure(20,{{1,0}},box) && other.bindSurface(ground,2));
    restored->model=std::move(other);
    assert(!SimulationArchive::restore(bytes,SimulationArchive::content(*restored),*state));
    std::puts("RTS terrain tests passed");
}

static void interfaceTests() {
    using namespace rts::hud;
    for (int total:{0,1,2,3,4,6,14,15}) {
        const ResourcePage first(total,0),last(total,-1);
        assert(first.first==0 && last.end==total && ResourcePage(total,last.index+1).index==0);
        int visited=0;
        for (int i=0;i<first.count;++i) {
            ResourcePage page(total,i);
            assert(page.first==visited && page.end-page.first<=3);
            visited=page.end;
        }
        assert(visited==total);
    }
    for (bool compact:{true,false}) {
        const Layout layout(1024,768,compact);
        const auto hit=[&](int x,int y){return ResourcePage::hit(layout,layout.left+x*layout.scale,layout.top+y*layout.scale);};
        assert(hit(312,25)==-1 && hit(1055,25)==1 && hit(500,25)==0 && hit(312,50)==0);
    }
    Panel panel;
    panel.locked=false;
    panel.selection={11};
    panel.buttons[1]={Action::Next,11,22};
    panel.buttons[4]={Action::Train,11};
    panel.buttons[9]={Action::Clear};
    assert(panel.slotForRow(0)==1 && panel.slotForRow(1)==4 && panel.slotForRow(2)==9);
    assert(panel.slotForRow(3)==-1 && panel.slotForRow(-1)==-1);
    auto changed=panel;
    changed.buttons[4].enabled=false;
    assert(!changed.allows(4,panel) && !panel.allows(4,changed) && !changed.allows(4,changed));
    changed.locked=true;
    assert(changed.slotForRow(0)==-1);
    std::puts("RTS dynamic interface tests passed");
}

static void commandPanelTests() {
    interfaceTests();
    using namespace rts;
    using A=hud::Action;
    for (auto [w,h]:std::array<std::pair<int,int>,4>{{{960,540},{1280,720},{1024,768},{2560,1080}}}) {
        for (bool compact:{false,true}) {
            const hud::Layout layout(w,h,compact);
            assert(layout.hit(w/2.,h/2.)==-1);
            for (int i=0;i<hud::Layout::count;++i) {
                const auto rect=hud::Layout::button(i);
                const double x=layout.left+(rect.x+rect.w/2)*layout.scale;
                const double y=layout.bottom+(rect.y+rect.h/2)*layout.scale;
                assert(x>0 && y>0 && x<w && y<h && layout.hit(x,y)==i);
                assert(!rect.contains(rect.x+rect.w,rect.y));
            }
        }
    }
    std::map<Id,Entity> units;
    auto add=[&](Id id,int owner,int key) {
        auto& unit=units[id];
        unit.owner=owner;
        unit.key=key;
    };
    add(1,1,5); add(2,1,5); add(3,2,5); add(4,3,5); add(5,2,5);
    const auto types=prototypeTypes();
    auto panel=[&](SelectionIds selected,Id target=0,bool live=true,bool preview=false) {
        const Definition* type=nullptr;
        if (selected.size()==1 && units.count(*selected.begin()))
            for (const auto& item:types) if (item.key==units.at(*selected.begin()).key) type=&item;
        return hud::describe(units,selected,type,target,live,preview,preview,
            [](const Entity& e){return e.owner==1;},[](int,int b){return b==2;});
    };
    const auto idle=panel({});
    assert(idle.buttons[1].object==1 && idle.buttons[0].object==2 && !idle.allows(3,idle));
    const auto first=panel({1});
    assert(first.target==3 && first.buttons[2].object==5 && first.buttons[3].action==A::Attack);
    assert(first.allows(3,first) && !first.allows(-1,first) && !first.allows(10,first));
    assert(!panel({2}).allows(3,first) && !panel({1},5).allows(3,first));
    assert(!panel({3}).allows(3,first) && !panel({1},0,false).allows(3,first));
    units.erase(3);
    assert(!panel({1}).allows(3,first) && panel({1}).target==5);
    units.erase(5);
    assert(!panel({1}).target && !panel({1,4}).allows(4,panel({1,4})));
    assert(panel({1,2}).buttons[4].action==A::Move);
    add(6,1,3); add(7,0,6); add(8,1,8);
    units[8].harvest.storage=true;
    units[7].harvest.depositKey=1;
    units[7].harvest.remaining=10;
    assert(panel({6}).buttons[3].action==A::Gather && panel({6}).buttons[5].action==A::Preview);
    units[7].harvest.remaining=0;
    assert(!panel({6}).target);
    units[6].harvest.cargo=5;
    assert(panel({6}).buttons[3].action==A::Deliver);
    assert(panel({6},0,true,true).buttons[5].action==A::Confirm);
    add(9,1,4);
    units[9].site.builder=6;
    assert(panel({9}).buttons[4].action==A::CancelSite);
    units[9].site.builder=0;
    auto& queue=units[9].production;
    queue.product=5;
    const auto factory=panel({9});
    assert(factory.buttons[4].action==A::Train);
    queue.orders={1,2,3,4,5};
    const auto full=panel({9});
    assert(!full.allows(4,factory) && full.buttons[5].action==A::Refund);
    queue.orders.pop_back();
    assert(!panel({9}).allows(5,full));
    std::puts("RTS command HUD tests passed");
}

static void tacticalMapTests() {
    using namespace rts::hud;
    const rts::Bounds world{{-3000,-2000,10},{5000,2500,800}};
    for (int w:{640,960,1024,1920,3440,3840}) for (int h:{540,768,1080,2160})
    for (bool compact:{true,false}) for (int size:{140,224,280}) {
        Layout ui(w,h,compact);
        TacticalMap map(ui,size,world,{-4000,-1250,0},{4000,1250,0});
        assert(map.frame.y+map.frame.h<ui.bottom && map.frame.x+map.frame.w<=w);
        assert(!map.shows(-3001,0) && !map.shows(4001,0) && map.shows(-3000,1250));
        rts::Vector3 goal;
        assert(!map.point(map.frame.x+1,map.frame.y+1,goal));
        assert(!map.point(map.plot.x+map.plot.w*.5,map.plot.y-1,goal));
        assert(map.point(map.plot.x,map.plot.y,goal) && goal.x==-3000 && goal.y==1250 && goal.z==10);
        for (double x:{-2050.,0.,3170.}) for (double y:{-800.,0.,900.}) {
            assert(map.point(std::round(map.x(x)),std::round(map.y(y)),goal));
            assert(std::abs(goal.x-x)*map.scale<=.50001 && std::abs(goal.y-y)*map.scale<=.50001);
        }
        TacticalMap whole(ui,size,world,{},{},true);
        assert(whole.shows(5000,-2000) && whole.y(100)<whole.y(0));
        TacticalMap outside(ui,size,world,{5100,0,0},{6000,100,0});
        assert(!outside.point(0,0,goal) && !outside.shows(5100,0));
    }
    std::puts("RTS tactical map tests passed");
}

static void settingsTests() {
    using namespace rts::prefs;
    Values saved;
    assert(saved.valid() && saved.compact(true) && !saved.compact(false));
    for (int i=0;i<Count;++i) {
        Values draft=saved;
        for (int n=0;n<=(Values::high(i)-Values::low(i))/Values::step(i);++n) {
            draft.change(i,1);
            Values restored;
            assert(restored.decode(draft.encode()) && restored.data==draft.data);
        }
        assert(draft.data==saved.data);
        draft.change(i,-1);
        assert(draft.valid() && draft.data!=saved.data);
    }
    assert(saved.decode("1,75,1,0,0,2,1,1,150") && !saved.compact(true));
    const auto prior=saved.data;
    for (auto bad:{"","1,100","2,100,0,0,1,0,0,1,100","1,60,1,0,0,2,1,1,150",
                  "1,75,1,0,0,3,1,1,150","1,75,1,0,0,2,1,1,150,","1,75,1,0,0,2,1,1,999999999"})
        assert(!saved.decode(bad) && saved.data==prior);
    for (int w:{640,1024,1920,3440}) for (int h:{480,720,1080}) {
        Panel menu(w,h);
        auto hit=[&](double x,double y){return menu.hit(menu.left+x*menu.scale,menu.top+y*menu.scale);};
        assert(menu.left>=0 && menu.top>=0);
        for (int i=0;i<Count;++i) assert(hit(250,100+i*44)==i);
        assert(hit(300,520)==-1 && hit(150,520)==Panel::cancel && hit(350,520)==Panel::save);
        assert(hit(150,460)==Panel::standard && hit(350,460)==Panel::comfort);
    }
    std::puts("RTS settings tests passed");
}

static void endpointTests() {
    using namespace rts::network;
    for (auto value:{"localhost","127.0.0.1","192.168.1.20","10.0.0.2"}) assert(address(value));
    for (auto value:{"","0.0.0.0","255.255.255.255","224.0.0.1","192.168.1","1.2.3.4.",
                     "1.2.3.04","1.2.3.256","1.2.3.4?listen","1.2.3.4:7777","localhost/path",
                     "1.2.3.4#test","1.2..4","-1.2.3.4"}) assert(!address(value));
    assert(port("1")==1 && port("7777")==7777 && port("65535")==65535);
    for (auto value:{"","-1","0"," 7777","65536","1?RTSObserve","007","12345678"}) assert(!port(value));
    std::puts("RTS multiplayer endpoint tests passed");
}

static void resourceCatalogTests() {
    using namespace rts;
    for (int count:{1,2,6,15}) {
        std::vector<Resource> rows;
        Price price{102,{}};
        for (int i=1;i<=count;++i) {
            rows.push_back({i,i==count?i:500,1000});
            price.costs.push_back({i,i});
        }
        SimulationState source;
        auto& game=source.model;
        assert(game.configure(20,{{102,0}}) && game.setPaused(true));
        assert(game.economy().configure(rows,{price}) && game.economy().open(7) && game.economy().open(8));
        assert(game.submitTrade(7,102,1,false) && !game.submitTrade(7,102,1,false));
        auto pending=roundTrip(source);
        assert(pending.model.step() && game.step());
        assert(game.diagnosticHash()==pending.model.diagnosticHash());
        const auto wallet=*game.economy().find(7);
        assert(game.submitTrade(7,102,2,false) && game.step());
        assert(game.economy().find(7)->available==wallet.available && game.economy().find(7)->held==wallet.held);
        auto restored=roundTrip(source);
        for (int i=1;i<=count;++i) {
            assert(restored.model.economy().find(7)->held.at(i)==i);
            assert(restored.model.economy().find(8)->held.at(i)==0);
        }
        assert(restored.model.submitTrade(7,102,3,true) && restored.model.step());
        assert(restored.model.economy().find(7)->available==game.economy().opening());
        std::reverse(rows.begin(),rows.end());
        std::reverse(price.costs.begin(),price.costs.end());
        SimulationState reordered;
        assert(reordered.model.configure(20,{{102,0}}) && reordered.model.economy().configure(rows,{price}));
        assert(SimulationArchive::content(source)==SimulationArchive::content(reordered));
    }
    std::puts("RTS resource catalog tests passed");
}

static void systemPolicyTests() {
    using namespace rts;
    SimulationState quiet,legacy;
    auto& model=quiet.model;
    const auto types=prototypeTypes();
    auto start=[&](SystemPolicy policy) { return model.configure(20,types,{}, {},0,0,0,policy); };
    assert(!start({false,true,false}) && !start({false,false,true}));
    assert(start({false,false,false}) && !start({}));
    assert(legacy.model.configure(20,types));
    assert(model.diagnosticHash()!=legacy.model.diagnosticHash());
    assert(SimulationArchive::content(quiet)!=SimulationArchive::content(legacy));
    assert(quiet.participants.assign(1,"West") && model.setPaused(true));
    assert(model.submit({Action::Spawn,1,5,0}));
    assert(model.submit({Action::SpawnAt,2,3,0,{{800,0,0},{}}}) && model.step());
    const auto sequence=model.lastSequence();
    assert(!model.submit({Action::Attack,1,0,1,{},false,1,2}) && !model.damage(2,10));
    assert(!model.requestAbility(1,1,"Shot",2));
    assert(model.lastSequence()==sequence && !model.queued());
    assert(model.submit({Action::Move,1,0,1,{{0,1200,0},{}}}) && model.step());
    assert(model.route(1) && !model.state().at(1).attackTarget);
    auto loaded=roundTrip(quiet);
    assert(SimulationArchive::versionFor(loaded.model)==3 && !loaded.model.damage(2,5));
    SimulationArchive::Bytes bytes;
    assert(SimulationArchive::capture(quiet,bytes));
    assert(!SimulationArchive::restore(bytes,SimulationArchive::content(legacy),loaded));
    CommandHistory journal;
    assert(journal.begin(quiet,"Entry"));
    assert(!model.submit({Action::Attack,1,0,1,{},false,1,2}));
    journal.beforeTick(model);
    assert(model.step());
    journal.afterTick(model,quiet.mission);
    assert(journal.exportBytes(bytes));
    ReplayViewer viewer;
    assert(legacy.participants.assign(1,"West"));
    assert(!viewer.open(bytes,"Entry",legacy,1));
    assert(viewer.open(bytes,"Entry",quiet,1) && viewer.seek(model.time()));

    Model manual;
    assert(manual.configure(20,referenceTypes(),{}, {},0,2,headquarters,{true,true,false}));
    assert(configureNativeEconomy(manual.economy()));
    Faction side;
    side.id=side.title="Patrol";
    side.starters={3,3,5};
    assert(side.assign(manual,7) && side.assign(manual,2) && manual.bindTeams({"A","B"},7,2,true));
    assert(manual.bindSight({1400,1000,40,false},7,2));
    assert(!manual.bindAI({"Sentinel",10,1,5000,{{0,900,0}}},2));
    std::puts("RTS system policy tests passed");
}

static void compositionTests() {
    using namespace rts;
    Definition rig{407,0};
    rig.attributes={100,45,5,3,0,9,10,700};
    Definition forge{301,0};
    forge.spatial.stationary=true;
    forge.attributes={600,0,0,0,407,9,10,700};
    forge.productionTicks=8;
    Model m;
    assert(!m.configure(20,{forge}));
    assert(m.configure(20,{forge,rig}));
    assert(m.economy().configure({{1,500,2000}},{{407,{{1,50}}}}));
    assert(m.economy().open(1));
    m.setPaused(true);
    assert(m.submit({Action::Spawn,1,301,0}));
    m.step();
    assert(m.submit({Action::Produce,1,0,1}));
    for (int i=0;i<8;++i) m.step();
    assert(m.state().at(2).key==407 && m.economy().find(1)->available.at(1)==450);
    for (auto capability:{Capability::Move,Capability::Build,Capability::Gather,Capability::Attack})
        assert(m.definition(407)->supports(capability));
    assert(!m.definition(407)->supports(Capability::Produce));
    std::puts("RTS entity composition tests passed");
}

static void orderRuleTests() {
    using namespace rts;
    std::set<Action> verbs;
    for (const auto& rule:orderRules) {
        assert(verbs.insert(rule.action).second && orderRule(rule.verb)==&rule && orderRule(rule.action)==&rule);
        const bool needsId=rule.target==OrderTarget::Entity || rule.target==OrderTarget::QueueItem;
        Command c{rule.action,1,rule.action==Action::Build ? 11 : 0,1};
        c.source=needsId ? 2 : 0;
        assert(rule.valid(c));
        c.source=needsId ? 0 : 2;
        assert(!rule.valid(c));
        assert(!rule.validInput(needsId ? 2 : 0,{NAN,0,0}));
    }
    assert(verbs.size()==12 && !orderRule("Spawn") && !orderRule(Action::Destroy));
    std::vector<ScriptLine> code;
    assert(compileScript("RTSOrders 301\nRTSOrder Deploy\nRTSOrderAt Advance 900 400 0\nRTSOrderOn Engage 3",code).empty());
    assert(code.size()==4 && code[2].args[1]==400 && code[3].message=="Engage");
    for (auto text:{"RTSOrder Bad Id","RTSOrderAt Advance nan 0 0","RTSOrderOn Engage 0",
                    "RTSOrderOn Engage 1.2","RTSOrderAt Advance 1 2","RTSOrderOn Engage 1 extra"})
        assert(!compileScript(text,code).empty() && code.empty());

    // Feed the same goal through a planner decision and a direct order.
    AIPlanner planner;
    AIProfile patrol{"Patrol",10,1,5000,{{900,400,0}}};
    const auto intents=planner.decide(patrol,{{{1,{},false,false}},{}});
    assert(intents.size()==1 && !intents.front().target);
    const auto& intent=intents.front();
    Command ai{intent.target ? Action::Attack : Action::Move,1,0,intent.unit,{intent.destination,{}},false,0,intent.target};
    Command player{Action::Move,1,0,1,{{900,400,0},{}}};
    for (int key:{3,4}) {
        SimulationState source;
        auto& m=source.model;
        assert(m.configure(20,prototypeTypes()) && m.setPaused(true));
        assert(m.submit({Action::Spawn,1,key,0}) && m.step());
        m.drain();
        auto direct=m;
        CommandHistory history;
        assert(history.begin(source,"Field"));
        assert(m.submit(ai) && direct.submit(player));
        history.beforeTick(m);
        assert(m.step() && direct.step());
        history.afterTick(m,source.mission);
        const auto events=m.drain();
        assert(!events.empty() && events.front().result==(key==3 ? Result::Moving : Result::Restricted));
        assert(direct.drain().front().result==events.front().result && direct.diagnosticHash()==m.diagnosticHash());
        if (key==4) assert(!m.route(1) && m.state().at(1).transform.position.x==0);
        SimulationArchive::Bytes bytes;
        assert(history.exportBytes(bytes));
        auto replay=CommandHistory::verifyBytes(bytes,"Field",SimulationArchive::content(source));
        assert(replay.verified() && replay.actual==m.diagnosticHash());
        player.issuer=2;
        assert(direct.submit(player) && direct.step() && direct.drain().front().result==Result::Forbidden);
        player.issuer=1;
    }
    std::puts("RTS shared order rules tests passed");
}

static void conditionTests() {
    using namespace rts;
    using F=MatchFact;
    RuleBook book;
    book.rules["ready"]={false,{{F::Tick,0,3},{F::Available,1,100},{F::Owned,4,1}}};
    book.rules["permit"]={true,{{F::Researched,0,1,"tools"},{F::Owned,4,2}}};
    book.rules["win"]={false,{{F::Owned,5,1},{F::Researched,0,1,"tools"}}};
    book.rules["waiting"]={false,{{F::Researched,0,1,"tools",true}}};
    book.studies["tools"]={1,25,2,"ready"};
    book.production[5]="permit";
    book.victory="win";
    SimulationState state;
    auto& m=state.model;
    auto types=prototypeTypes();
    for (auto& type:types) if (type.key==4) type.productionTicks=2;
    assert(m.configure(20,types));
    assert(m.economy().configure({{1,100,500}},{{5,{{1,50}}}}));
    const auto legacy=SimulationArchive::content(state);
    const auto reject=[&](RuleBook bad) {
        assert(!m.bindRules(bad).empty() && m.ruleBook().empty() && SimulationArchive::content(state)==legacy);
    };
    auto bad=book;
    bad.rules["ready"].tests.resize(17);
    reject(bad);
    bad=book;
    bad.rules["ready"].tests[0].fact=static_cast<F>(100);
    reject(bad);
    bad=book;
    bad.production[4]="ready";
    reject(bad);
    bad=book;
    bad.studies["tools"].rule="win";
    reject(bad);
    bad=book;
    bad.rules["ready"].tests[1].minimum=501;
    reject(bad);
    assert(m.bindRules(book).empty() && SimulationArchive::content(state)!=legacy);
    assert(m.openCatalogPlayer(1) && m.openCatalogPlayer(2) && m.setPaused(true));
    assert(m.submit({Action::Spawn,1,4,0}) && m.submit({Action::SpawnAt,2,4,0,{{3000,0,0},{}}}));
    assert(m.startMatch(4) && m.step() && m.outcome().started);
    assert(!m.meets(1,"Ready") && m.meets(1,"waiting") && !m.meets(1,"unknown"));
    const Command train{Action::Produce,1,0,1};
    assert(m.requestResearch(1,"Tools") && m.submit(train) && m.step());
    assert(m.research(1)->active.empty() && m.state().at(1).production.orders.empty());
    assert(m.economy().find(1)->available.at(1)==100 && m.economy().find(1)->held.at(1)==0);
    assert(m.step() && m.meets(1,"READY"));
    assert(m.requestResearch(1,"TOOLS") && m.step() && !m.meets(1,"ready"));
    assert(m.requestResearch(1,"",true) && m.step() && m.meets(1,"ready"));
    assert(m.requestResearch(1,"Tools") && m.step());
    assert(SimulationArchive::versionFor(state)==9);
    auto resumed=roundTrip(state);
    SimulationArchive::Bytes bytes;
    assert(SimulationArchive::capture(state,bytes) && !SimulationArchive::restore(bytes,legacy,resumed));
    CommandHistory history;
    assert(history.begin(state,"Trial"));
    for (int i=0;i<3;++i) {
        if (i==1) {
            assert(m.meets(1,"permit") && !m.meets(1,"waiting") && !m.meets(2,"permit"));
            assert(m.submit(train) && resumed.model.submit(train));
        }
        history.beforeTick(m);
        assert(m.step() && resumed.model.step());
        history.afterTick(m,state.mission);
        assert(m.diagnosticHash()==resumed.model.diagnosticHash());
    }
    assert(m.outcome().winner==1 && m.outcome().rule=="win" && !m.step());
    assert(m.economy().find(1)->available.at(1)==25 && history.exportBytes(bytes));
    const auto verified=CommandHistory::verifyBytes(bytes,"Trial",SimulationArchive::content(state));
    assert(verified.verified() && verified.actual==m.diagnosticHash());

    SimulationState tie;
    auto& draw=tie.model;
    RuleBook clock;
    clock.rules["time"]={false,{{F::Tick,0,2}}};
    clock.victory="time";
    assert(draw.configure(20,types) && draw.bindRules(clock).empty() && draw.setPaused(true));
    assert(draw.submit({Action::Spawn,1,1,0}) && draw.submit({Action::Spawn,2,1,0}));
    assert(draw.startMatch(0) && draw.step());
    auto elimination=draw;
    assert(draw.step() && draw.outcome().ended==2 && draw.outcome().winner==-1 && draw.outcome().rule=="time");
    assert(elimination.submit({Action::Destroy,2,0,2}) && elimination.step());
    assert(elimination.outcome().winner==1 && elimination.outcome().rule.empty());
    std::puts("RTS condition tests passed");
}

static void scenarioTests() {
    using namespace rts;
    MissionDefinition source{"Outpost","Outpost","","/Engine/Maps/Entry",2,{
        {"West","Home",12,{0,500,0},false,{},{{1,250}},{{"Ore",6,{400,500,0},77}}},
        {"East","Enemy",12,{0,-500,0}}},true};
    std::vector<ScenarioSeat> seats{
        {"EAST","North",{2500,0,0},{2250,0,0},true},
        {"west","South",{-2500,0,0},{-2250,0,0},false}};
    MissionDefinition bound;
    assert(composeScenario(source,"/Deck",seats,{{12,4}},bound).empty());
    assert(bound.slots[0].camera.x==-2250 && bound.slots[1].passive && bound.slots[0].type==4);
    assert(bound.slots[0].additions[0].position.x==-2100 && source.slots[0].type==12);
    SimulationState state;
    auto& m=state.model;
    assert(m.configure(20,prototypeTypes()) && configureNativeEconomy(m.economy()));
    assert(state.mission.initialize(bound,m,bound.map).empty());
    assert(state.mission.admit(1,m) && !state.mission.waiting() && m.state().size()==3);
    assert(roundTrip(state).model.state().size()==3);
    auto bad=seats;
    bad[1].start="north";
    assert(!composeScenario(source,"/Bad",bad,{},bound).empty());
    bad[1]=seats[1];
    bad[1].slot="Unknown";
    assert(!composeScenario(source,"/Bad",bad,{},bound).empty());
    assert(!composeScenario(source,"/Bad",seats,{{9,1}},bound).empty() && bound.map=="/Deck");
    source.objectives={{"Ore","Metal","West",ObjectiveKind::Deliver,6},
                       {"Build","Build","West",ObjectiveKind::Construct,12}};
    seats[1].position={1,2,3};
    assert(composeScenario(source,"/Hill",seats,{{6,509},{12,301}},bound).empty());
    const auto& ore=bound.slots[0].additions[0];
    assert(ore.position.x==401 && ore.position.y==2 && ore.position.z==3 && ore.type==509);
    assert(bound.objectives[0].key==6 && bound.objectives[1].key==301);
    std::puts("RTS scenario composition tests passed");
}

static void catalogAITests() {
    using namespace rts;
    auto types=prototypeTypes();
    for (auto& type:types) {
        type.key+=800;
        if (type.attributes.productKey) {
            type.attributes.productKey+=800;
            type.productionTicks=4;
        }
        if (type.depositKey) type.depositKey+=36;
    }
    AIProfile profile{"Survey",2,4,5000,{{-1400,0,0}}};
    profile.wave=2;
    profile.factory={1800,900,0};
    profile.outpost={2300,900,0};
    profile.rally={1000,0,0};
    profile.research={"license"};
    MissionDefinition mission{"Bot","Bot","","/Map",2,{
        {"Home","WestBase",804,{-2000,0,0}},
        {"Opponent","EastBase",804,{2000,0,0},true,{}, {},
            {{"Miner",803,{1400,500,0}},{"Seam",806,{950,500,0}},
             {"Store",808,{1400,1000,0}},{"Guard",805,{1000,0,0}},{"Other",807,{1800,500,0}}}}},true};
    RuleBook book;
    book.rules["opening"]={false,{{MatchFact::Tick,0,8}}};
    book.rules["licensed"]={false,{{MatchFact::Researched,0,1,"license"}}};
    book.studies["license"]={37,5,3,"opening"};
    book.production[805]="licensed";
    SimulationState state;
    auto& m=state.model;
    assert(m.configure(20,types));
    assert(m.economy().configure({{37,0,200},{38,0,200}},{{805,{{37,30}}},{804,{{38,100}}}}));
    assert(m.bindRules(book).empty());
    auto invalid=profile;
    invalid.research={"missing"};
    assert(!m.bindCatalogAI(invalid,{600,600,0,false}));
    assert(!m.bindCatalogAI(profile,{0,600,0,false}));
    Model disabled;
    assert(disabled.configure(20,types,{}, {},160,0,0,{true,true,false}));
    invalid.research.clear();
    assert(!disabled.bindCatalogAI(invalid,{600,600,0,false}));
    assert(m.bindCatalogAI(profile,{600,600,10,false}));
    assert(state.mission.initialize(mission,m,mission.map).empty());
    assert(state.mission.admit(1,m) && m.setPaused(true));
    const auto bot=state.mission.owner(1);
    assert(!m.sight(bot)->live.count(1) && !m.sight(1)->live.count(2));
    assert(SimulationArchive::versionFor(state)==25);
    for (int i=0;i<4;++i) assert(m.step());
    assert(m.computerStats().attacks==0 && m.computerStats().training==0 && m.computerStats().studies==0);
    assert(m.state().at(3).harvest.source==4);
    auto restored=roundTrip(state);
    for (int i=0;i<160;++i) {
        assert(m.step() && restored.model.step());
        assert(m.diagnosticHash()==restored.model.diagnosticHash());
        if (!m.sight(bot)->live.count(1) && m.time()<50) assert(!m.computerStats().attacks);
    }
    const auto& stats=m.computerStats();
    assert(stats.gathers && stats.studies==1 && stats.training && stats.moves && stats.attacks && !stats.rejected);
    assert(m.research(bot)->completed.count("license"));
    std::puts("RTS catalog AI tests passed");
}

static void conversionTests() {
    using namespace rts;
    const std::vector<Resource> resources{{1,70,100},{2,80,100}};
    Conversions rates{{-41,{1,40,2,14,"exchange",1}}};
    SimulationState state;
    auto& game=state.model;
    assert(game.configure(20,{{102,0}}) && game.setPaused(true));
    auto& bank=game.economy();
    for (const Conversion& bad:std::vector<Conversion>{{1,1,3,1,"x",1},{1,101,2,1,"x",1},
              {1,1,1,1,"x",1},{1,1,2,0,"x",1},{1,1,2,1,"x",0}})
        assert(!bank.configure(resources,{},{{-41,bad}}));
    assert(bank.configure(resources,{{102,{{2,20}}}},rates));
    assert(bank.open(1) && bank.open(2,{{2,90}}));
    assert(!game.submitTrade(1,-40,1,false) && !game.submitTrade(1,-41,1,true));
    assert(game.submitTrade(1,-41,1,false) && !game.submitTrade(1,-41,1,false));
    assert(game.submitTrade(1,-41,2,false));
    assert(game.submitTrade(2,102,1,false) && game.submitTrade(2,-41,2,false));
    auto restored=roundTrip(state);
    assert(game.step() && restored.model.step());
    assert(game.diagnosticHash()==restored.model.diagnosticHash());
    const auto results=bank.drain();
    assert(results.size()==4 && results[0].result==TradeResult::Converted &&
           results[1].result==TradeResult::Insufficient && results[3].result==TradeResult::StorageFull);
    assert((bank.find(1)->available==Amounts{{1,30},{2,94}}));
    assert((bank.find(2)->available==Amounts{{1,70},{2,70}}) && bank.find(2)->held.at(2)==20);
    auto saved=roundTrip(state);
    assert(saved.model.economy().rates().at(-41).provider=="exchange");
    SimulationState changed;
    rates.at(-41).revision++;
    assert(changed.model.configure(20,{{102,0}}) && changed.model.economy().configure(resources,{{102,{{2,20}}}},rates));
    SimulationArchive::Bytes bytes;
    assert(SimulationArchive::capture(state,bytes));
    assert(!SimulationArchive::restore(bytes,SimulationArchive::content(changed),changed));
    std::puts("RTS extension conversion tests passed");
}

int main() {
    conversionTests();
    catalogAITests();
    scenarioTests();
    conditionTests();
    orderRuleTests();
    compositionTests();
    resourceCatalogTests();
    systemPolicyTests();
    endpointTests();
    settingsTests();
    tacticalMapTests();
    commandPanelTests();
    terrainTests();
    largeScaleTests();
    trafficIndexTests();
    serializationTests();
    matchSaveTests();
    historyTests();
    replayViewerTests();
    lobbyTests();
    reconnectionTests();
    sessionTests();
    runtimeContractTests();
    checkpointTests();
    sharedPlaybackTests();
    campaignTests();
    gamepadTests();
    missionViewTests();
    missionOutcomeTests();
    missionAttackTests();
    missionActionTests();
    missionTriggerTests();
    missionRegionTests();
    missionObjectiveTests();
    missionStateTests();
    rosterTests();
    missionTests();
    strategyMenuTests();
    gameModeTests();
    strategicAITests();
    aiFrameworkTests();
    formationTests();
    navigationTests();
    territoryTests();
    intelligenceTests();
    visibilityTests();
    diplomacyTests();
    statusTests();
    abilityTests();
    upgradeTests();
    researchTests();
    factionTests();
    referenceTests();
    outcomeTests();
    combatTests();
    healthTests();
    productionTests();
    constructionTests();
    deliveryTests();
    harvestTests();
    economyTests();
    capabilityTests();
    multiplayerTests();
    snapshotTests();
    scriptTests();
    movementTests();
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
    const auto boundary=m.lastSequence();
    assert(!m.submit(spawn) && m.lastSequence()==boundary);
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
