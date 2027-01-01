#include "RTSMission.h"
#include "RTSCampaignDefinition.h"
#include "RTSMissionCatalog.h"
#include "RTSMissionDefinition.h"
#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#if WITH_EDITOR
#include "UObject/SavePackage.h"
#endif

rts::MissionDefinition URTSMissionDefinition::ToMission() const
{
    rts::MissionDefinition Result;
    Result.id=TCHAR_TO_UTF8(*MissionId);
    Result.title=TCHAR_TO_UTF8(*DisplayName.ToString());
    Result.description=TCHAR_TO_UTF8(*Description.ToString());
    Result.map=TCHAR_TO_UTF8(*Level.ToSoftObjectPath().GetLongPackageName());
    Result.schema=SchemaVersion;
    Result.headquartersMatch=bHeadquartersMatch;
    Result.allowObservers=bAllowObservers;
    auto Field=[](const FRTSStateField& Item)->rts::StateField {
        return {TCHAR_TO_UTF8(*Item.Id),static_cast<rts::Audience>(Item.Visibility),TCHAR_TO_UTF8(*Item.SlotId)};
    };
    for (const auto& Item:Variables)
        Result.variables.push_back({Field(Item),static_cast<rts::ValueKind>(Item.Kind),TCHAR_TO_UTF8(*Item.InitialValue)});
    for (const auto& Item:Timers)
        Result.timers.push_back({Field(Item),Item.DurationTicks,Item.bRepeat,Item.bAutoStart});
    for (const auto& Item:Groups)
    {
        rts::MissionGroup Group{TCHAR_TO_UTF8(*Item.Id),TCHAR_TO_UTF8(*Item.SlotId),{}};
        for (const auto& Member:Item.Members)
            Group.members.push_back({Member.TypeKey,{Member.Position.X,Member.Position.Y,Member.Position.Z}});
        Result.groups.push_back(std::move(Group));
    }
    for (const auto& Item:Outcomes)
        Result.outcomes.push_back({TCHAR_TO_UTF8(*Item.Id),Item.Priority,static_cast<rts::OutcomeWhen>(Item.When),
            static_cast<rts::MissionResult>(Item.Result),TCHAR_TO_UTF8(*Item.SourceId),
            TCHAR_TO_UTF8(*Item.Value),TCHAR_TO_UTF8(*Item.WinnerSlot)});
    for (const auto& Item:Triggers)
    {
        rts::TriggerSpec Rule{TCHAR_TO_UTF8(*Item.Id),static_cast<rts::TriggerEvent>(Item.Event),
            TCHAR_TO_UTF8(*Item.SourceId),Item.bOnce,Item.DelayTicks};
        for (const auto& Condition:Item.Conditions)
            Rule.conditions.push_back({TCHAR_TO_UTF8(*Condition.Variable),
                static_cast<rts::TriggerCompare>(Condition.Comparison),TCHAR_TO_UTF8(*Condition.Value)});
        for (const auto& Action:Item.Actions)
            Rule.actions.push_back({static_cast<rts::TriggerOp>(Action.Operation),
                TCHAR_TO_UTF8(*Action.Target),TCHAR_TO_UTF8(*Action.Value),
                {Action.Destination.X,Action.Destination.Y,Action.Destination.Z},Action.ResourceKey});
        Result.triggers.push_back(std::move(Rule));
    }
    for (const auto& Item:Regions)
        Result.regions.push_back({TCHAR_TO_UTF8(*Item.Id),
            {{Item.Lower.X,Item.Lower.Y,Item.Lower.Z},{Item.Upper.X,Item.Upper.Y,Item.Upper.Z}},
            TCHAR_TO_UTF8(*Item.SlotId),Item.TypeKey,TCHAR_TO_UTF8(*Item.MarkerVariable),Item.MarkerValue});
    for (const auto& Item:Objectives)
    {
        rts::ObjectiveSpec Spec{TCHAR_TO_UTF8(*Item.Id),TCHAR_TO_UTF8(*Item.Title.ToString()),
            TCHAR_TO_UTF8(*Item.SlotId),static_cast<rts::ObjectiveKind>(Item.Kind),
            Item.TargetKey,Item.TargetCount,Item.TimeLimitTicks,Item.bOptional};
        Spec.visibility=static_cast<rts::Audience>(Item.Visibility);
        Spec.marked=Item.bShowMarker;
        Spec.marker={Item.MarkerPosition.X,Item.MarkerPosition.Y,Item.MarkerPosition.Z};
        for (const auto& Name:Item.Prerequisites) Spec.requiresIds.emplace_back(TCHAR_TO_UTF8(*Name));
        Result.objectives.push_back(std::move(Spec));
    }
    for (const auto& Slot:PlayerSlots)
    {
        Result.slots.push_back({TCHAR_TO_UTF8(*Slot.SlotId),TCHAR_TO_UTF8(*Slot.StarterId),
            Slot.TypeKey,{Slot.Position.X,Slot.Position.Y,Slot.Position.Z}});
        auto& Target=Result.slots.back();
        Target.passive=Slot.bPassive;
        Target.camera={Slot.CameraHome.X,Slot.CameraHome.Y,Slot.CameraHome.Z};
        for (const auto& Entry:Slot.StartingResources) Target.resources.emplace(Entry.Key,Entry.Value);
        for (const auto& Item:Slot.AdditionalEntities)
            Target.additions.push_back({TCHAR_TO_UTF8(*Item.EntityId),Item.TypeKey,
                {Item.Position.X,Item.Position.Y,Item.Position.Z},Item.DepositStock});
    }
    return Result;
}

namespace
{
TArray<FAssetData> MissionAssets()
{
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
#if WITH_EDITOR
    Registry.ScanPathsSynchronous({TEXT("/Game/Missions")});
#endif
    TArray<FAssetData> Assets;
    Registry.GetAssetsByPath(FName(TEXT("/Game/Missions")),Assets,true);
    Assets.RemoveAll([](const FAssetData& A){
        return A.AssetClassPath!=URTSMissionDefinition::StaticClass()->GetClassPathName();
    });
    Assets.Sort([](const FAssetData& A,const FAssetData& B){return A.PackageName.LexicalLess(B.PackageName);});
    return Assets;
}

}

FString ReadMission(const FString& Id,rts::MissionDefinition& Out)
{
    if (!rts::missionName(TCHAR_TO_UTF8(*Id))) return TEXT("Invalid mission ID");
    bool Found=false;
    for (const auto& Entry:MissionAssets())
    {
        const auto* Asset=Cast<URTSMissionDefinition>(Entry.GetAsset());
        if (!Asset) return TEXT("Unreadable mission asset ")+Entry.PackageName.ToString();
        if (!Asset->MissionId.Equals(Id,ESearchCase::IgnoreCase)) continue;
        if (Found) return TEXT("Duplicate mission ID ")+Id;
        Found=true;
        Out=Asset->ToMission();
    }
    return Found ? FString() : TEXT("Unknown mission ID ")+Id;
}

FString ARTSMatch::MissionMap() const
{
    const FString Package=GetWorld()->GetOutermost()->GetName();
    return FPackageName::GetLongPackagePath(Package)+TEXT("/")+UGameplayStatics::GetCurrentLevelName(this,true);
}

bool ARTSMatch::ReadMissionOptions(const FString& Options,rts::MissionDefinition& Input,FString& ErrorMessage)
{
    const TCHAR* Args=FCommandLine::Get();
    FString Id;
    int32 Requests=0,CampaignRequests=0;
    FString CampaignId;
    bool MatchOverride=false;
    const TCHAR* Cursor=Args;
    FString Token;
    while (FParse::Token(Cursor,Token,false))
    {
        if (Token.StartsWith(TEXT("-RTSMatchPlayers=")) || Token.StartsWith(TEXT("-RTSObjective="))) MatchOverride=true;
        if (Token.Equals(TEXT("-RTSCampaign"),ESearchCase::IgnoreCase) || Token.StartsWith(TEXT("-RTSCampaign=")))
        {
            ++CampaignRequests;
            CampaignId=Token.Mid(13);
        }
        if (Token.Equals(TEXT("-RTSMission"),ESearchCase::IgnoreCase) || Token.StartsWith(TEXT("-RTSMission=")))
        {
            ++Requests;
            Id=Token.Mid(12);
        }
    }
    const bool FromMap=UGameplayStatics::HasOption(Options,TEXT("RTSMission"));
    TArray<FString> Parts;
    Options.ParseIntoArray(Parts,TEXT("?"),true);
    for (const auto& Part:Parts)
    {
        if (Part.StartsWith(TEXT("RTSMission=")) || Part.Equals(TEXT("RTSMission"),ESearchCase::IgnoreCase)) ++Requests;
        if (Part.StartsWith(TEXT("RTSCampaign=")) || Part.Equals(TEXT("RTSCampaign"),ESearchCase::IgnoreCase))
        {
            ++CampaignRequests;
            CampaignId=Part.Mid(12);
        }
    }
    if (CampaignRequests)
    {
        if (CampaignRequests!=1 || Requests || bReference || MatchOverride || FParse::Param(Args,TEXT("RTSWorkers")) ||
            FParse::Param(Args,TEXT("RTSDepots")))
        {
            ErrorMessage=TEXT("Specify one campaign without other startup modes");
            UE_LOG(LogTemp,Error,TEXT("RTS campaign rejected: %s"),*ErrorMessage);
            return false;
        }
        return PrepareCampaign(CampaignId,Input,ErrorMessage);
    }
    if (!FromMap && !Requests) return true;
    if (Requests>1) ErrorMessage=TEXT("Specify the mission once");
    if (FromMap) Id=UGameplayStatics::ParseOption(Options,TEXT("RTSMission"));
    if (bReference || FParse::Param(Args,TEXT("RTSWorkers")) || FParse::Param(Args,TEXT("RTSDepots")) ||
        MatchOverride ||
        (Rules && Rules->MatchPlayers))
        ErrorMessage=TEXT("Mission conflicts with another startup mode");
    if (ErrorMessage.IsEmpty()) ErrorMessage=ReadMission(Id,Input);
    if (Rules && Input.headquartersMatch) ErrorMessage=TEXT("Headquarters missions use the native catalog");
    if (!ErrorMessage.IsEmpty()) UE_LOG(LogTemp,Error,TEXT("RTS mission rejected: %s"),*ErrorMessage);
    return ErrorMessage.IsEmpty();
}

