#include "RTSMatch.h"
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSMultiplayerDefinition.h"
#include "RTSEntityCatalog.h"
#include "RTSWorldDefinition.h"
#include "RTSTerrainDefinition.h"
#include "RTSCampaignDefinition.h"
#include "RTSReference.h"
#include "RTSVisuals.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RTSPerformance.h"
#endif
#include "RTSSnapshot.h"
#include "RTSPresentation.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"

DEFINE_LOG_CATEGORY_STATIC(LogRTS, Log, All);

namespace
{
rts::Vector3 ToModel(const FVector& P) { return {P.X,P.Y,P.Z}; }

FString PointText(rts::Vector3 P)
{
    return FString::Printf(TEXT("(%.3f, %.3f, %.3f)"),P.x,P.y,P.z);
}

FString PoseText(rts::Id Id,const rts::Entity& E)
{
    const auto& Q=E.transform.rotation;
    const FRotator R=FQuat(Q.x,Q.y,Q.z,Q.w).Rotator();
    return FString::Printf(TEXT("#%llu P%d K%d XYZ %s cm   Pitch %.2f Yaw %.2f Roll %.2f"),
        static_cast<unsigned long long>(Id),E.owner,E.key,*PointText(E.transform.position),
        R.Pitch,R.Yaw,R.Roll);
}
}

void ARTSCommander::SpatialMessage(const FString& Line)
{
    ClientMessage(Line);
    UE_LOG(LogRTS,Display,TEXT("%s"),*Line);
}

void ARTSCommander::SubmitSpatial(rts::Command Cmd)
{
    auto* Match=Diagnostics();
    if (!Match) return;
    const auto* PS=GetPlayerState<APlayerState>();
    if (!PS || (Cmd.action==rts::Action::SpawnAt ?
        !Match->Simulation.definitions().count(Cmd.key) : !Cmd.target))
    {
        SpatialMessage(TEXT("Check player, type key or entity ID."));
        return;
    }
    Cmd.issuer=PS->GetPlayerId();
    SpatialMessage(Match->Simulation.submit(Cmd) ?
        TEXT("Queued for next tick. Check LogRTS for the result.") : TEXT("Queue rejected."));
}

void ARTSCommander::RTSSpawnAt(int32 TypeKey,double X,double Y,double Z)
{
    SubmitSpatial({rts::Action::SpawnAt,-1,TypeKey,0,{{X,Y,Z},{}}});
}

void ARTSCommander::RTSTeleport(int32 EntityNumber,double X,double Y,double Z)
{
    SubmitSpatial({rts::Action::Teleport,-1,0,static_cast<rts::Id>(FMath::Max(0,EntityNumber)),{{X,Y,Z},{}}});
}

void ARTSCommander::RTSRotate(int32 EntityNumber,double Pitch,double Yaw,double Roll)
{
    if (!FMath::IsFinite(Pitch) || !FMath::IsFinite(Yaw) || !FMath::IsFinite(Roll))
    {
        SpatialMessage(TEXT("Expected finite angles in degrees."));
        return;
    }
    const FQuat Q=FRotator(Pitch,Yaw,Roll).Quaternion();
    SubmitSpatial({rts::Action::Rotate,-1,0,static_cast<rts::Id>(FMath::Max(0,EntityNumber)),
        {{},{Q.X,Q.Y,Q.Z,Q.W}}});
}

void ARTSCommander::RTSPosition(int32 EntityNumber)
{
    if (auto* Match=Diagnostics())
    {
        const auto& State=Match->Simulation.state();
        const auto It=State.find(static_cast<rts::Id>(FMath::Max(0,EntityNumber)));
        if (It==State.end()) SpatialMessage(TEXT("Entity not found."));
        else SpatialMessage(PoseText(It->first,It->second));
    }
}

void ARTSCommander::RTSBounds()
{
    if (auto* Match=Diagnostics())
    {
        const auto& B=Match->Simulation.bounds();
        SpatialMessage(FString::Printf(TEXT("XYZ cm inclusive: %s to %s"),*PointText(B.lower),*PointText(B.upper)));
    }
}

void ARTSCommander::QueryNearby(rts::Vector3 Center,double Radius,rts::DistanceMode Mode)
{
    auto* Match=Diagnostics();
    if (!Match) return;
    if (!Center.valid() || !FMath::IsFinite(Radius) || Radius<0)
    {
        SpatialMessage(TEXT("Use finite coordinates and a nonnegative radius."));
        return;
    }
    const auto Hits=Match->Simulation.nearby(Center,Radius,Mode);
    for (auto Id:Hits)
        UE_LOG(LogRTS,Display,TEXT("%s"),*PoseText(Id,Match->Simulation.state().at(Id)));
    SpatialMessage(FString::Printf(TEXT("%llu matches. See LogRTS for positions."),
        static_cast<unsigned long long>(Hits.size())));
}

void ARTSCommander::RTSNearby(double X,double Y,double Z,double Radius)
{
    QueryNearby({X,Y,Z},Radius,rts::DistanceMode::XYZ);
}

void ARTSCommander::RTSNearby2D(double X,double Y,double Radius)
{
    QueryNearby({X,Y,0},Radius,rts::DistanceMode::XY);
}

ARTSMatch::ARTSMatch()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    GameStateClass=ARTSSnapshotState::StaticClass();
    PlayerControllerClass=ARTSCommander::StaticClass();
    HUDClass=ARTSDebugHUD::StaticClass();
    DefaultPawnClass=nullptr;
    bStartPlayersAsSpectators=true;
}

rts::Definition URTSEntityDefinition::ToDefinition() const
{
    return {Key,LifetimeTicks,{ToModel(SpawnPosition),bStationary,bRestrictZ,MinZ,MaxZ},
        SpeedCmPerSecond,{MaxHealth,CargoCapacity,GatherRate,BuildRate,ProductKey,Damage,CooldownTicks,RangeCm},DepositKey,InitialStock,bStorage,BuildWork,FootprintHalfWidth,ProductionTicks};
}

FString ARTSMatch::MatchMapKey() const
{
    return ActiveLayout ? MissionMap()+TEXT("#")+ActiveLayout->MapId : MissionMap();
}

FVector ARTSMatch::SeatCamera(int32 Index) const
{
    return ActiveLayout && ActiveLayout->Starts.IsValidIndex(Index) ?
        ActiveLayout->Starts[Index].Camera : CameraHome;
}

void ARTSCommander::RTSMap()
{
    if (!IsLocalController()) return;
    const auto& B=Rig.limits();
    SpatialMessage(FString::Printf(TEXT("RTS level=%s home=(%.0f,%.0f,%.0f) bounds=(%.0f,%.0f,%.0f)-(%.0f,%.0f,%.0f)"),
        *GetWorld()->GetOutermost()->GetName(),HomePoint.x,HomePoint.y,HomePoint.z,
        B.lower.x,B.lower.y,B.lower.z,B.upper.x,B.upper.y,B.upper.z));
}

void ARTSMatch::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    const bool Started=MatchLifecycle.start(Simulation,[&]{
        if (ErrorMessage.IsEmpty()) ConfigureAuthority(Options,ErrorMessage);
        return ErrorMessage.IsEmpty();
    });
    if (!Started && ErrorMessage.IsEmpty()) ErrorMessage=TEXT("RTS authority initialization failed");
    UE_LOG(LogRTS,Display,TEXT("RTS authority lifecycle=%s"),UTF8_TO_TCHAR(MatchLifecycle.label()));
}

void ARTSMatch::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
    Super::PreLogin(Options,Address,UniqueId,ErrorMessage);
    if (!ErrorMessage.IsEmpty() || RegistryRequirement.IsEmpty()) return;
    if (!URTSGameManifest::Compatible(RegistryRequirement,UGameplayStatics::ParseOption(Options,TEXT("RTSRegistries"))))
    {
        ErrorMessage=TEXT("Incompatible RTS registry");
        UE_LOG(LogRTS,Warning,TEXT("RTS registry rejected incompatible peer"));
        return;
    }
    UE_LOG(LogRTS,Display,TEXT("RTS registry accepted peer"));
}

