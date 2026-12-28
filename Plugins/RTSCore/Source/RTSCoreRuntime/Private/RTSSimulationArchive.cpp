#include "RTSSimulationArchive.h"
#include "RTSMatch.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

void ARTSCommander::RTSSnapshotCheck()
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    auto Source=std::make_unique<rts::SimulationState>();
    Source->matchId=TCHAR_TO_UTF8(*Match->RuntimeMatchId.ToString(EGuidFormats::Digits));
    Source->participants=Match->RuntimePlayers;
    Source->model=Match->Simulation;
    Source->mission=Match->Mission;
    Source->campaign=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->GetCampaign();
    Source->pendingCampaign=Match->PendingCampaign;
    Source->campaignWorld=Match->bCampaignWorld;
    Source->checkpointTravel=Match->bCheckpointTravel;
    Source->practice=Match->bPractice;
    Source->reference=Match->bReference;
    Source->firstOwner=Match->FirstOwner;
    Source->joinIndex=Match->NativeJoinIndex;
    Source->starter=Match->Starter;
    Source->intelligence=Match->IntelRules;
    Source->sharedToken=TCHAR_TO_UTF8(*Match->SharedToken.ToString(EGuidFormats::Digits));
    Source->shared=Match->Shared;
    Source->clock=GetWorld()->GetTimeSeconds();
    for (const auto& Viewer:Match->Viewers)
    {
        const auto* PS=Viewer.IsValid()? Viewer->GetPlayerState<APlayerState>() : nullptr;
        Source->viewers.push_back(PS ? PS->GetPlayerId() : -1);
    }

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
        Archive::schema,Restored->model.time(),uint64(Bytes.size())));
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
