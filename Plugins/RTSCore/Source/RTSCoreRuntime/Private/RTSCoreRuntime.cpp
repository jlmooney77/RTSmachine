#include "Modules/ModuleManager.h"
#include "RTSReference.h"
#include "Misc/NetworkVersion.h"
#include "RTSRuntime.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "RTSModel.h"
#endif

namespace
{
const FGuid RTSProtocolGuid(0xEC30D7D8,0xE820442A,0xA2E239B3,0x10B6E70C);
}
class FRTSCoreRuntimeModule final : public FDefaultModuleImpl
{
public:
    virtual void StartupModule() override
    {
        constexpr int32 Version=rts::runtimeVersion.wire();
        FNetworkVersion::RegisterNetworkCustomVersion(RTSProtocolGuid,Version,Version,FName(TEXT("RTSRuntime")));
    }
};
IMPLEMENT_MODULE(FRTSCoreRuntimeModule, RTSCoreRuntime)

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSRuntimeContractTest,"RTS.Foundation.RuntimeContract",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSRuntimeContractTest::RunTest(const FString&)
{
    TestEqual(TEXT("Replicated presentation game requires protocol 5"),rts::runtimeVersion.protocol,5);
    TestEqual(TEXT("Registered network contract"),FNetworkVersion::GetNetworkProtocolVersion(RTSProtocolGuid),
        static_cast<uint32>(rts::runtimeVersion.wire()));
    rts::Model Game;
    if (!Game.configure(20,rts::prototypeTypes()) || !Game.setPaused(true) ||
        !Game.submit({rts::Action::Spawn,1,1,0})) return false;
    auto Copy=Game;
    TestTrue(TEXT("Same opening"),Copy.diagnosticHash()==Game.diagnosticHash());
    TestTrue(TEXT("Capture blocks stepping"),Copy.beginCapture() && !Copy.step() && Copy.endCapture());
    TestTrue(TEXT("Compare boundaries"),Game.step() && Game.diagnosticHash()!=Copy.diagnosticHash() &&
        Copy.step() && Game.diagnosticHash()==Copy.diagnosticHash() && Copy.processedSequence()==1);
    return true;
}

#endif
