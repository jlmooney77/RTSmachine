#include "RTSMatch.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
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
#if !UE_BUILD_SHIPPING
    HUDClass=ARTSDebugHUD::StaticClass();
#endif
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
    PublishEvents();
}

void ARTSMatch::PublishEvents()
{
    for (const auto& E : Simulation.drain())
    {
#if !UE_BUILD_SHIPPING
        static const TCHAR* const Labels[]={TEXT("Created"),TEXT("Removed"),TEXT("Expired"),
            TEXT("Invalid"),TEXT("Missing"),TEXT("Forbidden")};
        Recent.Insert(FString::Printf(TEXT("T%llu   %s   #%llu   P%d"),
            static_cast<unsigned long long>(E.tick),Labels[static_cast<int>(E.result)],
            static_cast<unsigned long long>(E.id),E.player),0);
        if (Recent.Num()>6) Recent.Pop();
        UE_LOG(LogRTS,Display,TEXT("%s"),*Recent[0]);
#endif
        UE_LOG(LogRTS,Display,TEXT("tick=%llu player=%d entity=%llu result=%d"),
            static_cast<unsigned long long>(E.tick),E.player,
            static_cast<unsigned long long>(E.id),static_cast<int32>(E.result));
    }
}

ARTSMatch* ARTSCommander::Diagnostics()
{
#if !UE_BUILD_SHIPPING
    if (IsLocalController() && HasAuthority())
        if (auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>()) return Match;
#endif
    ClientMessage(TEXT("Diagnostics require a local development host."));
    return nullptr;
}

void ARTSCommander::RTSHelp()
{
    ClientMessage(TEXT("RTSRemove <id>  |  Host: RTSSpawn <key>, RTSPause, RTSStep, RTSResume, RTSStats, RTSHUD"));
}

void ARTSCommander::RTSHUD()
{
    if (auto* M=Diagnostics()) M->bPanelVisible=!M->bPanelVisible;
}

FString ARTSMatch::Summary() const
{
    return FString::Printf(TEXT("Tick %llu    %.2f s    %d Hz    Active %llu    Queued %llu"),
        static_cast<unsigned long long>(Simulation.time()),
        static_cast<double>(Simulation.time())/Simulation.rate(),Simulation.rate(),
        static_cast<unsigned long long>(Simulation.state().size()),
        static_cast<unsigned long long>(Simulation.queued()));
}

void ARTSCommander::RTSStats()
{
    if (auto* M=Diagnostics())
    {
        const FString Line=(M->Simulation.isPaused()? FString(TEXT("Paused | ")) : FString(TEXT("Running | ")))+M->Summary();
        ClientMessage(Line);
        UE_LOG(LogRTS,Display,TEXT("%s"),*Line);
        for (const auto& Def : M->Simulation.definitions())
            UE_LOG(LogRTS,Display,TEXT("Key %d lifetime %d ticks (0 persists)"),Def.first,Def.second);
        for (const auto& Pair : M->Simulation.state())
            UE_LOG(LogRTS,Display,TEXT("#%llu owner=P%d key=%d age=%llu"),
                static_cast<unsigned long long>(Pair.first),Pair.second.owner,Pair.second.key,
                static_cast<unsigned long long>(Pair.second.age));
    }
}

void ARTSCommander::RTSSpawn(int32 TypeKey)
{
    if (auto* M=Diagnostics())
    {
        const auto* PS=GetPlayerState<APlayerState>();
        if (!PS || !M->Simulation.definitions().count(TypeKey))
        {
            ClientMessage(TEXT("Player or type unavailable. Use RTSStats and check LogRTS."));
            return;
        }
        const bool Accepted=M->Simulation.submit({rts::Action::Spawn,PS->GetPlayerId(),TypeKey,0});
        ClientMessage(Accepted ? TEXT("Spawn queued for the next tick.") : TEXT("Spawn queue rejected."));
    }
}

void ARTSCommander::RTSPause()
{
    if (auto* M=Diagnostics()) M->Simulation.setPaused(true);
}

