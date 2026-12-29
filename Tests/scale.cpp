// Fixed-tick scale scenarios. The same executable runs twice to check determinism.
#include "RTSReference.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace rts;
using Clock=std::chrono::steady_clock;
enum class Work { Idle, March, Row, Jam, Endurance };

void check(bool ok,const char* problem) {
    if (!ok) throw std::runtime_error(problem);
}

void run(Work work,const char* name,int count,int ticks) {
    Model game;
    check(game.configure(20,referenceTypes()) && game.bindNavigation({5,600,90,4}),"setup");
    game.setPaused(true);
    constexpr int batch=int(Model::commandLimit);
    const int batches=(count+batch-1)/batch;
    const auto position=[=](int i) -> Vector3 {
        if (work==Work::Row) return {-80000.+i*150.,0,0};
        if (work==Work::Jam) return {(i%2 ? 350.:-210.),(i/2-256)*350.,0};
        return {(i%64-32)*250.,(i/64-32)*250.,0};
    };
    for (int i=0;i<count;++i) {
        check(game.submit({Action::SpawnAt,1,3,0,{position(i),{}}}),"spawn rejected");
        if ((i+1)%batch==0 || i+1==count) {
            check(game.step(),"spawn step");
            game.drain();
        }
    }
    check(int(game.state().size())==count,"spawn count");
    std::vector<double> samples;
    samples.reserve(ticks);
    int moved=0,blocked=0,arrived=0,over=0;
    StateDigest checkpoints;
    for (int n=0;n<ticks;++n) {
        // A 4200 cm leg takes exactly 240 steps. Offset each cohort by its issue tick.
        if (work!=Work::Idle && (n<batches || (work==Work::Endurance && n%240<batches))) {
            const int start=(n%240)*batch;
            for (int i=start;i<std::min(count,start+batch);++i) {
                auto goal=position(i);
                if (work==Work::Jam) goal.x=0;
                else if ((n/240)%2==0) goal.x+=4200.;
                check(game.submit({Action::Move,1,0,Id(i+1),{goal,{}}}),"move rejected");
            }
        }
        const auto begin=Clock::now();
        check(game.step(),"advance");
        const double us=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
        samples.push_back(us);
        if (us>50000.) ++over;
        for (const auto& event:game.drain()) {
            switch (event.result) {
            case Result::Moved: ++moved; break;
            case Result::Arrived: ++arrived; break;
            case Result::Blocked: ++blocked; break;
            case Result::Moving: break;
            default: throw std::runtime_error("unexpected event");
            }
        }
        game.drainNotices();
        check(!game.queued() && game.lastSequence()==game.processedSequence() &&
              int(game.state().size())==count,"state drift");
        if ((n+1)%240==0 || n+1==ticks) checkpoints.add(game.diagnosticHash());
    }
    if (work==Work::Jam) check(blocked && arrived && blocked+arrived==count,"unresolved jam");
    else {
        for (int i=0;i<count;++i) {
            const auto p=game.state().at(i+1).transform.position;
            auto expected=position(i);
            if (work!=Work::Idle) {
                const int phase=work==Work::Endurance ? ticks%480 : std::min(240,ticks-i/batch);
                expected.x+=17.5*std::min(phase,480-phase);
            }
            check(pathLength(p,expected)==0,"wrong destination");
        }
    }
    std::sort(samples.begin(),samples.end());
    std::printf("%s %d %d %d %d %d %d %.4f %.4f %.4f %016llx\n",name,count,ticks,moved,arrived,blocked,over,
        (samples[ticks/2-1]+samples[ticks/2])/2.,samples[(ticks*95+99)/100-1],samples.back(),
        static_cast<unsigned long long>(checkpoints.result()));
    std::fflush(stdout);
}
}

int main() {
    for (int n:{256,1024,4096}) {
        run(Work::Idle,"idle",n,240);
        run(Work::March,"march",n,240+(n-1)/int(Model::commandLimit));
    }
    run(Work::Row,"row",1024,240);
    run(Work::Jam,"jam",1024,120);
    run(Work::Endurance,"endurance",1024,72000);
}
