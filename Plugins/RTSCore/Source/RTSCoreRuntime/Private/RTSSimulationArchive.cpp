#include "RTSSimulationArchive.h"
#include "RTSMatch.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

void ARTSCommander::CaptureState(const ARTSMatch& Match,rts::SimulationState& Output)
{
    Output.matchId=TCHAR_TO_UTF8(*Match.RuntimeMatchId.ToString(EGuidFormats::Digits));
    Output.participants=Match.RuntimePlayers;
    Output.model=Match.Simulation;
    Output.mission=Match.Mission;
    Output.campaign=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->GetCampaign();
    Output.pendingCampaign=Match.PendingCampaign;
    Output.campaignWorld=Match.bCampaignWorld;
    Output.checkpointTravel=Match.bCheckpointTravel;
    Output.practice=Match.bPractice;
    Output.reference=Match.bReference;
    Output.firstOwner=Match.FirstOwner;
    Output.joinIndex=Match.NativeJoinIndex;
    Output.starter=Match.Starter;
    Output.intelligence=Match.IntelRules;
    Output.sharedToken=TCHAR_TO_UTF8(*Match.SharedToken.ToString(EGuidFormats::Digits));
    Output.shared=Match.Shared;
    Output.clock=GetWorld()->GetTimeSeconds();
    for (const auto& Viewer:Match.Viewers)
    {
        const auto* PS=Viewer.IsValid()? Viewer->GetPlayerState<APlayerState>() : nullptr;
        Output.viewers.push_back(PS ? PS->GetPlayerId() : -1);
    }
}

void ARTSCommander::RTSSnapshotCheck()
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    auto Source=std::make_unique<rts::SimulationState>();
    CaptureState(*Match,*Source);
    using Archive=rts::SimulationArchive;
    Archive::Bytes Bytes,Again;
    auto Restored=std::make_unique<rts::SimulationState>();
    if (!Archive::capture(*Source,Bytes) || !Archive::restore(Bytes,Archive::content(*Source),*Restored) ||
        !Archive::capture(*Restored,Again) || Bytes!=Again ||
        Restored->model.diagnosticHash()!=Match->Simulation.diagnosticHash())
    {
        SpatialMessage(TEXT("RTS snapshot failed"));
        return;
    }
    SpatialMessage(FString::Printf(TEXT("RTS snapshot verified schema=%u tick=%llu bytes=%llu"),
        Archive::versionFor(Restored->model),Restored->model.time(),uint64(Bytes.size())));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSSerializationTest,"RTS.Foundation.Serialization",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSSerializationTest::RunTest(const FString&)
{
    using Archive=rts::SimulationArchive;
    rts::SimulationState Original,Copy;
    Archive::Bytes Bytes;
    if (!Original.model.configure(20,{{1,0}}) || !Original.model.setPaused(true) ||
        !Original.model.submit({rts::Action::Spawn,1,1,0}) || !Archive::capture(Original,Bytes)) return false;
    const auto Signature=Archive::content(Original);
    if (!Archive::restore(Bytes,Signature,Copy)) return false;
    TestTrue(TEXT("Queued spawn survives"),Original.model.step() && Copy.model.step() &&
        Copy.model.state().size()==1 && Original.model.diagnosticHash()==Copy.model.diagnosticHash());
    Bytes.pop_back();
    TestTrue(TEXT("Truncation is atomic"),!Archive::restore(Bytes,Signature,Copy) && Copy.model.time()==1);
    return true;
}
#endif
