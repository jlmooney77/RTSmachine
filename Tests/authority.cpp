// This translation unit gets only the simulation include root, even on Windows.
#include "RTSAuthorityLifecycle.h"
#include "RTSReference.h"
#include "RTSCommandHistory.h"
#include "RTSLobby.h"
#include <cassert>
#include <cstdio>

int main() {
    using Life=rts::AuthorityLifecycle;
    using Phase=rts::Phase;
    for (int world=0;world<32;++world) {
        rts::Model model;
        Life life;
        assert(!life.ready() && life.stage()==Life::Stage::Cold);
        assert(life.start(model,[&] {
            assert(!life.ready() && life.stage()==Life::Stage::Starting);
            assert(!life.start(model,[]{return true;}));
            return model.configure(20,rts::prototypeTypes());
        }));
        assert(life.ready() && model.time()==0);
        assert(!life.start(model,[]{return true;}));
        assert(model.setPaused(true) && model.submit({rts::Action::Spawn,1,1,0}));
        assert(model.step() && model.time()==1);
        if (world%2) assert(model.beginCapture());
        life.stop(model);
        life.stop(model);
        assert(!life.ready() && life.stage()==Life::Stage::Stopped);
        assert(model.phase()==Phase::Shutdown && !model.step());
        assert(!life.start(model,[]{return true;}));
    }
    for (int failure=0;failure<3;++failure) {
        Life life;
        rts::Model model;
        assert(!life.start(model,[&] {
            if (failure==0) return true; // false success without initialization
            if (failure==1) return model.configure(0,rts::prototypeTypes());
            assert(model.configure(20,rts::prototypeTypes()));
            return false; // a later dependency failed
        }));
        assert(life.stage()==Life::Stage::Failed && !life.ready());
        assert(model.phase()==(failure==2 ? Phase::Shutdown : Phase::Uninitialized));
        life.stop(model);
        assert(life.stage()==Life::Stage::Stopped);
    }
    rts::Model model;
    Life life;
    assert(life.start(model,[&]{ return model.configure(20,rts::prototypeTypes()); }));
    life.fail(model);
    assert(!life.ready() && model.phase()==Phase::Shutdown);
    std::puts("Independent authority lifecycle tests passed");
}