void ARTSMatch::ConfigureAuthority(const FString& Options,FString& ErrorMessage)
{
    if (GetNetMode()==NM_DedicatedServer)
        FParse::Value(FCommandLine::Get(),TEXT("RTSStopFile="),DeploymentStopFile);
    RuntimeMatchId=FGuid::NewGuid();
    UE_LOG(LogRTS,Display,TEXT("RTS runtime authority match=%s phase=%s"),*RuntimeMatchId.ToString(),
        UTF8_TO_TCHAR(rts::phaseName(rts::Phase::Initializing)));
    FString Effective;
    const bool Host=GetNetMode()==NM_DedicatedServer || GetNetMode()==NM_ListenServer ||
        UGameplayStatics::HasOption(Options,TEXT("listen"));
    const URTSMapDefinition* Layout=nullptr;
    FRTSGameEntry SelectedEntry;
    const FString GameError=URTSGameDefinition::ResolveLaunch(Options,FCommandLine::Get(),Host,Effective,&Layout,&SelectedEntry);
    if (!GameError.IsEmpty())
    {
        ErrorMessage=GameError;
        UE_LOG(LogRTS,Error,TEXT("RTS game rejected: %s"),*GameError);
        return;
    }
    if (Layout)
    {
        const FString Expected=Layout->Environment->Level.ToSoftObjectPath().GetLongPackageName();
        if (MissionMap()!=Expected)
        {
            ErrorMessage=TEXT("Expected level ")+Expected+TEXT(" for map ")+Layout->MapId;
            UE_LOG(LogRTS,Error,TEXT("RTS map rejected: %s"),*ErrorMessage);
            return;
        }
        ActiveLayout=const_cast<URTSMapDefinition*>(Layout);
        UE_LOG(LogRTS,Display,TEXT("RTS map=%s world=%s level=%s starts=%d"),*Layout->MapId,
            *Layout->Environment->WorldId,*Expected,Layout->Starts.Num());
    }
    rts::SystemPolicy Systems;
    if (UGameplayStatics::HasOption(Options,TEXT("RTSManifest")))
    {
        const FString GameId=UGameplayStatics::ParseOption(Effective,TEXT("RTSGame"));
        const FString EntryId=UGameplayStatics::ParseOption(Effective,TEXT("RTSEntry"));
        const FString ManifestId=UGameplayStatics::ParseOption(Options,TEXT("RTSManifest"));
        RegistryRequirement=URTSGameManifest::RequiredRegistry(ManifestId,&Systems);
        if (RegistryRequirement.IsEmpty())
        {
            ErrorMessage=TEXT("Invalid RTS registry");
            return;
        }
        UE_LOG(LogRTS,Display,TEXT("RTS registry root=%s id=%s"),*ManifestId,*RegistryRequirement);
        const FString Original=UGameplayStatics::ParseOption(OptionsString,TEXT("RTSGame"));
        if (Original.IsEmpty()) OptionsString+=TEXT("?RTSGame=")+GameId;
        else if (Original!=GameId) OptionsString.ReplaceInline(*(TEXT("?RTSGame=")+Original),*(TEXT("?RTSGame=")+GameId));
        if (!UGameplayStatics::HasOption(OptionsString,TEXT("RTSEntry"))) OptionsString+=TEXT("?RTSEntry=")+EntryId;
        UE_LOG(LogRTS,Display,TEXT("RTS manifest id=%s game=%s entry=%s"),
            *UGameplayStatics::ParseOption(Options,TEXT("RTSManifest")),*GameId,*EntryId);
    }
    if (Effective!=Options)
        UE_LOG(LogRTS,Display,TEXT("RTS game selected id=%s host=%d"),*UGameplayStatics::ParseOption(Effective,TEXT("RTSGame")),Host);
    if (Effective!=Options && UGameplayStatics::HasOption(Effective,TEXT("RTSCatalog")))
    {
        const URTSEntityCatalog* Catalog=nullptr;
        ErrorMessage=URTSEntityCatalog::Resolve(UGameplayStatics::ParseOption(Effective,TEXT("RTSCatalog")),Catalog);
        if (!ErrorMessage.IsEmpty()) return;
        Rules=const_cast<URTSEntityCatalog*>(Catalog);
        UE_LOG(LogRTS,Display,TEXT("RTS catalog id=%s types=%d starter=%d"),*Catalog->CatalogId,Catalog->Types.Num(),Catalog->Types[0]->Key);
    }
    bPractice=FParse::Param(FCommandLine::Get(),TEXT("RTSPractice")) || UGameplayStatics::HasOption(Effective,TEXT("RTSPractice"));
    bReference=bPractice || FParse::Param(FCommandLine::Get(),TEXT("RTSReference")) ||
        UGameplayStatics::HasOption(Effective,TEXT("RTSReference"));
    const FString RoomId=UGameplayStatics::ParseOption(Options,TEXT("RTSRoom"));
    bLobby=FParse::Param(FCommandLine::Get(),TEXT("RTSLobby")) || (Host && !RoomId.IsEmpty());
    if (bLobby)
    {
        if (bPractice || Rules)
        {
            ErrorMessage=TEXT("Lobby requires a native two-player match");
            return;
        }
        bReference=true;
    }
    if (bReference && Rules)
    {
        ErrorMessage=TEXT("Reference matches use the native catalog. Clear the custom rules asset.");
        return;
    }
    rts::MissionDefinition Input;
    if (SelectedEntry.HasScenario())
    {
        uint64 Signature=0;
        ErrorMessage=SelectedEntry.ComposeScenario(Input,Signature);
        if (!ErrorMessage.IsEmpty()) return;
        UE_LOG(LogRTS,Display,TEXT("RTS scenario entry=%s mission=%s catalog=%s map=%s signature=%016llX"),
            *SelectedEntry.EntryId,*SelectedEntry.TargetId,*SelectedEntry.ScenarioCatalog,*SelectedEntry.MapId,Signature);
    }
    else if (!ReadMissionOptions(Effective,Input,ErrorMessage)) return;
    if (bLobby && !Input.id.empty())
    {
        ErrorMessage=TEXT("Lobby cannot use a mission or campaign");
        return;
    }
    std::vector<rts::Definition> Types;
    if (Rules)
    {
        for (const auto& Item : Rules->Types)
        {
            if (!Item) { ErrorMessage=TEXT("Null RTS definition"); return; }
            if (!FMath::IsFinite(Item->VisualScale) || Item->VisualScale<.01 || Item->VisualScale>100)
            {
                ErrorMessage=TEXT("VisualScale must be between 0.01 and 100");
                return;
            }
            if (!Item->bSelectable) Unselectable.Add(Item->Key);
            Types.push_back(Item->ToDefinition());
            if (const char* Problem=Types.back().invalidAttributes())
            {
                ErrorMessage=FString::Printf(TEXT("RTS type %d: %s"),Item->Key,UTF8_TO_TCHAR(Problem));
                return;
            }
        }
    }
    else Types=(bReference || Input.headquartersMatch) ? rts::referenceTypes() : rts::prototypeTypes();
    rts::Bounds WorldLimits;
    if (Layout) WorldLimits={ToModel(Layout->Environment->Lower),ToModel(Layout->Environment->Upper)};
    else if (Rules) WorldLimits={ToModel(Rules->WorldMin),ToModel(Rules->WorldMax)};
    std::vector<rts::Barrier> Obstacles;
    if (Rules)
        for (const auto& Area:Rules->BlockedAreas)
            Obstacles.push_back({Area.Lower.X,Area.Lower.Y,Area.Upper.X,Area.Upper.Y});
#if WITH_DEV_AUTOMATION_TESTS
    if (!Rules && FParse::Param(FCommandLine::Get(),TEXT("RTSNavigationDemo")))
        Obstacles.push_back({-250,300,250,650});
#endif
    int32 Players=Rules ? Rules->MatchPlayers : 0;
    int32 Objective=Rules ? Rules->ObjectiveKey : 0;
    FParse::Value(FCommandLine::Get(),TEXT("RTSMatchPlayers="),Players);
    FParse::Value(FCommandLine::Get(),TEXT("RTSObjective="),Objective);
    if (bReference)
    {
        Players=2;
        Objective=rts::headquarters;
        for (const auto& Block:rts::referenceObstacles()) Obstacles.push_back(Block);
    }
    if (!Simulation.configure(Rules ? Rules->Hertz : 20,Types,WorldLimits,Obstacles,
        Rules ? Rules->NavigationClearance : 160.,Players,Objective,Systems))
    {
        ErrorMessage=TEXT("Invalid RTS definitions, bounds, speed, spawn positions, product keys, navigation barriers or match settings");
        return;
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (!Rules && FParse::Param(FCommandLine::Get(),TEXT("RTSPerformance")))
        Performance=MakeShared<FRTSPerformance>();
#endif
    UE_LOG(LogRTS,Display,TEXT("RTS systems combat=%d abilities=%d ai=%d"),Systems.combat,Systems.abilities,Systems.ai);
    if (Layout && Layout->Terrain)
    {
        const auto Field=Layout->Terrain->MakeSurface();
        if (!Simulation.bindSurface(Field,Layout->Starts.Num()))
        {
            ErrorMessage=TEXT("Invalid terrain or incompatible catalog");
            return;
        }
        SightRules={Field.vision,Field.vision,0,false};
    }
    if (!ConfigureEconomy())
    {
        ErrorMessage=TEXT("Invalid RTS resources or costs. Check unique keys, labels, limits and positive prices.");
        return;
    }
    if (const auto* Catalog=Cast<URTSEntityCatalog>(Rules))
    {
        rts::RuleBook Book;
        ErrorMessage=Catalog->CompileRules(Book);
        if (!ErrorMessage.IsEmpty()) return;
        const auto Binding=Simulation.bindRules(Book);
        if (!Binding.empty()) { ErrorMessage=UTF8_TO_TCHAR(Binding.c_str()); return; }
    }
    for (const auto& Type:Types)
    {
        if (Type.attributes.productKey && !Simulation.economy().price(Type.attributes.productKey))
        {
            ErrorMessage=TEXT("Production requires a priced unit");
            return;
        }
        if (Type.buildWork && !Simulation.economy().price(Type.key))
        {
            ErrorMessage=TEXT("Buildable types require a resource cost");
            return;
        }
        if (Type.depositKey && !ResourceNames.Contains(Type.depositKey))
        {
            ErrorMessage=TEXT("Unknown deposit resource key");
            return;
        }
    }
    ErrorMessage=SelectedEntry.BindScenarioAI(Simulation,SightRules);
    if (!ErrorMessage.IsEmpty()) return;
    if (Simulation.usesCatalogAI())
        UE_LOG(LogRTS,Display,TEXT("RTS scenario AI=%s sight=%d"),*SelectedEntry.ScenarioAI,SightRules.mobile);
    if (!ConfigureFactions(Effective,ErrorMessage))
    {
        UE_LOG(LogRTS,Error,TEXT("RTS faction configuration rejected: %s"),*ErrorMessage);
        return;
    }
    if (!ApplyCampaignGrants(Input,ErrorMessage) || !ConfigureMission(Input,ErrorMessage)) return;
    auto& Session=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Session;
    if (PendingCampaign.phase()!=rts::CampaignPhase::Empty)
    {
        if ((PendingCampaign.phase()==rts::CampaignPhase::Loaded && !PendingCampaign.start(Input.id)) ||
            PendingCampaign.phase()!=rts::CampaignPhase::Active ||
            rts::missionKey(PendingCampaign.current())!=rts::missionKey(Input.id))
        {
            ErrorMessage=TEXT("Invalid campaign entry");
            return;
        }
        Session=std::move(PendingCampaign);
        PendingCampaign={};
        bCampaignWorld=true;
    }
    else if (Session.phase()==rts::CampaignPhase::Active)
    {
        Session.abort();
    }
    Starter=!Rules && FParse::Param(FCommandLine::Get(),TEXT("RTSWorkers")) ? 3 : Types.front().key;
    CameraHome=Rules ? Rules->Types[0]->SpawnPosition : FVector::ZeroVector;
    if (!ConfigureProfiles())
    {
        ErrorMessage=TEXT("Invalid RTS profile configuration");
        UE_LOG(LogRTS,Error,TEXT("RTS profile configuration rejected"));
        return;
    }
    Lobby.reserved=bProfilesRequired;
    Lobby.open=!bProfilesRequired;
    if (bLobby && !RoomId.IsEmpty())
    {
        const auto* Room=URTSMultiplayerDefinition::Resolve(RoomId);
        const int DefaultSide=LobbyFactions.IndexOfByPredicate([](const FactionSeat& Seat){return Seat.Data.id=="Reference";});
        if (!Room || DefaultSide==INDEX_NONE) { ErrorMessage=TEXT("Invalid multiplayer preset or missing Reference faction"); return; }
        Lobby.seats[0].faction=Lobby.seats[1].faction=DefaultSide;
        Lobby.divide=Room->bDivide;
        Lobby.fog=Room->bFog;
        Lobby.open=Room->bObservers && !bProfilesRequired;
    }
}

void ARTSMatch::InitGameState()
{
    Super::InitGameState();
    if (!MatchLifecycle.ready()) return;
    if (ActiveLayout && ActiveLayout->Terrain)
        if (auto* Surface=GetWorld()->SpawnActor<ARTSTerrainSurface>())
            Surface->Initialize(ActiveLayout->Terrain);
    if (bCampaignWorld) PublishCampaign();
    if (GetNetMode()==NM_DedicatedServer)
    {
        UE_LOG(LogRTS,Display,TEXT("Dedicated authority ready"));
    }
    if (auto* State=GetGameState<ARTSSnapshotState>())
    {
        State->RuntimeMatchId=RuntimeMatchId;
        State->PresentationGame=UGameplayStatics::ParseOption(OptionsString,TEXT("RTSGame"));
        if (!State->PresentationGame.IsEmpty() && GetNetMode()!=NM_DedicatedServer)
            State->OnRep_PresentationGame();
        State->SeedAuthority(Simulation,SightRules.mobile!=0);
    }
}

void ARTSMatch::EndPlay(const EEndPlayReason::Type Reason)
{
    MatchLifecycle.stop(Simulation);
    UE_LOG(LogRTS,Display,TEXT("RTS authority lifecycle=%s"),UTF8_TO_TCHAR(MatchLifecycle.label()));
    Super::EndPlay(Reason);
}

// Allocate the model key on the authority. PlayerState replicates this key
// to existing order, HUD and ownership adapters. Never accept it from a URL.
bool ARTSMatch::AssignOwner(APlayerController* Controller)
{
    auto* PS=Controller ? Controller->GetPlayerState<APlayerState>() : nullptr;
    if (!PS) return false;
    const int32 OwnerKey=RuntimePlayers.allocate();
    if (auto* PC=Cast<ARTSCommander>(Controller))
    {
        PC->SessionId=FGuid::NewGuid().ToString();
        PC->ProfileKey.Reset();
    }
    if (OwnerKey<0) return false;
    PS->SetPlayerId(OwnerKey);
    UE_LOG(LogRTS,Display,TEXT("RTS runtime owner=%d match=%s"),OwnerKey,*RuntimeMatchId.ToString());
    return true;
}

void ARTSMatch::PostLogin(APlayerController* NewPlayer)
{
    if (bProfilesRequired)
    {
        auto* PC=Cast<ARTSCommander>(NewPlayer);
        if (!MatchLifecycle.ready() || !PC || !PC->GetPlayerState<APlayerState>())
        {
            NewPlayer->Destroy();
            return;
        }
        PC->GetPlayerState<APlayerState>()->SetPlayerId(-1);
        Super::PostLogin(NewPlayer);
        BeginProfile(PC);
        return;
    }
    if (MatchLifecycle.ready() && !AssignOwner(NewPlayer))
    {
        UE_LOG(LogRTS,Error,TEXT("RTS owner allocation failed"));
        return;
    }
    Super::PostLogin(NewPlayer);
    if (!MatchLifecycle.ready())
    {
        NewPlayer->ClientMessage(TEXT("RTS initialization failed. Check the server log."));
        UE_LOG(LogRTS,Warning,TEXT("RTS gameplay blocked after initialization failure"));
        return;
    }
    FinishAdmission(NewPlayer);
}

void ARTSMatch::AdmitPlayer(APlayerController* NewPlayer)
{
    if (auto* PC=Cast<ARTSCommander>(NewPlayer))
    {
        const auto& B=Simulation.bounds();
        const auto* PS=PC->GetPlayerState<APlayerState>();
        const int32 Seat=bProfilesRequired && PS ? PS->GetPlayerId()-1 : NativeJoinIndex;
        PC->ClientCameraSetup(FVector(B.lower.x,B.lower.y,B.lower.z),
            FVector(B.upper.x,B.upper.y,B.upper.z),SeatCamera(Seat),Rules);
    }
    if (const auto* PS=NewPlayer->GetPlayerState<APlayerState>())
    {
        const int32 Player=PS->GetPlayerId();
        if (bReference)
        {
            JoinReference(NewPlayer,Player);
            if (SightRules.mobile)
                if (auto* PC=Cast<ARTSCommander>(NewPlayer))
                    PC->PrivateView.ProjectFor(Simulation,Player,IntelRules,{},true);
            return;
        }
        if (Mission.active() && Mission.definition().schema==2) return JoinRoster(NewPlayer,Player);
        if (Mission.active())
        {
            const auto* Slot=Mission.admit(Player,Simulation);
            if (!Slot)
            {
                NewPlayer->ClientMessage(TEXT("Mission seats unavailable. Observing only."));
                return;
            }
            RuntimePlayers.assign(Player,Slot->id);
            Simulation.economy().open(Player);
            if (auto* Commander=Cast<ARTSCommander>(NewPlayer))
                Commander->ClientFunds(BalanceFor(Player),TEXT("Mission account opened"));
            UE_LOG(LogRTS,Display,TEXT("Mission slot=%s starter=%s type=%d player=%d"),
                UTF8_TO_TCHAR(Slot->id.c_str()),UTF8_TO_TCHAR(Slot->starter.c_str()),Slot->type,Player);
            return;
        }
        if (Simulation.outcome().started)
        {
            NewPlayer->ClientMessage(TEXT("Match already started. Observing only."));
            return;
        }
        const auto* Catalog=Cast<URTSEntityCatalog>(Rules);
        const int32 SlotIndex=bProfilesRequired ? Player-1 : NativeJoinIndex;
        if (ActiveLayout ? !ActiveLayout->Starts.IsValidIndex(SlotIndex) :
            (Catalog && SlotIndex>0 && !Catalog->AdditionalStarts.IsValidIndex(SlotIndex-1)))
        {
            NewPlayer->ClientMessage(TEXT("Catalog seats full. Observing only."));
            return;
        }
        if (!Simulation.openCatalogPlayer(Player))
        {
            NewPlayer->ClientMessage(TEXT("Could not open catalog account"));
            return;
        }
        RuntimePlayers.assign(Player,"Sandbox"+std::to_string(Player));
        if (auto* AccountOwner=Cast<ARTSCommander>(NewPlayer))
            AccountOwner->ClientFunds(BalanceFor(Player),TEXT("Account opened"));
        rts::Command Spawn{rts::Action::Spawn,Player,Starter,0};
        if (Catalog)
        {
            ++NativeJoinIndex;
            if (ActiveLayout)
            {
                const auto& Start=ActiveLayout->Starts[SlotIndex];
                Spawn.action=rts::Action::SpawnAt;
                Spawn.transform.position=ToModel(Start.Position);
                UE_LOG(LogRTS,Display,TEXT("RTS map seat=%s player=%d spawn=(%.0f,%.0f,%.0f)"),
                    *Start.StartId,Player,Start.Position.X,Start.Position.Y,Start.Position.Z);
            }
            else if (SlotIndex>0)
            {
                Spawn.action=rts::Action::SpawnAt;
                Spawn.transform.position=ToModel(Catalog->AdditionalStarts[SlotIndex-1]);
            }
        }
        // Count logins, including pending starters before the next simulation tick.
        if (!Rules && (GetNetMode()==NM_ListenServer || GetNetMode()==NM_DedicatedServer))
        {
            const int32 Slot=bProfilesRequired ? Player-1 : NativeJoinIndex;
            ++NativeJoinIndex;
            Spawn.action=rts::Action::SpawnAt;
            Spawn.transform.position={-480.*(Slot%8),480.*((Slot/8)%8),0.};
            if (GetNetMode()==NM_DedicatedServer)
            {
                UE_LOG(LogRTS,Display,TEXT("Dedicated join player=%d slot=%d local=%d"),
                    Player,Slot,NewPlayer->IsLocalController()?1:0);
            }
        }
        if (!Simulation.submit(Spawn))
        {
            UE_LOG(LogRTS,Warning,TEXT("Starter queue rejected"));
        }
        else if (!Rules && FParse::Param(FCommandLine::Get(),TEXT("RTSDepots")))
        {
            auto Position=Spawn.transform.position;
            Position.y-=400;
            if (!Simulation.submit({rts::Action::SpawnAt,Player,8,0,{Position,{}}}))
            {
                UE_LOG(LogRTS,Warning,TEXT("Depot queue rejected"));
            }
        }
#if WITH_DEV_AUTOMATION_TESTS
        if (!Rules && NativeJoinIndex==2 && FParse::Param(FCommandLine::Get(),TEXT("RTSHarvestSmoke")))
        {
            Simulation.submit({rts::Action::SpawnAt,Player,7,0,{{600,450,100},{}}});
            Simulation.submit({rts::Action::SpawnAt,Player,8,0,{{-600,450,100},{}}});
            Simulation.submit({rts::Action::SpawnAt,Player,4,0,{{-900,-600,0},{}}});
        }
#endif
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
    TRACE_CPUPROFILER_EVENT_SCOPE(RTS_AuthorityFrame);
    Super::Tick(DeltaSeconds);
    if (!DeploymentStopFile.IsEmpty() && FPlatformTime::Seconds()>=NextDeploymentCheck)
    {
        NextDeploymentCheck=FPlatformTime::Seconds()+1.0;
        if (IFileManager::Get().FileExists(*DeploymentStopFile))
        {
            UE_LOG(LogRTS,Display,TEXT("RTS deployment stopping"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (MatchLifecycle.ready() && GetWorld()->GetNetDriver())
        {
            UE_LOG(LogRTS,Display,TEXT("RTS deployment pulse match=%s port=%d mode=%s players=%d"),
                *RuntimeMatchId.ToString(),GetWorld()->URL.Port,InLobby()?TEXT("lobby"):TEXT("game"),GetNumPlayers());
        }
    }
    if (!MatchLifecycle.ready()) return;
    if (InLobby()) return;
    if (auto* PC=ReplayOwner.Get()) return PC->TickViewer(DeltaSeconds);
    if (SharedToken.IsValid()) TickShared();
    if (CampaignAdvanceDelay>=0 && (CampaignAdvanceDelay-=DeltaSeconds)<=0)
    {
        CampaignAdvanceDelay=-1;
        const FString Error=BeginCampaignTravel(false);
        if (!Error.IsEmpty()) UE_LOG(LogRTS,Warning,TEXT("Campaign transition refused: %s"),*Error);
        return;
    }
#if WITH_DEV_AUTOMATION_TESTS
    const uint64 Before=Simulation.time();
    const double Start=Performance ? FPlatformTime::Seconds() : 0.;
#endif
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(RTS_SimulationAdvance);
        Simulation.advance(DeltaSeconds,[this]{
            FinishSimulationTick();
#if WITH_DEV_AUTOMATION_TESTS
            // Run once on the simulation clock, even when multiple frames share a tick.
            if (ActiveLayout && Simulation.state().count(2) && Simulation.state().at(2).age==50 &&
                FParse::Param(FCommandLine::Get(),TEXT("RTSEffectSmoke")))
            {
                Simulation.damage(1,15);
                Simulation.damage(2,15);
            }
#endif
            if (auto* OwnerPC=ScriptOwner.Get())
            {
                PublishEvents();
                OwnerPC->PumpScript(true);
            }
        },[this]{ BeforeHistoryTick(); });
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (Performance)
        Performance->Sample(*GetWorld(),Simulation,Before,Start,FPlatformTime::Seconds());
#endif
    PublishEvents();
    CheckAutoSave();
    if (Mission.active() && Mission.definition().schema==2 && (ViewDelay-=DeltaSeconds)<=0)
    {
        ViewDelay=.25f;
        RefreshMissionViews();
    }
}

void ARTSMatch::PublishEvents()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(RTS_PublishEvents);
    for (const auto& Notice:Simulation.drainNotices())
    {
        for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        {
            auto* PC=Cast<ARTSCommander>(It->Get());
            const auto* PS=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
            if (PS && PS->GetPlayerId()==Notice.player)
                PC->ClientFunds(BalanceFor(Notice.player),UTF8_TO_TCHAR(Notice.text.c_str()));
        }
    }
    for (const auto& Receipt:Simulation.economy().drain())
    {
        for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        {
            auto* PC=Cast<ARTSCommander>(It->Get());
            const auto* PS=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
            if (!PS || PS->GetPlayerId()!=Receipt.player) continue;
            const TCHAR* Status=TEXT("No reservation");
            switch (Receipt.result)
            {
            case rts::TradeResult::Reserved: Status=TEXT("Reserved"); break;
            case rts::TradeResult::Refunded: Status=TEXT("Refunded"); break;
            case rts::TradeResult::Insufficient: Status=TEXT("Insufficient funds"); break;
            case rts::TradeResult::Converted: Status=TEXT("Converted"); break;
            case rts::TradeResult::StorageFull: Status=TEXT("Storage full"); break;
            case rts::TradeResult::Missing: break;
            }
            PC->ClientFunds(BalanceFor(Receipt.player),FString::Printf(TEXT("Trade %llu type %d: %s"),
                static_cast<unsigned long long>(Receipt.request),Receipt.type,Status));
            break;
        }
    }
    if (Presenter) Presenter->SetAnimationTick(Simulation.time());
    const auto Events=Simulation.drain();
#if WITH_DEV_AUTOMATION_TESTS
    // In the two-player fixture, wound the soldier in transit. After the
    // client's snapshot comparison and worker removal, kill the selected unit.
    if (!Rules && !Events.empty() && FParse::Param(FCommandLine::Get(),TEXT("RTSHarvestSmoke")))
    {
        for (const auto& Event:Events)
        {
            if (Event.result==rts::Result::Created && Event.id==7) Simulation.damage(7,45);
            if (Event.result==rts::Result::Removed && Event.id==2) Simulation.damage(7,105);
        }
    }
#endif
    const bool SightChanged=PublishedSight!=Simulation.sightChanged();
    const bool TerritoryChanged=PublishedTerritory!=Simulation.territoryChanged();
    const bool PublicChange=TerritoryChanged || std::any_of(Events.begin(),Events.end(),[](const auto& E)
    {
        return E.result==rts::Result::TreatyChanged || E.result==rts::Result::MatchStarted ||
            E.result==rts::Result::Defeated || E.result==rts::Result::Victory || E.result==rts::Result::Draw;
    });
    if (SightChanged || TerritoryChanged || !Events.empty())
    {
        if (!Presenter && GetNetMode()!=NM_DedicatedServer)
        {
            Presenter=GetWorld()->SpawnActor<ARTSVisuals>();
            if (Presenter) Presenter->SetAnimationTick(Simulation.time());
            if (Presenter && Rules)
                for (const auto& Type:Rules->Types) Presenter->Configure(*Type);
        }
        auto* State=GetGameState<ARTSSnapshotState>();
        const auto* PC=GetWorld()->GetFirstPlayerController();
        const auto* PS=PC && PC->IsLocalController() ? PC->GetPlayerState<APlayerState>() : nullptr;
        const int32 LocalId=PS ? PS->GetPlayerId() : -1;
        if (State && TerritoryChanged)
        {
            PublishedTerritory=Simulation.territoryChanged();
            State->Snapshot.PublishOutcome(Simulation);
            State->ForceNetUpdate();
        }
        const auto* Sight=Simulation.sight(LocalId);
        if (SightRules.mobile)
        {
            PublishedSight=Simulation.sightChanged();
            for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
            {
                auto* Commander=Cast<ARTSCommander>(It->Get());
                const auto* Identity=Commander ? Commander->GetPlayerState<APlayerState>() : nullptr;
                if (!Identity) continue;
                Commander->PrivateView.ProjectFor(Simulation,Identity->GetPlayerId(),IntelRules,Events,PublicChange);
                if (SightChanged || PublicChange) Commander->ForceNetUpdate();
            }
        }
        if (Sight && SightChanged)
        {
            // An idle entity can enter or leave sight when only a scout moved.
            for (auto It=LocalSight.begin();It!=LocalSight.end();)
            {
                if (Sight->live.count(It->first)) { ++It; continue; }
                if (Presenter) Presenter->Sync(It->first,nullptr,LocalId);
                It=LocalSight.erase(It);
            }
            for (auto Id:Sight->live)
            {
                const auto Unit=IntelRules.report(*Sight,LocalId,Simulation.state().at(Id));
                LocalSight.insert_or_assign(Id,Unit);
                if (Presenter) Presenter->Sync(Id,&Unit,LocalId);
            }
        }
        rts::presentChanges(Simulation,Events,[this,State,LocalId,Sight](rts::Id Id,const rts::Entity* Entity)
        {
            if (!SightRules.mobile && State) State->Snapshot.Apply(Simulation.time(),Id,Entity);
            if (SightRules.mobile)
            {
                if (!Entity || !IntelRules.permits(Sight,Id) || !Presenter) return;
                Entity=&LocalSight.insert_or_assign(Id,IntelRules.report(*Sight,LocalId,*Entity)).first->second;
            }
            if (Presenter) Presenter->Sync(Id,Entity,LocalId);
        });
    }
    // A result can change with no changed entity (for example, manual start).
    for (const auto& E:Events)
    {
        if (E.result!=rts::Result::TreatyChanged && E.result!=rts::Result::MatchStarted && E.result!=rts::Result::Defeated &&
            E.result!=rts::Result::Victory && E.result!=rts::Result::Draw) continue;
        if (auto* State=GetGameState<ARTSSnapshotState>())
        {
            State->Snapshot.PublishOutcome(Simulation);
#if WITH_DEV_AUTOMATION_TESTS
            if (E.result==rts::Result::TreatyChanged && Simulation.diplomacy().eastOffer==3 &&
                !Simulation.outcome().ended && FParse::Param(FCommandLine::Get(),TEXT("RTSAcceptTreatySmoke")))
                Simulation.requestTreaty(Simulation.diplomacy().west,3);
#endif
            CaptureCampaignOutcome();
            const auto* Host=GetWorld()->GetFirstPlayerController();
            const auto* HostState=Host && Host->IsLocalController() ? Host->GetPlayerState<APlayerState>() : nullptr;
            UE_LOG(LogRTS,Display,TEXT("%s"),*State->Snapshot.OutcomeText(HostState ? HostState->GetPlayerId() : -1));
            State->ForceNetUpdate();
        }
        break;
    }
    // One outcome per group. Include the first rejected ID if validation failed on the tick.
    TSet<int32> Delivered,StorageFull,StorageLost;
    TMap<int32,FString> JobNotice;
    TMap<TPair<int32,uint64>,FString> Outcomes;
    for (const auto& E : Events)
    {
        if (E.result==rts::Result::Training) JobNotice.Add(E.player,TEXT("Production reserved"));
        if (E.result==rts::Result::ProductionCancelled) JobNotice.Add(E.player,TEXT("Production refunded"));
        if (E.result==rts::Result::ExitBlocked) JobNotice.Add(E.player,TEXT("Production blocked"));
        if (E.result==rts::Result::Produced) JobNotice.Add(E.player,TEXT("Production completed"));
        if (E.result==rts::Result::Started) JobNotice.Add(E.player,TEXT("Construction reserved"));
        if (E.result==rts::Result::Completed) JobNotice.Add(E.player,TEXT("Construction completed"));
        if (E.result==rts::Result::Cancelled) JobNotice.Add(E.player,TEXT("Construction refunded"));
        if (E.result==rts::Result::Delivered) Delivered.Add(E.player);
        if (E.result==rts::Result::StorageFull) StorageFull.Add(E.player);
        if (E.result==rts::Result::StorageLost) StorageLost.Add(E.player);
        if (E.request)
        {
            auto& Status=Outcomes.FindOrAdd({E.player,E.request});
            if (E.result==rts::Result::Attacking || E.result==rts::Result::Training || E.result==rts::Result::ProductionCancelled ||
                E.result==rts::Result::RallySet || E.result==rts::Result::RallyCleared ||
                E.result==rts::Result::Started || E.result==rts::Result::Delivering || E.result==rts::Result::Gathering || E.result==rts::Result::Moving || E.result==rts::Result::Queued || E.result==rts::Result::Stopped)
            {
                if (Status.IsEmpty()) Status=TEXT("Accepted");
            }
            else if (!Status.StartsWith(TEXT("Rejected")))
                Status=FString::Printf(TEXT("Rejected #%llu (result=%d)"),static_cast<unsigned long long>(E.id),static_cast<int32>(E.result));
        }
        if (E.result==rts::Result::TrainingProgress || E.result==rts::Result::Progress || E.result==rts::Result::StockChanged || E.result==rts::Result::Moved) continue; // Snapshot and presentation only, avoid per-tick log spam.
        if (E.result==rts::Result::Cancelled || E.result==rts::Result::Removed || E.result==rts::Result::Expired)
        {
            for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
                if (auto* Commander=Cast<ARTSCommander>(It->Get()))
                    if (Commander->IsLocalController()) Commander->Picked.forget(E.id);
        }
#if !UE_BUILD_SHIPPING
        static const TCHAR* const Labels[]={TEXT("Created"),TEXT("Removed"),TEXT("Expired"),
            TEXT("Invalid"),TEXT("Missing"),TEXT("Forbidden"),TEXT("Teleported"),
            TEXT("Rotated"),TEXT("OutsideBounds"),TEXT("Restricted"),TEXT("Moving"),
            TEXT("Queued"),TEXT("Stopped"),TEXT("Arrived"),TEXT("Blocked"),TEXT("RouteFull"),TEXT("Moved"),
            TEXT("Gathering"),TEXT("StockChanged"),TEXT("CargoFull"),TEXT("Depleted"),TEXT("SourceLost"),TEXT("WrongResource"),
            TEXT("Delivering"),TEXT("Delivered"),TEXT("StorageFull"),TEXT("StorageLost"),TEXT("EmptyCargo"),TEXT("Returning"),
            TEXT("Started"),TEXT("Progress"),TEXT("Completed"),TEXT("Cancelled"),
            TEXT("Occupied"),TEXT("Unaffordable"),TEXT("Busy"),TEXT("NoSite"),
            TEXT("Training"),TEXT("TrainingProgress"),TEXT("ProductionCancelled"),TEXT("Produced"),
            TEXT("ExitBlocked"),TEXT("QueueFull"),TEXT("UnknownOrder"),TEXT("RallySet"),TEXT("RallyCleared"),
            TEXT("Damaged"),TEXT("Healed"),TEXT("FullHealth"),TEXT("Killed"),
            TEXT("Attacking"),TEXT("Fired"),TEXT("AttackEnded"),TEXT("InvalidTarget"),
            TEXT("MatchStarted"),TEXT("MatchNotReady"),TEXT("Defeated"),TEXT("Victory"),TEXT("Draw"),TEXT("AttributesChanged"),TEXT("TreatyChanged")};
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
    if (JobNotice.Num() || Delivered.Num() || StorageFull.Num() || StorageLost.Num())
    {
        for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        {
            auto* Commander=Cast<ARTSCommander>(It->Get());
            const auto* PS=Commander ? Commander->GetPlayerState<APlayerState>() : nullptr;
            if (!PS) continue;
            const int32 OwnerId=PS->GetPlayerId();
            FString Notice=JobNotice.FindRef(OwnerId);
            if (Delivered.Contains(OwnerId)) Notice+=TEXT(" Cargo delivered");
            if (StorageFull.Contains(OwnerId)) Notice+=TEXT(" Storage full. Excess cargo retained.");
            if (StorageLost.Contains(OwnerId)) Notice+=TEXT(" Depot lost. Cargo retained.");
            if (!Notice.IsEmpty()) Commander->ClientFunds(BalanceFor(OwnerId),Notice.TrimStart());
        }
    }
    if (Outcomes.Num())
        for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
            if (auto* Commander=Cast<ARTSCommander>(It->Get()))
                if (auto* PS=Commander->GetPlayerState<APlayerState>())
                    for (const auto& Pair:Outcomes)
                        if (Pair.Key.Key==PS->GetPlayerId())
                            Commander->ClientOrderResult(Pair.Key.Value,Pair.Value);
}

ARTSMatch* ARTSCommander::Diagnostics()
{
#if !UE_BUILD_SHIPPING
    if (IsLocalController() && HasAuthority())
        if (auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>(); Match && Match->MatchLifecycle.ready() && !Match->InLobby()) return Match;
#endif
    ClientMessage(TEXT("Diagnostics require a local development host."));
    return nullptr;
}

void ARTSCommander::RTSAIStatus()
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    const auto& Profile=Match->Simulation.computerProfile();
    if (!Profile.enabled()) return SpatialMessage(TEXT("AI inactive"));
    const auto& Stats=Match->Simulation.computerStats();
    SpatialMessage(FString::Printf(TEXT("AI East=%s decisions=%llu moves=%llu attacks=%llu rejected=%llu lastTick=%llu"),
        UTF8_TO_TCHAR(Profile.id.c_str()),static_cast<unsigned long long>(Stats.decisions),
        static_cast<unsigned long long>(Stats.moves),static_cast<unsigned long long>(Stats.attacks),
        static_cast<unsigned long long>(Stats.rejected),static_cast<unsigned long long>(Stats.lastTick)));
    if (Profile.strategic())
        SpatialMessage(FString::Printf(TEXT("Strategy East=%s research=%llu builds=%llu training=%llu gathers=%llu assault=%d"),
            UTF8_TO_TCHAR(Profile.id.c_str()),static_cast<unsigned long long>(Stats.studies),
            static_cast<unsigned long long>(Stats.builds),static_cast<unsigned long long>(Stats.training),
            static_cast<unsigned long long>(Stats.gathers),Stats.attacking ? 1 : 0));
}

void ARTSCommander::RTSLabels()
{
    bShowLabels=!bShowLabels;
    ClientMessage(bShowLabels ? TEXT("Entity labels on") : TEXT("Entity labels off"));
}

void ARTSCommander::RTSAnimation(int32 EntityNumber)
{
    if (!IsLocalController()) return;
    auto* View=ReplayMeshes ? ReplayMeshes.Get() : LocalMeshes();
    const FString Status=View ? View->AnimationStatus(EntityNumber) : TEXT("unavailable");
    SpatialMessage(FString::Printf(TEXT("Animation #%d %s"),EntityNumber,*Status));
}

void ARTSCommander::RTSAnimations(int32 Enabled)
{
    if (!IsLocalController()) return;
    auto* View=ReplayMeshes ? ReplayMeshes.Get() : LocalMeshes();
    if (View && (Enabled==0 || Enabled==1)) View->EnableAnimations(Enabled!=0);
    else SpatialMessage(TEXT("Use RTSAnimations 0 or 1 with an active view"));
}

void ARTSCommander::RTSVisuals()
{
    if (IsLocalController())
    {
        const auto* View=LocalMeshes();
        SpatialMessage(FString::Printf(TEXT("Presented %d entities, %d mesh instances"),
            View ? View->Count() : 0,View ? View->InstanceCount() : 0));
    }
}

void ARTSCommander::RTSHelp()
{
    ClientMessage(TEXT("RTSAudio | RTSVolume channel 0-100 | RTSMute channel 0 or 1"));
    ClientMessage(TEXT("RTSAnimation id | RTSAnimations 0 or 1 | RTSEffects 0 or 1 | RTSEffectStats"));
    ClientMessage(TEXT("Factory: P / RTSProduce | RMB / RTSRally X Y Z | RTSClearRally | RTSProduction | RTSCancelProduction order"));
    ClientMessage(TEXT("V Outpost | Shift+V Factory | B Confirm | RTSPreview key X Y Z | RTSBuild key X Y Z | RTSCancelBuild | RTSSites"));
    ClientMessage(TEXT("RTSGather depositID | RTSDeliver depotID | RTSHarvest | Right-click a deposit or depot"));
    ClientMessage(TEXT("RTSResources | RTSCost key | RTSBuy key | RTSRefund key"));
    ClientMessage(TEXT("RTSRules | RTSOrders <key> | RTSOrder <id> | RTSOrderAt <id> X Y Z | RTSOrderOn <id> TargetId"));
    ClientMessage(TEXT("RTSType <key> | 1 vehicle 2 beacon 3 worker 4 factory 5 soldier (native)"));
    ClientMessage(TEXT("RTSAIStatus | RTSTerritory | RTSIntelligence | RTSNetStats | RTSNetEntities | RTSNetCompare | RTSNetOverlay | RTSNetReset"));
    ClientMessage(TEXT("RTSScripts | RTSRun <name> | RTSCancelScript"));
    ClientMessage(TEXT("RTSAddSelection ID | RTSFormation Default/Line/Wedge/Column/Free"));
    ClientMessage(TEXT("RTSMove X Y Z | RTSQueueMove X Y Z | RTSStop | RTSRoutes | RTSNavigation"));
    ClientMessage(TEXT("RTSSelect id | RTSSelection | RTSClearSelection | RTSSaveGroup n | RTSRecallGroup n | RTSFocusSelection"));
    ClientMessage(TEXT("RTSLabels | RTSVisuals | RTSMap | RTSTerrain X Y"));
    ClientMessage(TEXT("F7 Settings | RTSSettings | RTSSettingsPreset Standard or Comfort"));
    ClientMessage(TEXT("RTSCamera | RTSFocus X Y Z | RTSResetCamera | RTSEdgeScroll | RTSGrid"));
    ClientMessage(TEXT("RTSVariables | RTSVariable id | RTSTimers | RTSTimer id"));
    ClientMessage(TEXT("Host: RTSSetVariable id value | RTSAddVariable id delta | RTSStartTimer id ticks"));
    ClientMessage(TEXT("RTSCampaignChoices | RTSCampaignChoose id"));
    ClientMessage(TEXT("RTSSessionInfo"));
    ClientMessage(TEXT("RTSReplay | RTSReplayOpen slot | RTSReplayPlay | RTSReplayPause | RTSReplaySeek tick | RTSReplayStep +/-1 | RTSReplaySpeed rate | RTSReplayStatus | RTSReplayClose"));
    ClientMessage(TEXT("Host: RTSHistoryStart | RTSHistoryStop | RTSHistory | RTSHistoryVerify | RTSHistorySave slot | RTSHistoryVerifyFile slot"));
    ClientMessage(TEXT("Standalone: RTSSave slot | RTSLoad slot | RTSLoadBackup slot | RTSSaves | RTSQuickSave | RTSQuickLoad"));
    ClientMessage(TEXT("RTSCampaignSave slot | RTSCampaignSaves | RTSCampaignResume slot"));
    ClientMessage(TEXT("RTSBriefing | RTSDebrief | RTSBeginMission | RTSReportPanel (I)"));
    ClientMessage(TEXT("RTSSubtitles | RTSDialogueStatus"));
    ClientMessage(TEXT("RTSCinematicPlay | RTSCinematicSkip | RTSCinematicCancel | RTSCinematicStatus | RTSSequencePreview id"));
    ClientMessage(TEXT("RTSCameraShot seconds yaw pitch distance fov | RTSCameraReturn"));
    ClientMessage(TEXT("RTSCampaigns | RTSCampaignValidate id | RTSCampaignLoad id | RTSCampaignStart id | RTSCampaignMissions | RTSCampaignStatus | RTSCampaignHistory | RTSCampaignNext | RTSCampaignRetry | RTSCampaignAbort"));
    ClientMessage(TEXT("Host: RTSPauseTimer id | RTSResumeTimer id | RTSStopTimer id | RTSResetTimer id"));
    ClientMessage(TEXT("RTSMissionView | RTSMissionPanel (next page / hide / show)"));
    ClientMessage(TEXT("Host: RTSMissions | RTSMissionInfo | RTSMissionStatus | RTSMissionRoster | RTSMissionValidate | RTSObjectives | RTSObjective ID | RTSRegions | RTSRegion ID | RTSTriggers | RTSTrigger ID | RTSGroups"));
    ClientMessage(TEXT("Reference: click a worker, right-click a deposit. Use the bottom commands to build and train."));
    ClientMessage(TEXT("RTSOutcome | Host: RTSStartMatch 0 (elimination) or RTSStartMatch buildingKey"));
    ClientMessage(TEXT("Right-click enemy | RTSAttack id | RTSStop | RTSCombat | Host: RTSSpawnEnemy key X Y Z"));
    ClientMessage(TEXT("RTSHealth id | Development host: RTSDamage id amount | RTSHeal id amount"));
    ClientMessage(TEXT("RTSRemove <id>  |  Host: RTSSpawn <key>, RTSPause, RTSStep, RTSResume, RTSStats, RTSHUD"));
    ClientMessage(TEXT("RTSSpawnAt key X Y Z | RTSPosition id | RTSTeleport id X Y Z | RTSRotate id Pitch Yaw Roll"));
    ClientMessage(TEXT("RTSBounds | RTSNearby X Y Z Radius | RTSNearby2D X Y Radius"));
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

void ARTSCommander::RTSRules()
{
    const auto* Match=Diagnostics();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS) return;
    const auto& Model=Match->Simulation;
    if (Model.ruleBook().rules.empty()) return SpatialMessage(TEXT("No catalog rules"));
    for (const auto& Row:Model.ruleBook().rules)
        SpatialMessage(FString::Printf(TEXT("Rule %s %s tick=%llu"),UTF8_TO_TCHAR(Row.first.c_str()),
            Model.meets(PS->GetPlayerId(),Row.first) ? TEXT("pass") : TEXT("fail"),uint64(Model.time())));
}

void ARTSCommander::RTSType(int32 TypeKey)
{
    const auto* Authority=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* Catalog=Authority ? Authority->Rules.Get() : RemoteRules.Get();
    if (Catalog)
        for (const auto& Item:Catalog->Types)
            if (const auto* Named=Cast<URTSCatalogEntity>(Item); Named && Named->Key==TypeKey)
                SpatialMessage(FString::Printf(TEXT("Entity %s | %s | %s"),*Named->EntityId,
                    *Named->DisplayName.ToString(),*Named->Description.ToString()));
    auto Describe=[this](const rts::Definition& Type)
    {
        using C=rts::Capability;
        const auto& A=Type.attributes;
        FString Abilities;
        if (Type.supports(C::Move)) Abilities+=TEXT(" Move");
        if (Type.supports(C::Gather)) Abilities+=TEXT(" Gather");
        if (Type.supports(C::Build)) Abilities+=TEXT(" Build");
        if (Type.storage) Abilities+=TEXT(" Storage");
        if (Type.supports(C::Produce)) Abilities+=TEXT(" Produce");
        if (Type.supports(C::Attack)) Abilities+=TEXT(" Attack");
        if (Type.attributes.productKey) Abilities+=FString::Printf(TEXT(" TrainingTicks=%d"),Type.productionTicks);
        if (Type.buildWork) Abilities+=FString::Printf(TEXT(" Buildable Work=%d HalfWidth=%.1f"),Type.buildWork,Type.halfWidth);
        SpatialMessage(FString::Printf(TEXT("Type %d:%s | MaxHP=%d Speed=%.1f Cargo=%d Gather=%d Build=%d Product=%d Damage=%d Range=%.1f Cooldown=%d"),
            Type.key,Abilities.IsEmpty()?TEXT(" None"):*Abilities,A.maxHealth,Type.spatial.stationary?0.:Type.speed,
            A.cargoCapacity,A.gatherRate,A.buildRate,A.productKey,A.damage,A.rangeCm,A.cooldownTicks));
    };
    if (const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>())
    {
        if (const auto* Type=Match->Simulation.definition(TypeKey)) return Describe(*Type);
    }
    else if (RemoteRules)
    {
        for (const auto& Item:RemoteRules->Types)
            if (Item && Item->Key==TypeKey) return Describe(Item->ToDefinition());
    }
    else
    {
        for (const auto& Type:rts::prototypeTypes())
            if (Type.key==TypeKey) return Describe(Type);
    }
    SpatialMessage(TEXT("Unknown RTS type key"));
}

void ARTSCommander::RTSVersion()
{
    constexpr auto V=rts::runtimeVersion;
    SpatialMessage(FString::Printf(TEXT("RTS version simulation=%d protocol=%d content=%d wire=%d"),
        V.simulation,V.protocol,V.content,V.wire()));
}

void ARTSCommander::RTSCompatibility(int32 SimulationVersion,int32 ProtocolVersion,int32 ContentVersion)
{
    const auto* Problem=rts::runtimeVersion.mismatch({SimulationVersion,ProtocolVersion,ContentVersion});
    SpatialMessage(Problem ? FString(TEXT("RTS incompatible: "))+UTF8_TO_TCHAR(Problem) : FString(TEXT("RTS compatible")));
}

void ARTSCommander::RTSMatchInfo()
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!State || !State->RuntimeMatchId.IsValid() || !PS) return SpatialMessage(TEXT("Match identity pending"));
    FString Line=FString::Printf(TEXT("RTS match=%s owner=%d"),*State->RuntimeMatchId.ToString(),PS->GetPlayerId());
    if (const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>())
        Line+=FString(TEXT(" seat="))+UTF8_TO_TCHAR(Match->RuntimePlayers.seatFor(PS->GetPlayerId()).c_str());
    SpatialMessage(Line);
}

void ARTSCommander::RTSSimulationInfo()
{
    if (const auto* Match=Diagnostics())
    {
        const auto& Model=Match->Simulation;
        SpatialMessage(FString::Printf(TEXT("RTS phase=%s tick=%llu hz=%d nextEntity=%llu admitted=%llu processed=%llu queued=%llu"),
            UTF8_TO_TCHAR(rts::phaseName(Model.phase())),Model.time(),Model.rate(),Model.nextEntityId(),
            Model.lastSequence(),Model.processedSequence(),static_cast<unsigned long long>(Model.queued())));
    }
}

void ARTSCommander::RTSStateHash()
{
    if (const auto* Match=Diagnostics())
        SpatialMessage(FString::Printf(TEXT("RTS state tick=%llu hash=%016llX"),
            Match->Simulation.time(),Match->Simulation.diagnosticHash()));
}

void ARTSCommander::RTSStats()
{
    if (auto* M=Diagnostics())
    {
        const FString Line=(M->Simulation.outcome().ended ? FString(TEXT("Finished | ")) : M->Simulation.isPaused()? FString(TEXT("Paused | ")) : FString(TEXT("Running | ")))+M->Summary();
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
    if (bAwaitingStart) return RTSBeginMission();
    if (auto* M=Diagnostics()) M->Simulation.setPaused(false);
}

void ARTSCommander::RTSStep()
{
    if (auto* M=Diagnostics())
    {
        if (M->Simulation.phase()==rts::Phase::Paused) M->BeforeHistoryTick();
        if (M->Simulation.step())
        {
            M->FinishSimulationTick();
            M->PublishEvents();
            M->CheckAutoSave();
            if (auto* OwnerPC=M->ScriptOwner.Get()) OwnerPC->PumpScript(true);
        }
        else ClientMessage(M->Simulation.outcome().ended ? TEXT("Match finished.") : TEXT("Use RTSPause before RTSStep."));
    }
}

void ARTSDebugHUD::DrawHUD()
{
    if (const auto* PC=Cast<ARTSCommander>(GetOwningPlayerController()); PC && PC->Cinematic.active())
    {
        if (Canvas) DrawSubtitle(*PC);
        if (Canvas) DrawText(PC->PlaybackPrompt(),FLinearColor::White,20,Canvas->ClipY-42);
        return;
    }
    Super::DrawHUD();
    auto* Commander=Cast<ARTSCommander>(GetOwningPlayerController());
    if (Canvas && Commander && Commander->bSettingsOpen) return DrawSettings(*Commander);
    if (Canvas && Commander && Commander->LobbyView.Revision) return DrawLobby(*Commander);
    if (Canvas && Commander && Commander->ViewerSession) return DrawReplay(*Commander);
    const bool Report=Canvas && Commander && Commander->bReportOpen &&
        Commander->Pad.page==rts::pad::Page::Field;
    if (Report && (Commander->bAwaitingStart || Commander->MissionReport.Tick))
    {
        DrawReport(*Commander);
        return;
    }
    if (Canvas && Commander && Commander->bStrategyOpen) return DrawStrategies(*Commander);
    if (Canvas && Commander)
        if (const auto* Profile=Commander->CommandProfile())
        {
            DrawCommandPanel(*Commander,*Profile);
            if (Commander->Pad.active) DrawPad(*Commander);
            return;
        }
    DrawSimulation();
    if (Canvas && Commander && Commander->CanBrowseStrategies() && Commander->Pad.page==rts::pad::Page::Field)
        DrawStrategies(*Commander);
    if (Report) DrawReport(*Commander);
    if (Canvas)
        if (const auto* Local=Cast<ARTSCommander>(GetOwningPlayerController()))
            if (Local->Pad.active) DrawPad(*Local);
}

void ARTSDebugHUD::DrawSimulation()
{
#if !UE_BUILD_SHIPPING
    if (Canvas)
        if (const auto* Local=Cast<ARTSCommander>(GetOwningPlayerController()))
            if (Local->Preferences.data[rts::prefs::Grid]) DrawCameraGrid(*Local);
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Canvas) return;
    const auto* PC=GetOwningPlayerController();
    const auto* PS=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
    const int32 LocalId=PS ? PS->GetPlayerId() : -1;
    const auto* Local=Cast<ARTSCommander>(PC);
    if (Match && Local && Local->bShowNavigation) DrawNavigation(*Local,*Match);
    if (Local) DrawSelection(*Local);
    if (Local && Local->PreviewWidth>0)
    {
        const double R=Local->PreviewWidth;
        const FVector Corners[]={{-R,-R,0},{R,-R,0},{R,R,0},{-R,R,0}};
        const auto Color=Local->bPreviewValid ? FLinearColor::Green : FLinearColor::Red;
        for (int32 I=0;I<4;++I)
        {
            FVector2D A,B;
            if (Local->ProjectWorldLocationToScreen(Local->PreviewPoint+Corners[I],A,true) &&
                Local->ProjectWorldLocationToScreen(Local->PreviewPoint+Corners[(I+1)%4],B,true))
                DrawLine(A.X,A.Y,B.X,B.Y,Color,3);
        }
    }
    if (Local && !Local->MissionNotice.IsEmpty() && GetWorld()->GetTimeSeconds()<Local->MissionNoticeUntil)
    {
        float W=0,H=0;
        GetTextSize(Local->MissionNotice,W,H);
        const float NoticeScale=FMath::Min(1.25f,0.85f*Canvas->SizeX/FMath::Max(W,1.f));
        const float Left=(Canvas->SizeX-W*NoticeScale)*.5f,Top=Canvas->SizeY*.18f;
        DrawRect(FLinearColor(.015f,.04f,.07f,.9f),Left-12,Top-6,W*NoticeScale+24,H*NoticeScale+12);
        DrawText(Local->MissionNotice,FLinearColor(.6f,1.f,.85f),Left,Top,nullptr,NoticeScale);
    }
    if (Local && !Local->bReportOpen) DrawMission(*Local);
    if (Local && Local->bReference) return DrawReference(*Local,LocalId);
    if (Local && !Local->Funds.IsEmpty() && (!Match || Match->bPanelVisible))
    {
        TArray<FString> Balances;
        Local->Funds.ParseIntoArray(Balances,TEXT(" | "),true);
        const int32 Columns=Canvas->ClipX<1200?2:3;
        for (int32 Start=0;Start<Balances.Num();Start+=Columns)
        {
            FString Line;
            for (int32 I=Start;I<FMath::Min(Start+Columns,Balances.Num());++I)
            {
                if (!Line.IsEmpty()) Line+=TEXT(" | ");
                Line+=Balances[I];
            }
            float Width=0,Height=0;
            GetTextSize(Line,Width,Height);
            const float Scale=FMath::Min(1.f,Canvas->ClipX*.44f/FMath::Max(1.f,Width));
            const float X=Canvas->ClipX-25-Width*Scale;
            const float Y=62+(Start/Columns)*(Height+14);
            DrawRect(FLinearColor(.012f,.023f,.044f,.95f),X-10,Y,Width*Scale+20,Height*Scale+14);
            DrawText(Line,FLinearColor(.4f,1.f,.82f),X,Y+7,nullptr,Scale);
        }
    }
    if (Local && Local->bShowLabels)
    {
        FVector Eye;
        FRotator Rotation;
        Local->GetPlayerViewPoint(Eye,Rotation);
        const auto* Catalog=Match ? Match->Rules.Get() : Local->RemoteRules.Get();
        auto ResourceLabel=[Catalog](int32 Key) -> FString
        {
            if (Catalog && !Catalog->Resources.IsEmpty())
            {
                for (const auto& Resource:Catalog->Resources)
                    if (Resource.Key==Key) return Resource.Label.ToString();
            }
            else
            {
                if (Key==1) return TEXT("Metal");
                if (Key==2) return TEXT("Energy");
            }
            return FString::Printf(TEXT("R%d"),Key);
        };
        int32 Drawn=0;
        for (const auto& Pair:Local->LocalEntities())
        {
            const auto& E=Pair.second;
            const auto& P=E.transform.position;
            const FVector Position(P.x,P.y,P.z);
            if (((Position-Eye)|Rotation.Vector())<=0) continue;
            const FVector Pixel=Project(Position);
            if (Pixel.X<0 || Pixel.X>=Canvas->ClipX || Pixel.Y<0 || Pixel.Y>=Canvas->ClipY) continue;
            FString Text=FString::Printf(TEXT("#%llu  P%d  K%d"),
                static_cast<unsigned long long>(Pair.first),E.owner,E.key);
            if (Catalog)
                for (const auto& Item:Catalog->Types)
                    if (const auto* Named=Cast<URTSCatalogEntity>(Item); Named && Named->Key==E.key)
                    {
                        Text+=TEXT("  ")+Named->DisplayName.ToString();
                        break;
                    }
            const auto& H=E.harvest;
            if (H.depositKey)
                Text=FString::Printf(TEXT("#%llu  %s stock %d"),static_cast<unsigned long long>(Pair.first),*ResourceLabel(H.depositKey),H.remaining);
            Text+=FString::Printf(TEXT("  HP %d/%d"),E.health,E.maxHealth);
            if (E.attackTarget) Text+=FString::Printf(TEXT("  Attack #%llu"),static_cast<unsigned long long>(E.attackTarget));
            if (H.cargo) Text+=FString::Printf(TEXT("  Cargo %d %s"),H.cargo,*ResourceLabel(H.cargoKey));
            const auto& Queue=E.production;
            if (!Queue.orders.empty())
                Text+=FString::Printf(TEXT("  #%llu %d/%d (%d)%s"),static_cast<unsigned long long>(Queue.orders.front()),
                    Queue.done,Queue.required,static_cast<int32>(Queue.orders.size()),Queue.blocked ? TEXT(" BLOCKED") : TEXT(""));
            if (E.site.builder) Text+=FString::Printf(TEXT("  Build %d/%d%s"),E.site.done,E.site.required,
                E.site.done==E.site.required ? TEXT(" Waiting for clearance") : TEXT(""));
            if (H.storage) Text+=TEXT("  Depot");
            if (H.destination) Text+=FString::Printf(TEXT("  -> Depot #%llu"),static_cast<unsigned long long>(H.destination));
            else if (H.source) Text+=FString::Printf(TEXT("  -> #%llu"),static_cast<unsigned long long>(H.source));
            float Width=0,Height=0;
            GetTextSize(Text,Width,Height);
            const double Radius=Local->LocalMeshes() ? Local->LocalMeshes()->LabelRadius(E.key) : 168.;
            const FVector Offset=Rotation.RotateVector(FVector::UpVector)*Radius;
            const float X=Pixel.X-Width*.5f;
            const float Y=(H.depositKey || E.site.required) ? Project(Position+Offset).Y-Height-9.f : Project(Position-Offset).Y+9.f;
            if (Y<0 || Y+Height>=Canvas->ClipY) continue;
            DrawRect(FLinearColor(.006f,.013f,.03f,.92f),X-6,Y-3,Width+12,Height+6);
            DrawText(Text,E.owner==LocalId?FLinearColor(.25f,1.f,.77f):FLinearColor(1.f,.7f,.2f),X,Y);
            if (++Drawn>=128) break;
        }
    }
    const float NetY=Canvas->ClipY-(Local && Local->Preferences.data[rts::prefs::Grid] ? 82.f : 45.f);
    if (Local && Local->bNetOverlay)
        if (const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>())
        {
            const FString Net=FString::Printf(TEXT("%s  |  received %llu  |  smoothing %d"),
                *State->View().Summary(),static_cast<unsigned long long>(State->View().Received),
                static_cast<int32>(Local->Remote.active.size()));
            DrawRect(FLinearColor(.01f,.03f,.06f,.9f),14,NetY,500,32);
            DrawText(Net,FLinearColor::White,24,NetY+7);
        }
    if (const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>())
    {
        const auto* Header=State->View().Header();
        if (Header && Header->StartedAt)
        {
            const FString Banner=State->View().OutcomeText(LocalId);
            float Width=0,Height=0;
            GetTextSize(Banner,Width,Height);
            const float Scale=FMath::Min(1.25f,Canvas->ClipX*.8f/FMath::Max(Width,1.f));
            const float X=(Canvas->ClipX-Width*Scale)*.5f;
            const float Y=Canvas->ClipY*.79f;
            DrawRect(FLinearColor(.01f,.03f,.06f,.94f),X-12,Y-6,Width*Scale+24,Height*Scale+12);
            DrawText(Banner,FLinearColor::White,X,Y,nullptr,Scale);
        }
    }
    if (!Match || !Match->bPanelVisible || (Local && Local->Pad.active)) return;
    const auto& Sim=Match->Simulation;
    const float S=FMath::Min(1.35f,FMath::Min(Canvas->ClipX/1100.f,Canvas->ClipY/455.f));
    if (S<=0) return;
#if WITH_DEV_AUTOMATION_TESTS
    if (Local && Local->Picked.ids().size()==2 && Local->Preferences.data[rts::prefs::Grid] && Local->bNetOverlay &&
        FParse::Param(FCommandLine::Get(),TEXT("RTSDisplaySmoke")))
    {
        const bool Fits=468*S<Canvas->ClipX-315 && 392*S<NetY && NetY+32<Canvas->ClipY-40;
        if (Fits) { UE_LOG(LogTemp,Display,TEXT("RTS HUD bounds passed %dx%d"),Canvas->SizeX,Canvas->SizeY); }
        else { UE_LOG(LogTemp,Error,TEXT("RTS HUD overlap")); }
    }
#endif
    const FLinearColor Ink(.93f,.96f,1.f), Muted(.55f,.69f,.8f), Mint(.18f,.95f,.70f), Gold(1.f,.68f,.19f);
    const auto Accent=Sim.isPaused()?Gold:Mint;
    auto Label=[&](float X,float Y,const FString& Text,FLinearColor Color) {
        DrawText(Text,Color,X*S,Y*S,nullptr,S);
    };
    DrawRect(FLinearColor(.012f,.023f,.044f,.94f),12*S,12*S,456*S,380*S);
    DrawRect(Accent,12*S,12*S,4*S,380*S);
    Label(28,23,TEXT("RTS  /  SIMULATION"),Ink);
    Label(212,23,FString::Printf(TEXT("HOST P%d"),LocalId),Muted);
    Label(360,23,Sim.outcome().ended ? TEXT("FINISHED") : Sim.isPaused()?TEXT("PAUSED"):TEXT("RUNNING"),Accent);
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
    if (!Index) Label(28,104,Sim.outcome().ended ?
        TEXT("Match finished. Start a new session to play again.") :
        TEXT("No active entities. Try RTSSpawn 1."),Muted);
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSLargeScale,"RTS.Foundation.LargeScale",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSLargeScale::RunTest(const FString& Parameters)
{
    rts::Model Model;
    if (!TestTrue(TEXT("Configure armies"),Model.configure(20,rts::referenceTypes()) &&
        Model.bindNavigation({5,600,90,4}) && Model.setPaused(true))) return false;
    constexpr int32 Count=1024;
    for (int32 Side=0;Side<2;++Side)
    {
        for (int32 I=0;I<Count;++I)
        {
            const double X=(I%32-16)*250.,Y=(I/32-16)*250.;
            if (!Model.submit({rts::Action::SpawnAt,Side+1,3,0,{{X,Y,0},{}}})) return false;
        }
        const auto Sequence=Model.lastSequence();
        TestTrue(TEXT("Full queue rejects without consuming a sequence"),
            !Model.submit({rts::Action::Spawn,1,3,0}) && Sequence==Model.lastSequence());
        if (!Model.step()) return false;
        Model.drain();
    }
    int32 Arrivals=0;
    for (int32 Frame=0;Frame<41;++Frame)
    {
        if (Frame<2)
        {
            for (int32 I=0;I<Count;++I)
            {
                const double X=(I%32-16)*250.,Y=(I/32-16)*250.+(Frame ? -700. : 700.);
                if (!Model.submit({rts::Action::Move,Frame+1,0,rts::Id(Frame*Count+I+1),{{X,Y,0},{}}})) return false;
            }
        }
        if (!Model.step()) return false;
        for (const auto& Event:Model.drain())
            if (Event.result==rts::Result::Arrived) ++Arrivals;
    }
    TestEqual(TEXT("Both armies arrive through overlapping opposing traffic"),Arrivals,Count*2);
    TestTrue(TEXT("All accepted orders processed"),Model.state().size()==Count*2 &&
        !Model.queued() && Model.processedSequence()==Model.lastSequence());
    return !HasAnyErrors();
}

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

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSSpatialTest,"RTS.Foundation.Spatial",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSSpatialTest::RunTest(const FString& Parameters)
{
    rts::Model M;
    if (!TestTrue(TEXT("Spatial configuration"),M.configure(20,{{1,0}}))) return false;
    M.setPaused(true);
    M.submit({rts::Action::SpawnAt,7,1,0,{ToModel(FVector(3,4,12)),{}}});
    M.step();
    if (!TestTrue(TEXT("XYZ exact radius"),M.nearby({},13).size()==1)) return false;
    TestTrue(TEXT("Height matters"),M.nearby({},5).empty() &&
        M.nearby({},5,rts::DistanceMode::XY).size()==1);
    const FQuat Q=FRotator(15,90,-30).Quaternion();
    M.submit({rts::Action::Rotate,7,0,1,{{},{Q.X,Q.Y,Q.Z,Q.W}}});
    M.submit({rts::Action::Teleport,8,0,1,{{0,0,0},{}}});
    M.step();
    const auto& Entity=M.state().at(1);
    const auto& R=Entity.transform.rotation;
    TestTrue(TEXT("Orientation round trip"),FQuat(R.x,R.y,R.z,R.w).Equals(Q,1e-8));
    TestTrue(TEXT("Owner protected"),Entity.transform.position.z==12 &&
        M.drain().back().result==rts::Result::Forbidden);
    return !HasAnyErrors();
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSCapabilitiesTest,"RTS.Foundation.Capabilities",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSCapabilitiesTest::RunTest(const FString& Parameters)
{
    auto* Asset=NewObject<URTSEntityDefinition>();
    Asset->Key=41;
    Asset->GatherRate=4;
    rts::Model Model;
    TestFalse(TEXT("Partial gathering definition"),Model.configure(20,{Asset->ToDefinition()}));
    Asset->CargoCapacity=30;
    Asset->BuildRate=2;
    Asset->MaxHealth=90;
    TestTrue(TEXT("Worker asset accepted"),Model.configure(20,{Asset->ToDefinition()}));
    const auto* Type=Model.definition(41);
    TestTrue(TEXT("Shared attributes"),Type && Type->attributes.maxHealth==90 &&
        Type->supports(rts::Capability::Gather) && Type->supports(rts::Capability::Build));
    return !HasAnyErrors();
}
#endif