void ARTSCommander::RTSResume()
{
    if (auto* M=Diagnostics()) M->Simulation.setPaused(false);
}

void ARTSCommander::RTSStep()
{
    if (auto* M=Diagnostics())
    {
        if (M->Simulation.step()) M->PublishEvents();
        else ClientMessage(TEXT("Use RTSPause before RTSStep."));
    }
}

void ARTSDebugHUD::DrawHUD()
{
    Super::DrawHUD();
#if !UE_BUILD_SHIPPING
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Canvas || !Match || !Match->bPanelVisible) return;
    const auto& Sim=Match->Simulation;
    const auto* PC=GetOwningPlayerController();
    const auto* PS=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
    const int32 LocalId=PS ? PS->GetPlayerId() : -1;
    const float S=FMath::Min(1.35f,FMath::Min(Canvas->ClipX/480.f,Canvas->ClipY/405.f));
    if (S<=0) return;
    const FLinearColor Ink(.93f,.96f,1.f), Muted(.55f,.69f,.8f), Mint(.18f,.95f,.70f), Gold(1.f,.68f,.19f);
    const auto Accent=Sim.isPaused()?Gold:Mint;
    auto Label=[&](float X,float Y,const FString& Text,FLinearColor Color) {
        DrawText(Text,Color,X*S,Y*S,nullptr,S);
    };
    DrawRect(FLinearColor(.012f,.023f,.044f,.94f),12*S,12*S,456*S,380*S);
    DrawRect(Accent,12*S,12*S,4*S,380*S);
    Label(28,23,TEXT("RTS  /  SIMULATION"),Ink);
    Label(212,23,FString::Printf(TEXT("HOST P%d"),LocalId),Muted);
    Label(360,23,Sim.isPaused()?TEXT("PAUSED"):TEXT("RUNNING"),Accent);
    Label(28,49,Match->Summary(),Ink);
    Label(28,79,TEXT("ENTITIES    /    ID    OWNER    TYPE    AGE IN TICKS"),Muted);
    int32 Index=0;
    for (const auto& Pair : Sim.state())
    {
        if (Index>=8) break;
        const auto& E=Pair.second;
        const float X=28.f+215.f*(Index/4), Y=104.f+22.f*(Index%4);
        DrawRect(E.owner==LocalId?Mint:Gold,X*S,(Y+3)*S,9*S,9*S);
        Label(X+16,Y,FString::Printf(TEXT("#%llu   P%d   K%d   %llu"),
            static_cast<unsigned long long>(Pair.first),E.owner,E.key,
            static_cast<unsigned long long>(E.age)),Ink);
        ++Index;
    }
    if (!Index) Label(28,104,TEXT("No active entities. Try RTSSpawn 1."),Muted);
    Label(28,202,Sim.state().size()>8 ? TEXT("RECENT EVENTS     /     RTSStats lists all entities") :
        TEXT("RECENT EVENTS     /     NEWEST FIRST"),Muted);
    for (int32 I=0;I<Match->Recent.Num();++I)
        Label(28,225.f+20.f*I,Match->Recent[I],I==0?Mint:Ink);
    Label(28,362,TEXT("~   RTSHelp     /     RTSHUD toggles this panel"),Muted);
#endif
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSStepTest,"RTS.Foundation.Diagnostics",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSStepTest::RunTest(const FString& Parameters)
{
    rts::Model M;
    M.configure(20,{{1,1}});
    M.setPaused(true);
    M.submit({rts::Action::Spawn,7,1,0});
    M.advance(30);
    TestTrue(TEXT("Frozen"),M.time()==0 && M.queued()==1);
    TestTrue(TEXT("Single step"),M.step() && M.time()==1 && M.state().size()==1);
    M.setPaused(false);
    M.advance(.05);
    TestTrue(TEXT("Resume without backlog"),M.time()==2 && M.state().empty() && !M.step());
    return !HasAnyErrors();
}
#endif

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