bool ARTSMatch::ConfigureMission(const rts::MissionDefinition& Input,FString& ErrorMessage)
{
    if (Input.id.empty()) return true;
    if (ErrorMessage.IsEmpty())
    {
        const auto Problem=Mission.initialize(Input,Simulation,TCHAR_TO_UTF8(*MissionMap()));
        ErrorMessage=UTF8_TO_TCHAR(Problem.c_str());
    }
    if (!ErrorMessage.IsEmpty())
    {
        UE_LOG(LogTemp,Error,TEXT("RTS mission rejected: %s"),*ErrorMessage);
        return false;
    }
    // SpectatorOnly connections otherwise use the engine's generic controller.
    if (Input.schema==2) ReplaySpectatorPlayerControllerClass=ARTSCommander::StaticClass();
    UE_LOG(LogTemp,Display,TEXT("RTS mission initialized id=%s version=%d map=%s slots=%d"),
        UTF8_TO_TCHAR(Input.id.c_str()),Input.schema,*MissionMap(),static_cast<int32>(Input.slots.size()));
    return true;
}

APlayerController* ARTSMatch::Login(UPlayer* NewPlayer,ENetRole InRemoteRole,const FString& Portal,
    const FString& Options,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
    if (bProfilesRequired && (!MatchLifecycle.ready() || UGameplayStatics::HasOption(Options,TEXT("SpectatorOnly"))))
    {
        ErrorMessage=TEXT("Reserved participants only");
        return nullptr;
    }
    if (Mission.active() && !Mission.definition().allowObservers &&
        ((!bProfilesRequired && !Mission.waiting()) || UGameplayStatics::ParseOption(Options,TEXT("SpectatorOnly"))==TEXT("1")))
    {
        ErrorMessage=TEXT("Mission observers disabled");
        return nullptr;
    }
    const bool Watching=UGameplayStatics::HasOption(Options,TEXT("RTSObserve")) ||
        UGameplayStatics::HasOption(Options,TEXT("SpectatorOnly"));
    if (bLobby && ((Watching && !Lobby.open) || (Lobby.started && !Lobby.open && !bProfilesRequired)))
    {
        ErrorMessage=TEXT("Lobby observers disabled");
        return nullptr;
    }
    auto* Controller=Super::Login(NewPlayer,InRemoteRole,Portal,Options,UniqueId,ErrorMessage);
    if (auto* PC=Cast<ARTSCommander>(Controller)) PC->bObserveLobby=Watching;
    return Controller;
}

void ARTSMatch::HandleSeamlessTravelPlayer(AController*& Controller)
{
    // Unreal can keep the retiring controller in the world iterator during the
    // swap. Transfer the reservation before JoinRoster builds the new audience.
    auto* Previous=Cast<ARTSCommander>(Controller);
    const FString Seat=Previous ? MoveTemp(Previous->CampaignSeat) : FString();
    Super::HandleSeamlessTravelPlayer(Controller);
    auto* PC=Cast<ARTSCommander>(Controller);
    if (!PC || !MatchLifecycle.ready() || !bCampaignWorld || !bCheckpointTravel || !AssignOwner(PC)) return;
    if (const auto* PS=PC->GetPlayerState<APlayerState>())
    {
        PC->CampaignSeat=Seat;
        FinishAdmission(PC);
    }
}

void ARTSMatch::JoinRoster(APlayerController* Controller,int32 Player)
{
    const auto* PS=Controller->GetPlayerState<APlayerState>();
    auto* Commander=Cast<ARTSCommander>(Controller);
    const bool Returning=bCampaignWorld && bCheckpointTravel && GetNetMode()!=NM_Standalone;
    const bool Reserved=Returning && Commander && !Commander->CampaignSeat.IsEmpty();
    const auto* Reservation=bProfilesRequired && Commander ?
        PlayerSessions.lookup(TCHAR_TO_UTF8(*Commander->ProfileKey)) : nullptr;
    const auto* Slot=PS && !PS->IsOnlyASpectator() && (!Returning || Reserved)
        ? Mission.admit(Player,Simulation,Reservation ? Reservation->seat :
            (Reserved ? std::string(TCHAR_TO_UTF8(*Commander->CampaignSeat)) : std::string{})) : nullptr;
    const auto& Definition=Mission.definition();
    if (!Slot)
    {
        Controller->ClientMessage(TEXT("Observing mission"));
        UE_LOG(LogTemp,Display,TEXT("Mission observer player=%d"),Player);
        if (Definition.headquartersMatch && !Rules) SetupCommandPanel(Controller,FVector::ZeroVector);
        return;
    }
    RuntimePlayers.assign(Player,Slot->id);
    for (size_t I=0;I<Definition.slots.size();++I)
        if (Definition.slots[I].passive) RuntimePlayers.assign(Mission.owner(I),Definition.slots[I].id);
    if (Commander && bCampaignWorld) Commander->CampaignSeat=UTF8_TO_TCHAR(Slot->id.c_str());
    const FVector Home(Slot->camera.x,Slot->camera.y,Slot->camera.z);
    if (Definition.headquartersMatch && !Rules) SetupCommandPanel(Controller,Home);
    else if (auto* PC=Cast<ARTSCommander>(Controller))
    {
        const auto& B=Simulation.bounds();
        PC->ClientCameraSetup(FVector(B.lower.x,B.lower.y,B.lower.z),FVector(B.upper.x,B.upper.y,B.upper.z),Home,Rules);
    }
    if (Commander && bCampaignWorld) SendBriefing(*Commander);
    UE_LOG(LogTemp,Display,TEXT("Mission human slot=%s player=%d camera=%s"),
        UTF8_TO_TCHAR(Slot->id.c_str()),Player,*Home.ToString());
    if (Mission.waiting())
    {
        Controller->ClientMessage(TEXT("Waiting for remaining mission players"));
        UE_LOG(LogTemp,Display,TEXT("Mission waiting for players"));
        return;
    }
    if (bCampaignWorld && GetNetMode()!=NM_Standalone)
    {
        const auto& Run=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->GetCampaign();
        for (const auto& Opening:Run.definition().cameras)
            if (Opening.shared && rts::missionKey(Opening.mission)==rts::missionKey(Definition.id))
                StartShared(Opening);
    }
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* PC=Cast<ARTSCommander>(It->Get());
        const auto* PlayerInfo=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
        if (PlayerInfo && Simulation.economy().find(PlayerInfo->GetPlayerId()))
        {
            PC->ClientFunds(BalanceFor(PlayerInfo->GetPlayerId()),TEXT("Base online"));
            if (bCampaignWorld)
            {
                const auto& Run=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->GetCampaign();
                for (const auto& Opening:Run.definition().cameras)
                    if (rts::missionKey(Opening.mission)==rts::missionKey(Definition.id))
                    {
                        TArray<FRTSCinematicShot> Shots;
                        for (const auto& Shot:Opening.shots)
                            Shots.Add(FRTSCinematicShot{Shot.seconds,Shot.yaw,Shot.pitch,Shot.distance,Shot.fov});
                        TArray<FRTSDialogueCue> Lines;
                        for (const auto& Cue:Opening.dialogue)
                            Lines.Add(FRTSDialogueCue{Cue.start,Cue.end,UTF8_TO_TCHAR(Cue.speaker.c_str()),
                                                      UTF8_TO_TCHAR(Cue.line.c_str())});
                        PC->ClientOpeningCamera(Shots,UTF8_TO_TCHAR(Opening.sequenceId.c_str()),Lines,SharedToken);
                        break;
                    }
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Mission deployed entities=%d"),static_cast<int32>(Simulation.state().size()));
    AdvanceMissionState();
    PublishEvents();
    if (bCampaignWorld) RefreshMissionViews();
}

void ARTSCommander::RTSMissionRoster()
{
    auto* Match=Diagnostics();
    if (!Match) return;
    const auto& Runtime=Match->Mission;
    if (!Runtime.active() || Runtime.definition().schema!=2) return SpatialMessage(TEXT("No schema 2 roster"));
    for (size_t I=0;I<Runtime.definition().slots.size();++I)
    {
        const auto& Slot=Runtime.definition().slots[I];
        const int32 SeatOwner=Runtime.owner(I);
        SpatialMessage(FString::Printf(TEXT("Mission seat=%s mode=%s player=%d %s"),UTF8_TO_TCHAR(Slot.id.c_str()),
            Slot.passive?TEXT("passive"):TEXT("human"),SeatOwner,
            Runtime.waiting()?TEXT("waiting"):*Match->BalanceFor(SeatOwner)));
    }
    for (const auto& Pair:Runtime.namedEntities())
        SpatialMessage(FString::Printf(TEXT("Mission binding %s #%llu"),UTF8_TO_TCHAR(Pair.first.c_str()),
            static_cast<unsigned long long>(Pair.second)));
}

void ARTSCommander::RTSMissions()
{
    if (!Diagnostics()) return;
    const auto Assets=MissionAssets();
    for (const auto& Entry:Assets)
        if (const auto* Asset=Cast<URTSMissionDefinition>(Entry.GetAsset()))
            SpatialMessage(FString::Printf(TEXT("Mission asset id=%s path=%s"),*Asset->MissionId,*Entry.PackageName.ToString()));
    SpatialMessage(FString::Printf(TEXT("Mission assets=%d"),Assets.Num()));
}

void ARTSCommander::RTSMissionInfo()
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    if (!Match->Mission.active()) return SpatialMessage(TEXT("No active mission"));
    const auto& D=Match->Mission.definition();
    SpatialMessage(FString::Printf(TEXT("Mission id=%s version=%d map=%s title=%s description=%s"),
        UTF8_TO_TCHAR(D.id.c_str()),D.schema,UTF8_TO_TCHAR(D.map.c_str()),
        UTF8_TO_TCHAR(D.title.c_str()),UTF8_TO_TCHAR(D.description.c_str())));
}

void ARTSCommander::RTSMissionStatus()
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    const auto& Runtime=Match->Mission;
    if (!Runtime.active()) return SpatialMessage(TEXT("No active mission"));
    SpatialMessage(FString::Printf(TEXT("Mission status id=%s tick=%llu slots=%d/%d"),
        UTF8_TO_TCHAR(Runtime.definition().id.c_str()),static_cast<unsigned long long>(Runtime.elapsed(Match->Simulation.time())),
        static_cast<int32>(Runtime.occupied()),static_cast<int32>(Runtime.definition().slots.size())));
}

