#include "RTSMatch.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Modules/ModuleManager.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, RTSCoreRuntime)
DEFINE_LOG_CATEGORY_STATIC(LogRTS, Log, All);

ARTSMatch::ARTSMatch()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PlayerControllerClass=ARTSCommander::StaticClass();
    DefaultPawnClass=nullptr;
    bStartPlayersAsSpectators=true;
}

void ARTSMatch::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    std::vector<rts::Definition> Types;
    if (Rules)
    {
        for (const auto& Item : Rules->Types)
        {
            if (!Item) { ErrorMessage=TEXT("Null RTS definition"); return; }
            Types.push_back({Item->Key,Item->LifetimeTicks});
        }
    }
    else Types={{1,0},{2,40}};
    if (!Simulation.configure(Rules ? Rules->Hertz : 20,Types))
    {
        ErrorMessage=TEXT("Invalid RTS game definition");
        return;
    }
    Starter=Types.front().key;
}

void ARTSMatch::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    if (const auto* PS=NewPlayer->GetPlayerState<APlayerState>())
    {
        const int32 Player=PS->GetPlayerId();
        if (!Simulation.submit({rts::Action::Spawn,Player,Starter,0}))
            UE_LOG(LogRTS,Warning,TEXT("Starter queue rejected"));
    }
}

void ARTSCommander::RTSRemove(int32 EntityNumber) { ServerRemove(EntityNumber); }

void ARTSCommander::ServerRemove_Implementation(int32 EntityNumber)
{
    if (auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>())
        Match->RequestRemoval(this,EntityNumber);
}

void ARTSMatch::RequestRemoval(ARTSCommander* Caller, int32 Number)
{
    if (!Caller || Number<=0) return;
    if (const auto* PS=Caller->GetPlayerState<APlayerState>())
    {
        if (!Simulation.submit({rts::Action::Destroy,PS->GetPlayerId(),0,static_cast<rts::Id>(Number)}))
            UE_LOG(LogRTS,Warning,TEXT("Removal queue rejected"));
    }
}

void ARTSMatch::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Simulation.advance(DeltaSeconds);
    for (const auto& E : Simulation.drain())
    {
        UE_LOG(LogRTS,Display,TEXT("tick=%llu player=%d entity=%llu result=%d"),
            static_cast<unsigned long long>(E.tick),E.player,
            static_cast<unsigned long long>(E.id),static_cast<int32>(E.result));
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSLifecycle,"RTS.Foundation.Lifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSLifecycle::RunTest(const FString& Parameters)
{
    rts::Model Model;
    TestTrue(TEXT("Configure"),Model.configure(20,{{1,1}}));
    Model.submit({rts::Action::Spawn,1,1,0});
    Model.advance(0.05);
    TestTrue(TEXT("Created"),Model.state().size()==1);
    Model.advance(0.05);
    TestTrue(TEXT("Expired"),Model.state().empty());
    return !HasAnyErrors();
}
#endif
