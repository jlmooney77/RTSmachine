#pragma once
#include "RTSModel.h"

namespace rts {
// One per authority world. Kept outside Model so restores cannot replace the
// host lifecycle and it cannot affect saved state or simulation fingerprints.
class AuthorityLifecycle {
public:
    enum class Stage { Cold, Starting, Ready, Failed, Stopped };

    Stage stage() const { return current; }
    bool ready() const { return current==Stage::Ready; }
    const char* label() const {
        switch (current) {
            case Stage::Cold: return "cold";
            case Stage::Starting: return "starting";
            case Stage::Ready: return "ready";
            case Stage::Failed: return "failed";
            case Stage::Stopped: return "stopped";
        }
        return "unknown";
    }

    template<class Configure>
    bool start(Model& model,Configure configure) {
        if (current!=Stage::Cold || model.phase()!=Phase::Uninitialized) return false;
        current=Stage::Starting;
        if (!configure() || model.phase()==Phase::Uninitialized ||
            model.phase()==Phase::Shutdown || model.phase()==Phase::Saving) {
            fail(model);
            return false;
        }
        if (current!=Stage::Starting) return false;
        current=Stage::Ready;
        return true;
    }

    void fail(Model& model) {
        if (current!=Stage::Starting && current!=Stage::Ready) return;
        current=Stage::Failed;
        release(model);
    }

    void stop(Model& model) {
        if (current==Stage::Stopped) return;
        current=Stage::Stopped;
        release(model);
    }

private:
    Stage current=Stage::Cold;
    static void release(Model& model) {
        if (model.phase()==Phase::Saving) model.endCapture();
        if (model.phase()!=Phase::Uninitialized && model.phase()!=Phase::Shutdown) model.shutdown();
    }
};
}