void ARTSCommander::RTSMissionValidate()
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    if (!Match->Mission.active()) return SpatialMessage(TEXT("No active mission"));
    const auto Result=rts::validateMission(Match->Mission.definition(),Match->Simulation,TCHAR_TO_UTF8(*Match->MissionMap()));
    SpatialMessage(Result.empty()?FString(TEXT("Mission validation passed")):FString(UTF8_TO_TCHAR(Result.c_str())));
}

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
namespace
{
// Data-only examples using the same schema available to designers.
void ConfigureScenario(URTSMissionDefinition& Asset)
{
    using Event=ERTSTriggerEvent;
    using Op=ERTSTriggerOp;
    using When=ERTSOutcomeWhen;
    const bool Industry=Asset.MissionId==TEXT("IndustrialExpansion");
    const bool Defense=Asset.MissionId==TEXT("HoldTheLine");
    if (!Industry && !Defense && Asset.MissionId!=TEXT("OperationNorthernPass")) return;
    Asset.SchemaVersion=2;
    auto& Clock=Asset.Timers.AddDefaulted_GetRef();
    Clock.Id=Defense ? TEXT("Relief") : TEXT("Deadline");
    Clock.DurationTicks=Industry ? 1801 : Defense ? 601 : 1201;
    Clock.bAutoStart=true;
    auto Outcome=[&](const TCHAR* Id,int Priority,When Condition,const TCHAR* Source,bool Victory)
    {
        auto& Item=Asset.Outcomes.AddDefaulted_GetRef();
        Item.Id=Id;
        Item.Priority=Priority;
        Item.When=Condition;
        Item.SourceId=Source;
        Item.Result=Victory ? ERTSMissionResult::Victory : ERTSMissionResult::Defeat;
        if (Victory) Item.WinnerSlot=TEXT("West");
    };
    auto Rule=[&](const TCHAR* Id,Event On,const TCHAR* Source=TEXT(""))
    {
        auto& Item=Asset.Triggers.AddDefaulted_GetRef();
        Item.Id=Id;
        Item.Event=On;
        Item.SourceId=Source;
    };
    auto Act=[&](Op Operation,const TCHAR* Target,const TCHAR* Value)
    {
        auto& Item=Asset.Triggers.Last().Actions.AddDefaulted_GetRef();
        Item.Operation=Operation;
        Item.Target=Target;
        Item.Value=Value;
    };
    if (Industry)
    {
        Rule(TEXT("DeliveryBonus"),Event::Completed,TEXT("Stockpile"));
        Act(Op::AdjustResource,TEXT("West"),TEXT("100"));
        Asset.Triggers.Last().Actions.Last().ResourceKey=1;
        Act(Op::Notify,TEXT("West"),TEXT("Stockpile secured. +100 Metal. Build the factory."));
        Outcome(TEXT("BuilderLost"),20,When::EntityLost,TEXT("Builder"),false);
        Outcome(TEXT("IndustryOnline"),10,When::AllRequiredCompleted,TEXT(""),true);
        Outcome(TEXT("ContractExpired"),0,When::TimerExpired,TEXT("Deadline"),false);
        return;
    }
    auto& West=Asset.PlayerSlots[0];
    if (Defense)
    {
        auto Place=[](FRTSMissionSlot& Seat,const TCHAR* Name,int Key,FVector At)
        {
            auto& Unit=Seat.AdditionalEntities.AddDefaulted_GetRef();
            Unit.EntityId=Name;
            Unit.TypeKey=Key;
            Unit.Position=At;
        };
        West.StarterId=TEXT("GuardA");
        West.Position=FVector(100,-300,0);
        Place(West,TEXT("GuardB"),5,FVector(100,300,0));
        Place(West,TEXT("CommandPost"),4,FVector(-300,0,0));
        auto& East=Asset.PlayerSlots[1];
        East.bPassive=true;
        East.StarterId=TEXT("RaiderA");
        East.Position=FVector(460,-200,0);
        Place(East,TEXT("RaiderB"),5,FVector(460,200,0));
        Rule(TEXT("Assault"),Event::Start);
        Act(Op::Attack,TEXT("RaiderA"),TEXT("CommandPost"));
        Act(Op::Attack,TEXT("RaiderB"),TEXT("CommandPost"));
        Act(Op::Notify,TEXT("West"),TEXT("Protect factory #3 until relief. Attack raiders #4 and #5."));
        Outcome(TEXT("PostLost"),20,When::EntityLost,TEXT("CommandPost"),false);
        Outcome(TEXT("LineHeld"),10,When::TimerExpired,TEXT("Relief"),true);
        return;
    }
    West.Position=FVector(-250,-400,0);
    auto& Stage=Asset.Variables.AddDefaulted_GetRef();
    Stage.Id=TEXT("RouteStage");
    Stage.Kind=ERTSMissionKind::Integer;
    Stage.InitialValue=TEXT("0");
    Rule(TEXT("Briefing"),Event::Start);
    Act(Op::Notify,TEXT("West"),TEXT("Take scout #1 to Ridge (-250,400,0)."));
    auto Gate=[&](const TCHAR* Name,FVector Center,int Step,const TCHAR* Message)
    {
        auto& Area=Asset.Regions.AddDefaulted_GetRef();
        Area.Id=Name;
        Area.SlotId=TEXT("West");
        Area.TypeKey=1;
        Area.MarkerVariable=Stage.Id;
        Area.MarkerValue=Step;
        Area.Lower=Center-FVector(120,120,80);
        Area.Upper=Center+FVector(120,120,80);
        Rule(Name,Event::Enter,Name);
        auto& Check=Asset.Triggers.Last().Conditions.AddDefaulted_GetRef();
        Check.Variable=Stage.Id;
        Check.Comparison=ERTSTriggerCompare::Equal;
        Check.Value=FString::FromInt(Step);
        Act(Op::Add,TEXT("RouteStage"),TEXT("1"));
        Act(Op::Notify,TEXT("West"),Message);
    };
    Gate(TEXT("Ridge"),FVector(-250,400,0),0,TEXT("Ridge clear. Reach Beacon (600,400,0)."));
    Gate(TEXT("Beacon"),FVector(600,400,0),1,TEXT("Beacon active. Extract at (600,-400,0)."));
    Gate(TEXT("Extraction"),FVector(600,-400,0),2,TEXT("Scout extracted."));
    Outcome(TEXT("ScoutLost"),20,When::EntityLost,TEXT("WestScout"),false);
    Outcome(TEXT("PassSecured"),10,When::VariableEquals,TEXT("RouteStage"),true);
    Asset.Outcomes.Last().Value=TEXT("3");
    Outcome(TEXT("PassClosed"),0,When::TimerExpired,TEXT("Deadline"),false);
}

// Explicit development-only bootstrap. Existing designer assets are never overwritten.
bool CreateMissionExample(const FString& Id,const FString& Title,const FString& Summary,int32 Key,int32 Count)
{
    const FString Path=TEXT("/Game/Missions/")+Id;
    if (FPackageName::DoesPackageExist(Path)) return true;
    UPackage* Package=CreatePackage(*Path);
    auto* Asset=NewObject<URTSMissionDefinition>(Package,*Id,RF_Public|RF_Standalone);
    Asset->MissionId=Id;
    Asset->DisplayName=FText::FromString(Title);
    Asset->Description=FText::FromString(Summary);
    Asset->Level=TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Engine/Maps/Entry.Entry")));
    for (int32 Index=0;Index<Count;++Index)
    {
        auto& Slot=Asset->PlayerSlots.AddDefaulted_GetRef();
        Slot.SlotId=Index ? TEXT("East") : TEXT("West");
        Slot.StarterId=Index ? TEXT("EastScout") : TEXT("WestScout");
        Slot.TypeKey=Key;
        Slot.Position=FVector(0,Count==1 ? 0 : Index ? 600 : -600,0);
    }
    if (Key==rts::headquarters)
    {
        const bool Asymmetric=Id==TEXT("Frontier");
        Asset->SchemaVersion=2;
        Asset->bHeadquartersMatch=true;
        Asset->bAllowObservers=!Asymmetric;
        for (int32 I=0;I<2;++I)
        {
            auto& Slot=Asset->PlayerSlots[I];
            const double Sign=I ? 1. : -1.;
            const bool Strong=Asymmetric && I;
            Slot.bPassive=Strong;
            Slot.StarterId=Slot.SlotId+TEXT("HQ");
            Slot.Position=FVector(400,Sign*2540,0);
            Slot.CameraHome=FVector(20,Sign*1750,0);
            Slot.StartingResources.Add(1,Strong?800:500);
            Slot.StartingResources.Add(2,Strong?400:250);
            auto Place=[&](const TCHAR* Name,int32 Type,double X,double Y,int32 Stock=0)
            {
                auto& Entry=Slot.AdditionalEntities.AddDefaulted_GetRef();
                Entry.EntityId=Slot.SlotId+Name;
                Entry.TypeKey=Type;
                Entry.Position=FVector(X,Sign*Y,0);
                Entry.DepositStock=Stock;
            };
            Place(TEXT("WorkerA"),3,0,1150);
            Place(TEXT("WorkerB"),3,0,1600);
            Place(TEXT("WorkerC"),3,0,2050);
            Place(TEXT("Depot"),8,420,1600);
            Place(TEXT("OreA"),6,550,920,400);
            Place(TEXT("OreB"),6,1080,1450,400);
            Place(TEXT("Energy"),7,1030,2140,200);
            if (Strong)
            {
                Place(TEXT("Factory"),4,-600,1150);
                Place(TEXT("WorkerD"),3,-600,1750);
                Place(TEXT("WorkerE"),3,-600,2150);
            }
        }
    }
    if (Id==TEXT("WatchPost") || Id==TEXT("SignalRelay") || Id==TEXT("SplitOrders"))
    {
        Asset->SchemaVersion=2;
        auto Variable=[&](const TCHAR* Name,ERTSMissionKind Kind,const TCHAR* Initial,
            ERTSAudience Visibility=ERTSAudience::Everyone,const TCHAR* Seat=TEXT(""))
        {
            auto& V=Asset->Variables.AddDefaulted_GetRef();
            V.Id=Name;
            V.Kind=Kind;
            V.InitialValue=Initial;
            V.Visibility=Visibility;
            V.SlotId=Seat;
        };
        auto Timer=[&](const TCHAR* Name,int32 Duration,bool Repeat,ERTSAudience Visibility,const TCHAR* Seat)
        {
            auto& T=Asset->Timers.AddDefaulted_GetRef();
            T.Id=Name;
            T.DurationTicks=Duration;
            T.bAutoStart=true;
            T.bRepeat=Repeat;
            T.Visibility=Visibility;
            T.SlotId=Seat;
        };
        Variable(TEXT("Ready"),ERTSMissionKind::Boolean,TEXT("false"));
        Variable(TEXT("Supplies"),ERTSMissionKind::Integer,TEXT("10"));
        Variable(TEXT("Multiplier"),ERTSMissionKind::Fixed,TEXT("1.250"));
        Variable(TEXT("Sector"),ERTSMissionKind::Name,TEXT("North"));
        Variable(TEXT("Scout"),ERTSMissionKind::Entity,TEXT("WestScout"));
        Variable(TEXT("Commander"),ERTSMissionKind::Player,TEXT("West"));
        Variable(TEXT("Reserve"),ERTSMissionKind::Integer,TEXT("31"),ERTSAudience::ServerOnly);
        Variable(TEXT("WestScore"),ERTSMissionKind::Integer,TEXT("7"),ERTSAudience::SlotOwner,TEXT("West"));
        Timer(TEXT("Countdown"),60,false,ERTSAudience::Everyone,TEXT(""));
        Timer(TEXT("Pulse"),20,true,ERTSAudience::Everyone,TEXT(""));
        if (Count==2)
        {
            Variable(TEXT("EastScore"),ERTSMissionKind::Integer,TEXT("11"),ERTSAudience::SlotOwner,TEXT("East"));
            Timer(TEXT("EastClock"),80,false,ERTSAudience::SlotOwner,TEXT("East"));
            Timer(TEXT("WestClock"),80,false,ERTSAudience::SlotOwner,TEXT("West"));
            Timer(TEXT("InternalClock"),100,false,ERTSAudience::ServerOnly,TEXT(""));
        }
    }
    if (Id==TEXT("SupplyLine") || Id==TEXT("RushOrder") || Id==TEXT("Waypoints") || Id==TEXT("IndustrialExpansion"))
    {
        Asset->SchemaVersion=2;
        auto& Slot=Asset->PlayerSlots[0];
        Slot.StarterId=TEXT("Builder");
        Slot.Position=FVector(0,450,0);
        Slot.StartingResources.Add(1,800);
        Slot.StartingResources.Add(2,300);
        auto& Ore=Slot.AdditionalEntities.AddDefaulted_GetRef();
        Ore.EntityId=TEXT("Ore");
        Ore.TypeKey=6;
        Ore.Position=FVector(400,450,0);
        auto& Depot=Slot.AdditionalEntities.AddDefaulted_GetRef();
        Depot.EntityId=TEXT("Depot");
        Depot.TypeKey=8;
        Depot.Position=FVector(-400,450,0);
        auto AddGoal=[&](const TCHAR* Name,const TCHAR* Label,ERTSObjectiveKind Kind,int Target,int Amount)
            ->FRTSMissionObjective&
        {
            auto& Goal=Asset->Objectives.AddDefaulted_GetRef();
            Goal.Id=Name;
            Goal.Title=FText::FromString(Label);
            Goal.SlotId=Slot.SlotId;
            Goal.Kind=Kind;
            Goal.TargetKey=Target;
            Goal.TargetCount=Amount;
            return Goal;
        };
        auto& Delivery=AddGoal(TEXT("Stockpile"),TEXT("Deliver 100 Metal"),ERTSObjectiveKind::Deliver,1,100);
        if (Id==TEXT("RushOrder")) Delivery.TimeLimitTicks=300;
        AddGoal(TEXT("Workshop"),TEXT("Build a factory"),ERTSObjectiveKind::Construct,4,1).Prerequisites.Add(TEXT("Stockpile"));
        AddGoal(TEXT("Recruit"),TEXT("Produce a soldier"),ERTSObjectiveKind::Produce,5,1).Prerequisites.Add(TEXT("Workshop"));
        auto& Extra=AddGoal(TEXT("Surplus"),TEXT("Deliver all 125 Metal"),ERTSObjectiveKind::Deliver,1,125);
        Extra.bOptional=true;
        Extra.TimeLimitTicks=240;
        if (Id==TEXT("Waypoints") || Id==TEXT("IndustrialExpansion"))
        {
            Asset->Objectives[0].bShowMarker=true;
            Asset->Objectives[0].MarkerPosition=FVector(400,450,0);
            Asset->Objectives[1].bShowMarker=true;
            Asset->Objectives[1].MarkerPosition=FVector(450,-600,0);
        }
    }
    if (Id==TEXT("GateRun") || Id==TEXT("HighPass"))
    {
        Asset->SchemaVersion=2;
        auto AddBox=[&](const TCHAR* Name,FVector Low,FVector High)
        {
            auto& Region=Asset->Regions.AddDefaulted_GetRef();
            Region.Id=Name;
            Region.Lower=Low;
            Region.Upper=High;
        };
        if (Id==TEXT("GateRun"))
        {
            AddBox(TEXT("StartPad"),FVector(-10,-50,-10),FVector(10,50,10));
            AddBox(TEXT("Gate"),FVector(25,-50,-10),FVector(75,50,10));
            AddBox(TEXT("Beam"),FVector(12,-50,-10),FVector(18,50,10));
            AddBox(TEXT("Overlook"),FVector(25,-50,100),FVector(75,50,200));
        }
        else
        {
            Asset->PlayerSlots[0].Position=FVector(0,0,150);
            AddBox(TEXT("Valley"),FVector(-300,-300,-50),FVector(300,300,50));
            AddBox(TEXT("Ridge"),FVector(-300,-300,100),FVector(300,300,200));
            AddBox(TEXT("WestAir"),FVector(-500,-500,125),FVector(500,500,175));
            Asset->Regions.Last().SlotId=TEXT("West");
            Asset->Regions.Last().TypeKey=1;
        }
    }
    if (Id==TEXT("SignalGate") || Id==TEXT("PulseChain"))
    {
        Asset->SchemaVersion=2;
        auto& Score=Asset->Variables.AddDefaulted_GetRef();
        Score.Id=TEXT("Score");
        auto& Armed=Asset->Variables.AddDefaulted_GetRef();
        Armed.Id=TEXT("Armed");
        Armed.Kind=ERTSMissionKind::Boolean;
        Armed.InitialValue=TEXT("false");
        auto Rule=[&](const TCHAR* Name,ERTSTriggerEvent Event,const TCHAR* Source,bool Once,int Delay=0)
        {
            auto& Item=Asset->Triggers.AddDefaulted_GetRef();
            Item.Id=Name;
            Item.Event=Event;
            Item.SourceId=Source;
            Item.bOnce=Once;
            Item.DelayTicks=Delay;
        };
        auto When=[&](const TCHAR* Name,ERTSTriggerCompare Comparison,const TCHAR* Value)
        {
            auto& C=Asset->Triggers.Last().Conditions.AddDefaulted_GetRef();
            C.Variable=Name;
            C.Comparison=Comparison;
            C.Value=Value;
        };
        auto Act=[&](ERTSTriggerOp Op,const TCHAR* Target,const TCHAR* Value)
        {
            auto& A=Asset->Triggers.Last().Actions.AddDefaulted_GetRef();
            A.Operation=Op;
            A.Target=Target;
            A.Value=Value;
        };
        Rule(TEXT("Arm"),ERTSTriggerEvent::Start,TEXT(""),true);
        Act(ERTSTriggerOp::Set,TEXT("Armed"),TEXT("true"));
        if (Id==TEXT("SignalGate"))
        {
            auto& Gate=Asset->Regions.AddDefaulted_GetRef();
            Gate.Id=TEXT("Gate");
            Gate.Lower=FVector(25,-100,-100);
            Gate.Upper=FVector(75,100,100);
            Rule(TEXT("Visit"),ERTSTriggerEvent::Enter,TEXT("Gate"),false);
            When(TEXT("Armed"),ERTSTriggerCompare::Equal,TEXT("true"));
            Act(ERTSTriggerOp::Add,TEXT("Score"),TEXT("1"));
            Rule(TEXT("Bonus"),ERTSTriggerEvent::Enter,TEXT("Gate"),true,3);
            When(TEXT("Score"),ERTSTriggerCompare::AtLeast,TEXT("1"));
            Act(ERTSTriggerOp::Add,TEXT("Score"),TEXT("10"));
        }
        else
        {
            auto& Clock=Asset->Timers.AddDefaulted_GetRef();
            Clock.Id=TEXT("Pulse");
            Clock.bRepeat=true;
            Clock.DurationTicks=2;
            Act(ERTSTriggerOp::StartTimer,TEXT("Pulse"),TEXT("2"));
            Rule(TEXT("Count"),ERTSTriggerEvent::Expired,TEXT("Pulse"),false);
            Act(ERTSTriggerOp::Add,TEXT("Score"),TEXT("1"));
            Rule(TEXT("Finish"),ERTSTriggerEvent::Expired,TEXT("Pulse"),true);
            When(TEXT("Score"),ERTSTriggerCompare::AtLeast,TEXT("3"));
            Act(ERTSTriggerOp::StopTimer,TEXT("Pulse"),TEXT(""));
            Act(ERTSTriggerOp::Set,TEXT("Armed"),TEXT("false"));
        }
    }
    if (Id==TEXT("ReliefColumn") || Id==TEXT("BlockedPass") || Id==TEXT("AlliedRelief"))
    {
        Asset->SchemaVersion=2;
        const bool Allied=Count==2;
        const FString Recipient=Allied ? TEXT("East") : TEXT("West");
        for (auto& Slot:Asset->PlayerSlots)
        {
            Slot.StartingResources.Add(1,500);
            Slot.StartingResources.Add(2,250);
        }
        if (Id==TEXT("BlockedPass"))
        {
            auto& Blocker=Asset->PlayerSlots[0].AdditionalEntities.AddDefaulted_GetRef();
            Blocker.EntityId=TEXT("Blocker");
            Blocker.TypeKey=1;
            Blocker.Position=FVector(-600,1000,0);
        }
        auto& Group=Asset->Groups.AddDefaulted_GetRef();
        Group.Id=TEXT("Escort");
        Group.SlotId=Recipient;
        for (int I=0;I<2;++I)
        {
            auto& Member=Group.Members.AddDefaulted_GetRef();
            Member.TypeKey=5;
            Member.Position=FVector(-600,400+600*I,0);
        }
        auto& Gate=Asset->Regions.AddDefaulted_GetRef();
        Gate.Id=TEXT("Checkpoint");
        Gate.SlotId=TEXT("West");
        Gate.TypeKey=1;
        Gate.Lower=FVector(200,-800,-100);
        Gate.Upper=FVector(400,100,100);
        auto& Flag=Asset->Variables.AddDefaulted_GetRef();
        Flag.Id=TEXT("Sent");
        Flag.Kind=ERTSMissionKind::Boolean;
        Flag.InitialValue=TEXT("false");
        auto& Rule=Asset->Triggers.AddDefaulted_GetRef();
        Rule.Id=TEXT("Dispatch");
        Rule.Event=ERTSTriggerEvent::Enter;
        Rule.SourceId=Gate.Id;
        Rule.bOnce=false;
        auto& Condition=Rule.Conditions.AddDefaulted_GetRef();
        Condition.Variable=Flag.Id;
        Condition.Value=TEXT("false");
        auto Add=[&](ERTSTriggerOp Op,const FString& Target,const TCHAR* Value=TEXT(""))->FRTSTriggerAction&
        {
            auto& Item=Rule.Actions.AddDefaulted_GetRef();
            Item.Operation=Op;
            Item.Target=Target;
            Item.Value=Value;
            return Item;
        };
        Add(ERTSTriggerOp::Set,Flag.Id,TEXT("true"));
        Add(ERTSTriggerOp::AdjustResource,Recipient,TEXT("100")).ResourceKey=1;
        Add(ERTSTriggerOp::SpawnGroup,Group.Id);
        Add(ERTSTriggerOp::Move,Group.Id).Destination=FVector(-200,400,0);
        Add(ERTSTriggerOp::QueueMove,Group.Id).Destination=FVector(400,400,0);
        Add(ERTSTriggerOp::Notify,Recipient,TEXT("Escort dispatched. Received 100 Metal."));
    }
    if (Id==TEXT("CrossingGuard"))
    {
        Asset->PlayerSlots[0].StartingResources.Add(1,100);
        Asset->PlayerSlots[0].StartingResources.Add(2,50);
        Asset->PlayerSlots[1].StartingResources.Add(1,200);
        Asset->PlayerSlots[1].StartingResources.Add(2,75);
    }
    if (Id==TEXT("RidgeGuard"))
    {
        Asset->PlayerSlots[0].Position=FVector(-900,0,0);
        Asset->PlayerSlots[1].Position=FVector(900,0,0);
    }
    if (Id==TEXT("FinalStand") || Id==TEXT("LastScout") || Id==TEXT("CrossingGuard") || Id==TEXT("RidgeGuard"))
    {
        Asset->SchemaVersion=2;
        auto Outcome=[&](const TCHAR* Name,int Priority,ERTSOutcomeWhen When,const TCHAR* Source,
            ERTSMissionResult Result,const TCHAR* Winner=TEXT(""))
        {
            auto& Item=Asset->Outcomes.AddDefaulted_GetRef();
            Item.Id=Name;
            Item.Priority=Priority;
            Item.When=When;
            Item.SourceId=Source;
            Item.Result=Result;
            Item.WinnerSlot=Winner;
        };
        if (Count==1)
        {
            auto& Gate=Asset->Regions.AddDefaulted_GetRef();
            Gate.Id=TEXT("Checkpoint");
            Gate.SlotId=TEXT("West");
            Gate.TypeKey=1;
            Gate.Lower=FVector(200,-100,-100);
            Gate.Upper=FVector(400,100,100);
            auto& Flag=Asset->Variables.AddDefaulted_GetRef();
            Flag.Id=TEXT("Secured");
            Flag.Kind=ERTSMissionKind::Boolean;
            Flag.InitialValue=TEXT("false");
            auto& Clock=Asset->Timers.AddDefaulted_GetRef();
            Clock.Id=TEXT("Deadline");
            Clock.DurationTicks=601;
            Clock.bAutoStart=true;
            auto& Rule=Asset->Triggers.AddDefaulted_GetRef();
            Rule.Id=TEXT("Capture");
            Rule.Event=ERTSTriggerEvent::Enter;
            Rule.SourceId=Gate.Id;
            auto& Action=Rule.Actions.AddDefaulted_GetRef();
            Action.Operation=ERTSTriggerOp::Set;
            Action.Target=Flag.Id;
            Action.Value=TEXT("true");
            Outcome(TEXT("Timeout"),0,ERTSOutcomeWhen::TimerExpired,TEXT("Deadline"),ERTSMissionResult::Defeat);
            Outcome(TEXT("Captured"),10,ERTSOutcomeWhen::VariableEquals,TEXT("Secured"),ERTSMissionResult::Victory,TEXT("West"));
            Asset->Outcomes.Last().Value=TEXT("true");
        }
        else
        {
            Outcome(TEXT("EastLost"),0,ERTSOutcomeWhen::EntityLost,TEXT("EastScout"),ERTSMissionResult::Victory,TEXT("West"));
            Outcome(TEXT("WestLost"),0,ERTSOutcomeWhen::EntityLost,TEXT("WestScout"),ERTSMissionResult::Victory,TEXT("East"));
        }
    }
    if (Id==TEXT("SplitOrders"))
    {
        for (auto& Seat:Asset->PlayerSlots)
        {
            Seat.StartingResources.Add(1,800);
            Seat.StartingResources.Add(2,300);
        }
        auto Goal=[&](const TCHAR* Name,const TCHAR* Title,const TCHAR* Seat,ERTSAudience Audience,int Y)
        {
            auto& Item=Asset->Objectives.AddDefaulted_GetRef();
            Item.Id=Name;
            Item.Title=FText::FromString(Title);
            Item.Kind=ERTSObjectiveKind::Construct;
            Item.TargetKey=4;
            Item.SlotId=Seat;
            Item.Visibility=Audience;
            Item.bShowMarker=true;
            Item.MarkerPosition=FVector(500,Y,0);
        };
        Goal(TEXT("Shared"),TEXT("West builds a factory"),TEXT("West"),ERTSAudience::Everyone,-600);
        Goal(TEXT("WestPlan"),TEXT("West expansion"),TEXT("West"),ERTSAudience::SlotOwner,-1200);
        Goal(TEXT("EastPlan"),TEXT("East factory"),TEXT("East"),ERTSAudience::SlotOwner,600);
        Goal(TEXT("Audit"),TEXT("Check construction"),TEXT("East"),ERTSAudience::ServerOnly,1200);
        Asset->Objectives[1].TargetCount=2;
        auto& Start=Asset->Triggers.AddDefaulted_GetRef();
        Start.Id=TEXT("OpeningGrant");
        Start.Event=ERTSTriggerEvent::Start;
        auto& Grant=Start.Actions.AddDefaulted_GetRef();
        Grant.Operation=ERTSTriggerOp::Add;
        Grant.Target=TEXT("Supplies");
        Grant.Value=TEXT("5");
    }
    ConfigureScenario(*Asset);
    FAssetRegistryModule::AssetCreated(Asset);
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Asset,*File,Save);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionTest,"RTS.Foundation.Mission",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save FieldSurvey"),CreateMissionExample(TEXT("FieldSurvey"),TEXT("Field Survey"),
            TEXT("Explore the map with a single worker."),3,1));
        TestTrue(TEXT("Save BorderPatrol"),CreateMissionExample(TEXT("BorderPatrol"),TEXT("Border Patrol"),
            TEXT("Two commanders each control one vehicle."),1,2));
    }
    rts::Model Model;
    if (!TestTrue(TEXT("Catalog"),Model.configure(20,rts::prototypeTypes()))) return false;
    rts::MissionDefinition Data;
    TestFalse(TEXT("Invalid ID rejected"),ReadMission(TEXT("Unknown/Asset"),Data).IsEmpty());
    TestFalse(TEXT("Missing ID rejected"),ReadMission(TEXT("MissingExample"),Data).IsEmpty());
    for (const auto* Id:{TEXT("FieldSurvey"),TEXT("BorderPatrol")})
    {
        if (!TestTrue(TEXT("Discover asset"),ReadMission(Id,Data).IsEmpty())) return false;
        rts::MissionRuntime Runtime;
        TestTrue(TEXT("Asset valid"),Runtime.initialize(Data,Model,"/Engine/Maps/Entry").empty());
        TestFalse(TEXT("Double initialization rejected"),Runtime.initialize(Data,Model,Data.map).empty());
        TestFalse(TEXT("Wrong level rejected"),rts::validateMission(Data,Model,"/Game/Other").empty());
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionRosterTest,"RTS.Foundation.MissionRoster",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionRosterTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save TwinBases"),CreateMissionExample(TEXT("TwinBases"),TEXT("Twin Bases"),
            TEXT("Two commanders defend mirrored headquarters."),rts::headquarters,2));
        TestTrue(TEXT("Save Frontier"),CreateMissionExample(TEXT("Frontier"),TEXT("Frontier"),
            TEXT("Defeat the passive industrial base."),rts::headquarters,2));
    }
    for (const auto* Id:{TEXT("TwinBases"),TEXT("Frontier")})
    {
        rts::MissionDefinition Data;
        if (!TestTrue(TEXT("Roster asset found"),ReadMission(Id,Data).IsEmpty())) return false;
        rts::Model Game;
        Game.configure(20,rts::referenceTypes(),{},{},160);
        Game.economy().configure({{1,500,2000},{2,250,1000}},{});
        rts::MissionRuntime Runtime;
        const auto Error=Runtime.initialize(Data,Game,"/Engine/Maps/Entry");
        if (!Error.empty()) { AddError(UTF8_TO_TCHAR(Error.c_str())); return false; }
        const bool Passive=Data.id=="Frontier";
        TestTrue(TEXT("Human seat"),Runtime.admit(41,Game)!=nullptr);
        if (!Passive)
        {
            TestTrue(TEXT("Both bases wait"),Game.state().empty() && Runtime.waiting());
            TestTrue(TEXT("East seat"),Runtime.admit(42,Game)!=nullptr);
        }
        if (!TestTrue(TEXT("Deployment"),Game.state().size()==(Passive?19u:16u) && Game.outcome().started==1)) return false;
        TestTrue(TEXT("No new account"),!Runtime.admit(43,Game) && !Game.economy().find(43));
        TestTrue(TEXT("Stable references"),Runtime.resolve("EastHQ")==9 && Runtime.resolve("westworkerA")==2);
        const auto* East=Game.economy().find(Runtime.owner(1));
        TestTrue(TEXT("Starting resources"),East && East->available.at(1)==(Passive?800:500) &&
            East->available.at(2)==(Passive?400:250));
        if (Passive)
        {
            TestTrue(TEXT("Operational starting factory"),Game.state().at(17).site.complete() &&
                Game.state().at(17).production.product==5 && Game.barriers().size()==3);
            continue;
        }
        rts::Model Reference;
        Reference.configure(20,rts::referenceTypes(),{},{{255,-2685,545,-2395},{255,2395,545,2685}},160,2,12);
        rts::deployBases(Reference,41,42);
        Reference.setPaused(true);
        Reference.step();
        FRTSNetSnapshot Expected,Actual;
        Expected.Seed(Reference);
        Actual.Seed(Game);
        TestTrue(TEXT("Reference snapshot parity"),Expected.Digest()==Actual.Digest());
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionIntegrationTest,"RTS.Foundation.MissionIntegration",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionIntegrationTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save economy"),CreateMissionExample(TEXT("IndustrialExpansion"),TEXT("Industrial Expansion"),
            TEXT("Deliver 100 Metal, build a factory and train a soldier in 90 seconds."),3,1));
        TestTrue(TEXT("Save defense"),CreateMissionExample(TEXT("HoldTheLine"),TEXT("Hold the Line"),
            TEXT("Keep the command factory alive until relief arrives in 30 seconds."),5,2));
        TestTrue(TEXT("Save pass"),CreateMissionExample(TEXT("OperationNorthernPass"),TEXT("Operation Northern Pass"),
            TEXT("Cross Ridge, Beacon and Extraction in sequence within 60 seconds."),1,1));
    }
    for (const auto* Name:{TEXT("IndustrialExpansion"),TEXT("HoldTheLine"),TEXT("OperationNorthernPass")})
    {
        rts::MissionDefinition Data;
        if (!TestTrue(TEXT("Integration asset"),ReadMission(Name,Data).IsEmpty())) return false;
        if (Data.id=="OperationNorthernPass")
        {
            if (!TestTrue(TEXT("Route has three gates"),Data.regions.size()==3)) return false;
            for (int I=0;I<3;++I)
                TestTrue(TEXT("Each marker tracks its own step"),Data.regions[I].markerVariable=="RouteStage" &&
                    Data.regions[I].markerValue==I);
        }
        for (bool Intervene:{false,true})
        {
            rts::Model Model;
            Model.configure(20,rts::prototypeTypes(),{},{},160);
            Model.economy().configure({{1,500,2000},{2,250,1000}},{});
            Model.setPaused(true);
            rts::MissionRuntime Runtime;
            const auto Error=Runtime.initialize(Data,Model,Data.map);
            if (!TestEqual(TEXT("Schema"),FString(UTF8_TO_TCHAR(Error.c_str())),FString()) ||
                !TestNotNull(TEXT("Deploy"),Runtime.admit(41,Model))) return false;
            auto Update=[&]()
            {
                Runtime.advanceRegions(Model);
                Runtime.advanceObjectives(Model);
                const auto Expired=Runtime.state().advance(Model.time());
                Runtime.advanceTriggers(Model,Expired);
                Runtime.resolveMissionOutcome(Model,Expired);
                Model.drain();
            };
            Update();
            const bool Defense=Data.id=="HoldTheLine";
            const bool Industry=Data.id=="IndustrialExpansion";
            if (Defense)
            {
                TestFalse(TEXT("Passive slot cannot issue client commands"),Model.canPlay(Runtime.owner(1)));
                if (Intervene)
                    for (rts::Id Unit:{1,2})
                        TestTrue(TEXT("Defender retaliates"),Model.submit({rts::Action::Attack,41,0,Unit,{},false,0,Unit+3}));
            }
            else if (Intervene)
                TestTrue(TEXT("Lose starter"),Model.submit({rts::Action::Destroy,41,0,1}));
            for (int I=0;I<1810 && !Model.outcome().ended;++I)
            {
                if (!Model.step()) return false;
                Update();
            }
            const char* Expected=Defense ? (Intervene?"LineHeld":"PostLost") :
                Industry ? (Intervene?"BuilderLost":"ContractExpired") : (Intervene?"ScoutLost":"PassClosed");
            TestEqual(TEXT("Terminal rule"),FString(UTF8_TO_TCHAR(Model.outcome().rule.c_str())),FString(UTF8_TO_TCHAR(Expected)));
            TestFalse(TEXT("Terminal freeze"),Model.step());
        }
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionViewTest,"RTS.Foundation.MissionView",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionViewTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save Waypoints"),CreateMissionExample(TEXT("Waypoints"),TEXT("Waypoints"),
            TEXT("Use the markers to deliver Metal and build a factory."),3,1));
        TestTrue(TEXT("Save SplitOrders"),CreateMissionExample(TEXT("SplitOrders"),TEXT("Split Orders"),
            TEXT("Inspect shared and private construction objectives."),3,2));
    }
    for (const auto* Name:{TEXT("Waypoints"),TEXT("SplitOrders")})
    {
        rts::MissionDefinition Data;
        if (!TestTrue(TEXT("Mission view asset"),ReadMission(Name,Data).IsEmpty() && Data.objectives.size()==4)) return false;
        rts::Model Model;
        Model.configure(20,rts::prototypeTypes(),{},{},160);
        Model.economy().configure({{1,500,2000},{2,250,1000}},{});
        rts::MissionRuntime Runtime;
        const auto Error=Runtime.initialize(Data,Model,Data.map);
        if (!TestTrue(FString(TEXT("Validate view "))+UTF8_TO_TCHAR(Error.c_str()),Error.empty())) return false;
        for (size_t I=0;I<Data.slots.size();++I)
            if (!TestTrue(TEXT("Admit viewer"),Runtime.admit(41+I,Model)!=nullptr)) return false;
        Runtime.advanceObjectives(Model);
        int32 Markers=0;
        Runtime.visitView(41,[&](const auto&,const auto&,bool Visible){if (Visible) ++Markers;},
            [](const rts::StateField&,const rts::MissionValue*,const rts::Countdown*){});
        TestEqual(TEXT("Only active permitted markers"),Markers,Data.slots.size()==1 ? 1 : 2);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionOutcomesTest,"RTS.Foundation.MissionOutcomes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionOutcomesTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save FinalStand"),CreateMissionExample(TEXT("FinalStand"),TEXT("Final Stand"),
            TEXT("Reach the checkpoint at (300,0,0) before time runs out."),1,1));
        TestTrue(TEXT("Save RidgeGuard"),CreateMissionExample(TEXT("RidgeGuard"),TEXT("Ridge Guard"),
            TEXT("Face the enemy scout across the ridge."),1,2));
        TestTrue(TEXT("Save CrossingGuard"),CreateMissionExample(TEXT("CrossingGuard"),TEXT("Crossing Guard"),
            TEXT("Hold the crossing with your returning scout team."),1,2));
        TestTrue(TEXT("Save LastScout"),CreateMissionExample(TEXT("LastScout"),TEXT("Last Scout"),
            TEXT("Keep your scout alive. East loses simultaneous losses."),1,2));
    }
    for (const auto* Name:{TEXT("FinalStand"),TEXT("LastScout")})
    {
        rts::MissionDefinition Data;
        if (!TestTrue(TEXT("Outcome asset"),ReadMission(Name,Data).IsEmpty() && Data.outcomes.size()==2)) return false;
        rts::Model Model;
        Model.configure(20,rts::prototypeTypes(),{},{},160);
        Model.economy().configure({{1,500,2000},{2,250,1000}},{});
        rts::MissionRuntime Runtime;
        if (!TestTrue(TEXT("Validate outcomes"),Runtime.initialize(Data,Model,Data.map).empty())) return false;
        if (!TestTrue(TEXT("Admit West"),Runtime.admit(41,Model)!=nullptr)) return false;
        if (Data.slots.size()==2)
        {
            TestTrue(TEXT("Wait for East"),!Model.outcome().started);
            TestTrue(TEXT("Admit East"),Runtime.admit(42,Model)!=nullptr);
        }
        TestTrue(TEXT("Running"),Model.outcome().started==1 && !Runtime.resolveMissionOutcome(Model,{}));
        Data.outcomes.back().winner="Missing";
        TestFalse(TEXT("Reject unknown winner"),rts::validateMission(Data,Model,Data.map).empty());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionActionsTest,"RTS.Foundation.MissionActions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionActionsTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save ReliefColumn"),CreateMissionExample(TEXT("ReliefColumn"),TEXT("Relief Column"),
            TEXT("Cross the checkpoint to dispatch two soldiers."),1,1));
        TestTrue(TEXT("Save BlockedPass"),CreateMissionExample(TEXT("BlockedPass"),TEXT("Blocked Pass"),
            TEXT("Clear the second spawn point and retry the checkpoint."),1,1));
        TestTrue(TEXT("Save AlliedRelief"),CreateMissionExample(TEXT("AlliedRelief"),TEXT("Allied Relief"),
            TEXT("West calls reinforcements for East."),1,2));
    }
    for (const auto* Name:{TEXT("ReliefColumn"),TEXT("BlockedPass"),TEXT("AlliedRelief")})
    {
        rts::MissionDefinition Data;
        if (!TestTrue(TEXT("Action asset"),ReadMission(Name,Data).IsEmpty())) return false;
        if (!TestTrue(TEXT("Group data"),Data.groups.size()==1 && Data.groups[0].members.size()==2)) return false;
        rts::Model Model;
        Model.configure(20,rts::prototypeTypes(),{},{},160);
        Model.economy().configure({{1,500,2000},{2,250,1000}},{});
        rts::MissionRuntime Runtime;
        if (!TestTrue(TEXT("Validate actions"),Runtime.initialize(Data,Model,Data.map).empty())) return false;
        for (int I=0;I<static_cast<int>(Data.slots.size());++I)
            if (!TestNotNull(TEXT("Deploy"),Runtime.admit(42+I,Model))) return false;
        Model.setPaused(true);
        Runtime.advanceRegions(Model);
        Runtime.advanceTriggers(Model,{});
        Model.submit({rts::Action::Teleport,42,0,1,{{300,0,0},{}}});
        Model.step();
        Runtime.advanceRegions(Model);
        Runtime.advanceTriggers(Model,{});
        const bool Blocked=Data.id=="BlockedPass";
        const int Owner=Data.id=="AlliedRelief"?43:42;
        TestTrue(TEXT("All or nothing"),Model.state().size()==Data.slots.size()+(Blocked?1u:2u) &&
            Model.economy().find(Owner)->available.at(1)==(Blocked?500:600));
        TestTrue(TEXT("Message delivery"),Blocked ? Runtime.actions().messages().empty() :
            Runtime.actions().messages().size()==2 && Runtime.actions().messages().back().player==Owner);
        Data.groups[0].members[1].position=Data.groups[0].members[0].position;
        TestFalse(TEXT("Invalid formation"),rts::validateMission(Data,Model,Data.map).empty());
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionTriggersTest,"RTS.Foundation.MissionTriggers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionTriggersTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save SignalGate"),CreateMissionExample(TEXT("SignalGate"),TEXT("Signal Gate"),
            TEXT("Cross twice to collect one delayed bonus."),1,1));
        TestTrue(TEXT("Save PulseChain"),CreateMissionExample(TEXT("PulseChain"),TEXT("Pulse Chain"),
            TEXT("Stop a repeating timer after three pulses."),1,1));
    }
    for (const auto* Name:{TEXT("SignalGate"),TEXT("PulseChain")})
    {
        rts::MissionDefinition Data;
        if (!TestTrue(TEXT("Trigger asset"),ReadMission(Name,Data).IsEmpty())) return false;
        if (!TestEqual(TEXT("Trigger count"),static_cast<int32>(Data.triggers.size()),3)) return false;
        rts::Model Model;
        Model.configure(20,rts::prototypeTypes(),{},{},160);
        Model.economy().configure({{1,500,2000},{2,250,1000}},{});
        rts::MissionRuntime Runtime;
        if (!TestTrue(TEXT("Validate triggers"),Runtime.initialize(Data,Model,Data.map).empty())) return false;
        if (!TestNotNull(TEXT("Deploy"),Runtime.admit(42,Model))) return false;
        Model.setPaused(true);
        const bool Gate=Data.id=="SignalGate";
        for (int Tick=1;Tick<=9;++Tick)
        {
            if (Gate && Tick>=2 && Tick<=4)
                Model.submit({rts::Action::Teleport,42,0,1,{{Tick==3?0.:50.,0,0},{}}});
            if (Tick>1) Model.step();
            Runtime.advanceRegions(Model);
            Runtime.advanceTriggers(Model,Runtime.state().advance(Tick));
            if (Gate && Tick==4) TestTrue(TEXT("Bonus pending once"),Runtime.triggers().at(2).pending==1);
        }
        const auto* Score=Runtime.state().variable("Score");
        TestTrue(TEXT("Final score"),Score && rts::valueText(*Score)==(Gate?"12":"3"));
        TestTrue(TEXT("One-shot fired"),Runtime.triggers().at(2).fired==1);
        Data.triggers[1].source="Missing";
        TestFalse(TEXT("Reject unknown event"),rts::validateMission(Data,Model,Data.map).empty());
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionRegionsTest,"RTS.Foundation.MissionRegions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionRegionsTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save GateRun"),CreateMissionExample(TEXT("GateRun"),TEXT("Gate Run"),
            TEXT("Move through a narrow gate and teleport to the overlook."),1,1));
        TestTrue(TEXT("Save HighPass"),CreateMissionExample(TEXT("HighPass"),TEXT("High Pass"),
            TEXT("Explore overlapping air and ground regions."),1,1));
    }
    for (const auto* Name:{TEXT("GateRun"),TEXT("HighPass")})
    {
        rts::MissionDefinition Data;
        if (!TestTrue(TEXT("Region asset"),ReadMission(Name,Data).IsEmpty())) return false;
        const bool Gate=Data.id=="GateRun";
        if (!TestEqual(TEXT("Region count"),static_cast<int32>(Data.regions.size()),Gate?4:3)) return false;
        rts::Model Model;
        Model.configure(20,rts::prototypeTypes(),{},{},160);
        Model.economy().configure({{1,500,2000},{2,250,1000}},{});
        rts::MissionRuntime Runtime;
        if (!TestTrue(TEXT("Validate regions"),Runtime.initialize(Data,Model,Data.map).empty())) return false;
        if (!TestNotNull(TEXT("Deploy"),Runtime.admit(42,Model))) return false;
        TestTrue(TEXT("Deployment counts once"),Runtime.advanceRegions(Model) && !Runtime.advanceRegions(Model));
        const auto& Regions=Runtime.regions();
        TestTrue(TEXT("Initial occupancy"),Regions.events().size()==(Gate?1u:2u) &&
            Regions.at(Gate?0:1).members.count(1)==1);
        Model.setPaused(true);
        Model.submit({rts::Action::Teleport,42,0,1,{{50,0,0},{}}});
        Model.step();
        Runtime.advanceRegions(Model);
        TestTrue(TEXT("Destination only"),Regions.at(Gate?1:0).members.count(1)==1 &&
            Regions.at(2).members.empty() && Regions.at(2).entries==(Gate?0u:1u));
        Data.regions[0].box.upper=Data.regions[0].box.lower;
        TestFalse(TEXT("Reject zero volume"),rts::validateMission(Data,Model,Data.map).empty());
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionObjectivesTest,"RTS.Foundation.MissionObjectives",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionObjectivesTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save SupplyLine"),CreateMissionExample(TEXT("SupplyLine"),TEXT("Supply Line"),
            TEXT("Deliver Metal, build a factory and produce a soldier."),3,1));
        TestTrue(TEXT("Save RushOrder"),CreateMissionExample(TEXT("RushOrder"),TEXT("Rush Order"),
            TEXT("Deliver 100 Metal within 300 ticks to unlock construction."),3,1));
    }
    for (const auto* Name:{TEXT("SupplyLine"),TEXT("RushOrder")})
    {
        rts::MissionDefinition Data;
        if (!TestTrue(TEXT("Objective asset"),ReadMission(Name,Data).IsEmpty())) return false;
        rts::Model Model;
        Model.configure(20,rts::prototypeTypes(),{},{},160);
        Model.economy().configure({{1,500,2000},{2,250,1000}}, {});
        rts::MissionRuntime Runtime;
        if (!TestEqual(TEXT("Objective count"),static_cast<int32>(Data.objectives.size()),4)) return false;
        if (!TestTrue(TEXT("Graph"),Runtime.initialize(Data,Model,Data.map).empty())) return false;
        if (!TestNotNull(TEXT("Deploy"),Runtime.admit(42,Model))) return false;
        Runtime.advanceObjectives(Model);
        TestTrue(TEXT("Opening balance excluded"),Runtime.objective(0).phase==rts::ObjectivePhase::Active &&
            Runtime.objective(0).count==0 && Runtime.objective(1).phase==rts::ObjectivePhase::Locked);
        Model.setPaused(true);
        for (int I=0;I<300;++I) { Model.step(); Runtime.advanceObjectives(Model); }
        TestTrue(TEXT("Bonus deadline"),Runtime.objective(3).phase==rts::ObjectivePhase::Failed);
        TestTrue(TEXT("Chain blocked only in timed variant"),Runtime.objective(2).blocked==(Data.id=="RushOrder"));
        Data.objectives[0].requiresIds={"Recruit"};
        TestTrue(TEXT("Reject cycle"),rts::validateMission(Data,Model,Data.map)=="Objective dependency cycle");
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMissionStateTest,"RTS.Foundation.MissionState",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMissionStateTest::RunTest(const FString& Parameters)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples")))
    {
        TestTrue(TEXT("Save WatchPost"),CreateMissionExample(TEXT("WatchPost"),TEXT("Watch Post"),
            TEXT("Inspect typed values and countdowns with a worker."),3,1));
        TestTrue(TEXT("Save SignalRelay"),CreateMissionExample(TEXT("SignalRelay"),TEXT("Signal Relay"),
            TEXT("Compare two players' private scores and timers."),1,2));
    }
    for (const auto* Name:{TEXT("WatchPost"),TEXT("SignalRelay")})
    {
        rts::MissionDefinition Data;
        if (!TestTrue(TEXT("State asset"),ReadMission(Name,Data).IsEmpty())) return false;
        rts::Model Model;
        Model.configure(20,rts::prototypeTypes());
        Model.economy().configure({{1,500,2000}}, {});
        rts::MissionRuntime Runtime;
        if (!TestTrue(TEXT("Declaration validation"),Runtime.initialize(Data,Model,Data.map).empty())) return false;
        for (int I=0;I<static_cast<int>(Data.slots.size());++I) Runtime.admit(41+I,Model);
        TestTrue(TEXT("Reference resolution"),Runtime.resolve("WestScout")==1 && Runtime.owner(0)==41);
        auto& State=Runtime.state();
        if (!TestNotNull(TEXT("Fixed default"),State.variable("Multiplier"))) return false;
        TestTrue(TEXT("Exact decimal"),rts::valueText(*State.variable("Multiplier"))=="1.250");
        for (int Tick=1;Tick<=60;++Tick)
        {
            const auto Events=State.advance(Tick);
            TestTrue(TEXT("Exact expiration ticks"),Events.size()==(Tick==60?2u:Tick%20==0?1u:0u));
        }
        Data.timers[0].duration=0;
        TestFalse(TEXT("Invalid duration"),rts::validateMission(Data,Model,Data.map).empty());
    }
    return !HasAnyErrors();
}
#endif
