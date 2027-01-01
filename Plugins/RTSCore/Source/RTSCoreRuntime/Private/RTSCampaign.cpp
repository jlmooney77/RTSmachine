#include "RTSCampaign.h"
#include "RTSPackageProfile.h"
#include "RTSCampaignSave.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RTSCampaignDefinition.h"
#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "RTSMissionCatalog.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#if WITH_EDITOR
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "RTSSequencer.h"
#endif

rts::CampaignDefinition URTSCampaignDefinition::ToCampaign() const
{
    rts::CampaignDefinition Data;
    Data.schema=SchemaVersion;
    Data.revision=ProgressRevision;
    Data.metalCap=MetalCarryLimit;
    Data.energyCap=EnergyCarryLimit;
    for (const auto& Row:AdditionalResources)
        Data.resources.emplace(Row.Key,rts::CampaignResource{TCHAR_TO_UTF8(*Row.Label),Row.Initial,Row.Limit,Row.CarryLimit});
    Data.id=TCHAR_TO_UTF8(*CampaignId);
    Data.title=TCHAR_TO_UTF8(*DisplayName.ToString());
    Data.description=TCHAR_TO_UTF8(*Description.ToString());
    Data.entry=TCHAR_TO_UTF8(*StartingMission);
    for (const auto& Id:Missions) Data.missions.emplace_back(TCHAR_TO_UTF8(*Id));
    for (const auto& Link:Links)
        Data.links.push_back({TCHAR_TO_UTF8(*Link.SourceMission),TCHAR_TO_UTF8(*Link.OutcomeRule),
                              TCHAR_TO_UTF8(*Link.TargetMission),TCHAR_TO_UTF8(*Link.ChoiceId),TCHAR_TO_UTF8(*Link.ChoiceLabel)});
    for (const auto& Camera:OpeningCameras)
    {
        Data.cameras.push_back({TCHAR_TO_UTF8(*Camera.Mission),
            {Camera.Seconds,Camera.Yaw,Camera.Pitch,Camera.Distance,Camera.FieldOfView}});
        Data.cameras.back().shared=Camera.bSharedPlayback;
        Data.cameras.back().sequenceId=TCHAR_TO_UTF8(*Camera.LevelSequenceId);
        for (const auto& Cue:Camera.Dialogue) Data.cameras.back().dialogue.push_back(Cue.ToCue());
        for (const auto& Cut:Camera.FollowUpShots)
            Data.cameras.back().shots.push_back(Cut.ToShot());
    }
    for (const auto& B:Briefings)
        Data.briefings.push_back({TCHAR_TO_UTF8(*B.Mission),TCHAR_TO_UTF8(*B.Title),TCHAR_TO_UTF8(*B.Orders),
            TCHAR_TO_UTF8(*B.Victory),TCHAR_TO_UTF8(*B.Defeat),TCHAR_TO_UTF8(*B.Draw)});
    return Data;
}

void URTSCampaignSubsystem::Deinitialize()
{
    Traveling.Reset();
    Session={};
    Super::Deinitialize();
}

namespace
{
TArray<FAssetData> CampaignAssets()
{
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
#if WITH_EDITOR
    Registry.ScanPathsSynchronous({TEXT("/Game/Campaigns")});
#endif
    TArray<FAssetData> Assets;
    Registry.GetAssetsByPath(FName(TEXT("/Game/Campaigns")),Assets,true);
    Assets.RemoveAll([](const FAssetData& Asset){
        return Asset.AssetClassPath!=URTSCampaignDefinition::StaticClass()->GetClassPathName();
    });
    Assets.Sort([](const FAssetData& A,const FAssetData& B){ return A.PackageName.LexicalLess(B.PackageName); });
    return Assets;
}

FString ReadCampaign(const FString& Id,rts::CampaignRuntime& Candidate,rts::MissionDefinition* Entry=nullptr)
{
    if (!rts::missionName(TCHAR_TO_UTF8(*Id))) return TEXT("Invalid campaign ID");
    const URTSCampaignDefinition* Found=nullptr;
    for (const auto& Item:CampaignAssets())
    {
        const auto* Asset=Cast<URTSCampaignDefinition>(Item.GetAsset());
        if (!Asset) return TEXT("Unreadable campaign asset ")+Item.PackageName.ToString();
        if (!Asset->CampaignId.Equals(Id,ESearchCase::IgnoreCase)) continue;
        if (Found) return TEXT("Duplicate campaign ID ")+Id;
        Found=Asset;
    }
    if (!Found) return TEXT("Unknown campaign ID ")+Id;

    return Found->BuildRuntime(Candidate,Entry);
}
}

FString URTSCampaignDefinition::BuildRuntime(rts::CampaignRuntime& Candidate,rts::MissionDefinition* Entry) const
{
    auto Data=ToCampaign();
    if (Data.resources.size()!=static_cast<size_t>(AdditionalResources.Num())) return TEXT("Duplicate campaign resource key");
    std::vector<rts::Resource> Resources{{1,500,2000},{2,250,1000}};
    for (const auto& Row:Data.resources) Resources.push_back({Row.first,Row.second.initial,Row.second.limit});
    rts::Model Catalog;
    if (!Catalog.configure(20,rts::prototypeTypes(),{},{},160) ||
        !Catalog.economy().configure(Resources,{}))
        return TEXT("Invalid default campaign catalog");
    rts::MissionDefinition First;
    if (Data.missions.empty()) return TEXT("Empty campaign");
    const auto FirstError=ReadMission(UTF8_TO_TCHAR(Data.missions.front().c_str()),First);
    if (!FirstError.IsEmpty()) return FirstError;
    for (const auto& Seat:First.slots)
        if (!Seat.passive) Data.seats.push_back(rts::missionKey(Seat.id));
    const auto Problem=Candidate.load(Data,[&](const std::string& Name)->std::string {
        rts::MissionDefinition Mission;
        const auto Error=ReadMission(UTF8_TO_TCHAR(Name.c_str()),Mission);
        if (!Error.IsEmpty()) return TCHAR_TO_UTF8(*Error);
        if (Mission.schema!=2 || Mission.headquartersMatch || Mission.outcomes.empty())
            return "Expected a schema 2 mission with authored outcomes and the default catalog";
        const auto Issue=rts::validateMission(Mission,Catalog,"/Engine/Maps/Entry");
        if (!Issue.empty()) return Issue;
        std::vector<std::string> Seats;
        for (const auto& Seat:Mission.slots)
            if (!Seat.passive) Seats.push_back(rts::missionKey(Seat.id));
        if (Seats!=Data.seats) return "Campaign human slots must match in order";
        for (const auto& Link:Data.links)
        {
            if (rts::missionKey(Link.source)!=rts::missionKey(Name)) continue;
            const bool FoundRule=std::any_of(Mission.outcomes.begin(),Mission.outcomes.end(),
                [&](const auto& Rule){ return rts::missionKey(Rule.id)==rts::missionKey(Link.rule); });
            if (!FoundRule) return "Unknown outcome rule: "+Link.rule;
        }
        if (Name==Data.missions.front()) First=std::move(Mission);
        return Issue;
    });
    if (!Problem.empty()) return UTF8_TO_TCHAR(Problem.c_str());
    if (Entry) *Entry=std::move(First);
    return {};
}

namespace
{
FString DescribeCampaign(const rts::CampaignRuntime& Run)
{
    const auto& Data=Run.definition();
    const auto Next=Run.next();
    return FString::Printf(TEXT("Campaign id=%s state=%s entry=%s next=%s rule=%s tick=%llu winner=%d current=%s results=%d choice=%s"),
        UTF8_TO_TCHAR(Data.id.c_str()),UTF8_TO_TCHAR(rts::campaignPhaseName(Run.phase())),
        UTF8_TO_TCHAR(Data.entry.c_str()),Next.empty()?TEXT("none"):UTF8_TO_TCHAR(Next.c_str()),
        Run.rule().empty()?TEXT("none"):UTF8_TO_TCHAR(Run.rule().c_str()),
        static_cast<unsigned long long>(Run.endTick()),Run.winnerId(),
        UTF8_TO_TCHAR(Run.current().c_str()),int32(Run.history().size()),
        Run.history().empty() || Run.history().back().choice.empty()?TEXT("-"):UTF8_TO_TCHAR(Run.history().back().choice.c_str()));
}
}

namespace
{
FString CheckpointFolder()
{
    return RTSPackage::Saved()/TEXT("SaveGames/Campaigns");
}

FString CheckpointFile(const FString& Slot)
{
    return CheckpointFolder()/(TEXT("slot_")+Slot.ToLower()+TEXT(".rts"));
}

bool ValidSlot(const FString& Slot)
{
    return Slot.Len()<=32 && rts::missionName(TCHAR_TO_UTF8(*Slot));
}

FString ReadCheckpoint(const FString& Slot,rts::CampaignCheckpoint& Saved)
{
    if (!ValidSlot(Slot)) return TEXT("Invalid slot");
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*CheckpointFile(Slot),FILEREAD_Silent));
    if (!File) return TEXT("Slot unavailable");
    const int64 Size=File->TotalSize();
    if (Size<=0 || Size>int64(rts::campaignSaveLimit)) return TEXT("Invalid save size");
    std::string Bytes(static_cast<size_t>(Size),'\0');
    File->Serialize(Bytes.data(),Size);
    if (File->IsError()) return TEXT("Cannot read checkpoint");
    const auto Problem=rts::decodeCheckpoint(Bytes,Saved);
    return UTF8_TO_TCHAR(Problem.c_str());
}

FString WriteCheckpoint(const FString& Slot,const rts::CampaignRuntime& Run)
{
    if (!ValidSlot(Slot)) return TEXT("Invalid slot");
    const auto Bytes=rts::encodeCheckpoint(Run);
    if (Bytes.empty() || Bytes.size()>rts::campaignSaveLimit) return TEXT("No saveable campaign");
    auto& Files=IFileManager::Get();
    if (!Files.MakeDirectory(*CheckpointFolder(),true)) return TEXT("Cannot create save directory");
    const FString Path=CheckpointFile(Slot);
    const FString Temp=Path+TEXT(".tmp");
    const FString Backup=Path+TEXT(".bak");
    if (!FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Bytes.c_str()),*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        return TEXT("Cannot write checkpoint");
    const bool Existing=Files.FileExists(*Path);
    if (Existing && !Files.Move(*Backup,*Path,true))
    {
        Files.Delete(*Temp);
        return TEXT("Cannot back up checkpoint");
    }
    if (!Files.Move(*Path,*Temp,false))
    {
        if (Existing) Files.Move(*Path,*Backup,false);
        return TEXT("Cannot install checkpoint");
    }
    UE_LOG(LogTemp,Display,TEXT("Campaign saved slot=%s id=%s state=%s current=%s results=%d"),
        *Slot,UTF8_TO_TCHAR(Run.definition().id.c_str()),UTF8_TO_TCHAR(rts::campaignPhaseName(Run.phase())),
        UTF8_TO_TCHAR(Run.current().c_str()),int32(Run.history().size()));
    return {};
}

// Standalone campaign saves only support a single human seat per stage.
bool SoloMission(const rts::MissionDefinition& Mission)
{
    return std::count_if(Mission.slots.begin(),Mission.slots.end(),[](const auto& Seat){ return !Seat.passive; })==1;
}

bool MatchesOutcome(const rts::CampaignResult& Result)
{
    rts::MissionDefinition Mission;
    if (!ReadMission(UTF8_TO_TCHAR(Result.mission.c_str()),Mission).IsEmpty() || !SoloMission(Mission)) return false;
    for (const auto& Rule:Mission.outcomes)
        if (rts::missionKey(Rule.id)==rts::missionKey(Result.rule))
            return (Rule.result==rts::MissionResult::Victory)==(Result.winner>=0);
    return false;
}
}

void ARTSCommander::RTSCampaignSave(const FString& Slot)
{
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match || !IsLocalController() || GetNetMode()!=NM_Standalone)
        return SpatialMessage(TEXT("Campaign save requires standalone authority"));
    auto* Store=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>();
    if (!Match->MatchLifecycle.ready() || !Match->bCampaignWorld || !SoloMission(Match->Mission.definition()))
        return SpatialMessage(TEXT("No standalone campaign to save"));
    if (Store->Traveling.IsSet()) return SpatialMessage(TEXT("Campaign travel pending"));
    if (Slot.Equals(TEXT("Auto"),ESearchCase::IgnoreCase)) return SpatialMessage(TEXT("Auto is reserved"));
    const auto Error=WriteCheckpoint(Slot,Store->Session);
    SpatialMessage(Error.IsEmpty()?TEXT("Checkpoint saved: ")+Slot:TEXT("Save rejected: ")+Error);
}

void ARTSCommander::RTSCampaignSaves()
{
    if (GetNetMode()!=NM_Standalone || !IsLocalController()) return SpatialMessage(TEXT("Standalone saves only"));
    TArray<FString> Files;
    IFileManager::Get().FindFiles(Files,*(CheckpointFolder()/TEXT("slot_*.rts")),true,false);
    Files.Sort();
    if (!Files.Num()) return SpatialMessage(TEXT("No campaign saves"));
    for (const auto& Name:Files)
    {
        const FString Slot=FPaths::GetBaseFilename(Name).Mid(5);
        rts::CampaignCheckpoint Saved;
        const auto Error=ReadCheckpoint(Slot,Saved);
        if (!Error.IsEmpty()) SpatialMessage(Slot+TEXT(": ")+Error);
        else SpatialMessage(FString::Printf(TEXT("Campaign slot=%s id=%s state=%s current=%s results=%d"),
            *Slot,UTF8_TO_TCHAR(Saved.campaign.c_str()),UTF8_TO_TCHAR(Saved.phase.c_str()),
            UTF8_TO_TCHAR(Saved.current.c_str()),int32(Saved.history.size())));
    }
}

void ARTSCommander::RTSCampaignResume(const FString& Slot)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match || !IsLocalController() || GetNetMode()!=NM_Standalone)
        return SpatialMessage(TEXT("Campaign resume requires standalone authority"));
    auto* Store=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>();
    if (Store->Traveling.IsSet()) return SpatialMessage(TEXT("Campaign travel pending"));
    const FString Args=FCommandLine::Get();
    if (!Match->MatchLifecycle.ready() || !PadCanTravel() || Match->Rules || Args.Contains(TEXT("-RTSMission=")) ||
        Args.Contains(TEXT("-RTSMatchPlayers=")) || Args.Contains(TEXT("-RTSObjective=")))
        return SpatialMessage(TEXT("Resume from a default standalone game"));
    rts::CampaignCheckpoint Saved;
    auto Error=ReadCheckpoint(Slot,Saved);
    if (!Error.IsEmpty()) return SpatialMessage(TEXT("Resume rejected: ")+Error);
    const FString Id=UTF8_TO_TCHAR(Saved.campaign.c_str());
    const bool Pinned=Args.Contains(TEXT("-RTSCampaign="));
    if (Pinned && rts::missionKey(Store->Session.definition().id)!=rts::missionKey(Saved.campaign))
        return SpatialMessage(TEXT("Resume rejected: different pinned campaign"));
    rts::CampaignRuntime Candidate;
    Error=ReadCampaign(Id,Candidate);
    if (!Error.IsEmpty()) return SpatialMessage(TEXT("Resume rejected: ")+Error);
    const auto Problem=rts::restoreCheckpoint(Saved,Candidate,MatchesOutcome);
    if (!Problem.empty()) return SpatialMessage(TEXT("Resume rejected: ")+FString(UTF8_TO_TCHAR(Problem.c_str())));
    if (Candidate.phase()==rts::CampaignPhase::Completed)
        return SpatialMessage(TEXT("Campaign already completed: ")+Id);
    SpatialMessage(TEXT("Resuming campaign slot=")+Slot+TEXT(" id=")+Id);
    if (Candidate.phase()==rts::CampaignPhase::AwaitingChoice)
    {
        if (Match->bCampaignWorld) return SpatialMessage(TEXT("Resume a pending decision from a default standalone game"));
        ResumeDecision.Emplace(std::move(Candidate));
        PreviewDecision();
        return;
    }
    ResumeTarget(std::move(Candidate));
}

void ARTSCommander::ResumeTarget(rts::CampaignRuntime Candidate)
{
    auto* Store=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>();
    const bool Pinned=FString(FCommandLine::Get()).Contains(TEXT("-RTSCampaign="));
    const FString Id=UTF8_TO_TCHAR(Candidate.definition().id.c_str());
    if (Candidate.phase()==rts::CampaignPhase::BetweenMissions) Candidate.advance();
    else if (Candidate.phase()==rts::CampaignPhase::Failed) Candidate.retry();
    rts::MissionDefinition Target;
    const auto Error=ReadMission(UTF8_TO_TCHAR(Candidate.current().c_str()),Target);
    if (!Error.IsEmpty() || !SoloMission(Target)) return SpatialMessage(TEXT("Resume rejected: invalid standalone target"));
    ResumeDecision.Reset();
    Store->Traveling.Emplace(std::move(Candidate));
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,Pinned?FString():TEXT("RTSCampaign=")+Id);
}

bool ARTSMatch::PrepareCampaign(const FString& Id,rts::MissionDefinition& Input,FString& ErrorMessage)
{
    auto& Travel=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Traveling;
    if (Rules || MissionMap()!=TEXT("/Engine/Maps/Entry"))
        ErrorMessage=TEXT("Campaigns require Entry and the default catalog");
    else if (Travel.IsSet())
    {
        if (!Id.Equals(UTF8_TO_TCHAR(Travel->definition().id.c_str()),ESearchCase::IgnoreCase))
            ErrorMessage=TEXT("Campaign changed during travel");
        else
        {
            bCheckpointTravel=true;
            PendingCampaign=std::move(Travel.GetValue());
            ErrorMessage=ReadMission(UTF8_TO_TCHAR(PendingCampaign.current().c_str()),Input);
        }
        Travel.Reset();
    }
    else
        ErrorMessage=ReadCampaign(Id,PendingCampaign,&Input);
    if (!ErrorMessage.IsEmpty())
        UE_LOG(LogTemp,Error,TEXT("RTS campaign rejected: %s"),*ErrorMessage);
    return ErrorMessage.IsEmpty();
}

void ARTSMatch::PublishCampaign()
{
    auto* State=GetGameState<ARTSSnapshotState>();
    if (!State) return;
    const auto& Run=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Session;
    if (GetNetMode()==NM_Standalone && bCampaignWorld && SoloMission(Mission.definition()) &&
        (Run.endTick() || bCheckpointTravel) && rts::checkpointPhase(Run.phase()))
    {
        const auto Error=WriteCheckpoint(TEXT("Auto"),Run);
        if (!Error.IsEmpty())
        {
            UE_LOG(LogTemp,Warning,TEXT("Campaign autosave failed: %s"),*Error);
            if (auto* Player=GetWorld()->GetFirstPlayerController()) Player->ClientMessage(TEXT("Autosave failed: ")+Error);
        }
        bCheckpointTravel=false;
    }
    if (bCampaignWorld && Run.phase()!=rts::CampaignPhase::Active)
    {
        FinishShared(rts::CameraState::Interrupted);
        for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
            if (auto* PC=Cast<ARTSCommander>(It->Get())) PC->ClientEndOpening();
        PublishDebriefs(Run);
    }
    State->CampaignSummary=DescribeCampaign(Run);
    State->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("%s"),*State->CampaignSummary);
}

void ARTSSnapshotState::OnRep_CampaignSummary()
{
    UE_LOG(LogTemp,Display,TEXT("Remote %s"),*CampaignSummary);
}

void ARTSMatch::CaptureCampaignOutcome()
{
    const auto& Result=Simulation.outcome();
    if (!bCampaignWorld || !Result.ended) return;
    auto& Run=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Session;
    const auto& Definition=Mission.definition();
    for (size_t I=0;I<Definition.slots.size();++I)
    {
        if (Definition.slots[I].passive) continue;
        rts::CampaignGrants Grants;
        if (Run.definition().transfers())
        {
            for (size_t J=0;J<Definition.slots.size();++J)
            {
                const auto& Seat=Definition.slots[J];
                if (Seat.passive) continue;
                const auto* Wallet=Simulation.economy().find(Mission.owner(J));
                if (!Wallet) return;
                Grants.emplace(rts::missionKey(Seat.id),rts::campaignGrant(Run.definition(),
                    Wallet->available));
            }
        }
        if (Run.finish(Definition.id,Result.rule,Result.ended,Result.winner,Mission.owner(I),Grants))
        {
            if (Run.phase()==rts::CampaignPhase::AwaitingChoice && GetNetMode()==NM_DedicatedServer)
            {
                const auto Options=Run.options();
                if (!Options.empty()) Run.choose(Options.front()->choice);
            }
            PublishCampaign();
#if WITH_DEV_AUTOMATION_TESTS
            if (Run.phase()==rts::CampaignPhase::AwaitingChoice && GetNetMode()==NM_ListenServer &&
                FParse::Param(FCommandLine::Get(),TEXT("RTSDecisionSmoke")))
                if (auto* Host=Cast<ARTSCommander>(GetWorld()->GetFirstPlayerController()))
                    Host->RTSCampaignChoose(TEXT("Crossing"));
#endif
            bool Automatic=GetNetMode()==NM_DedicatedServer;
#if WITH_DEV_AUTOMATION_TESTS
            Automatic|=GetNetMode()==NM_ListenServer && FParse::Param(FCommandLine::Get(),TEXT("RTSTransitionSmoke"));
#endif
            if (Automatic && !Run.next().empty()) CampaignAdvanceDelay=2.;
        }
        break;
    }
}

void ARTSCommander::RTSCampaigns()
{
    for (const auto& Item:CampaignAssets())
        if (const auto* Asset=Cast<URTSCampaignDefinition>(Item.GetAsset()))
            SpatialMessage(FString::Printf(TEXT("Campaign asset id=%s entry=%s missions=%d title=%s"),
                *Asset->CampaignId,*Asset->StartingMission,Asset->Missions.Num(),*Asset->DisplayName.ToString()));
}

void ARTSCommander::RTSCampaignValidate(const FString& Id)
{
    rts::CampaignRuntime Candidate;
    const auto Error=ReadCampaign(Id,Candidate);
    SpatialMessage(Error.IsEmpty()?TEXT("Campaign validation passed: ")+Id:TEXT("Campaign rejected: ")+Error);
}

void ARTSCommander::RTSCampaignLoad(const FString& Id)
{
    auto* Match=Diagnostics();
    if (!Match) return SpatialMessage(TEXT("Campaign load requires authority"));
    auto& Run=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Session;
    if (Match->bCampaignWorld) return SpatialMessage(TEXT("Campaign world already started"));
    const auto Error=ReadCampaign(Id,Run);
    if (!Error.IsEmpty()) return SpatialMessage(TEXT("Campaign rejected: ")+Error);
    Match->PublishCampaign();
}

void ARTSCommander::RTSCampaignStart(const FString& Id)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match || !IsLocalController() || GetNetMode()!=NM_Standalone)
        return SpatialMessage(TEXT("Campaign start requires standalone authority"));
    if (!Match->MatchLifecycle.ready() || !PadCanTravel() || Match->Rules ||
        FString(FCommandLine::Get()).Contains(TEXT("-RTSMission=")) ||
        FString(FCommandLine::Get()).Contains(TEXT("-RTSCampaign=")))
        return SpatialMessage(TEXT("Start campaigns from an unpinned default session"));
    rts::CampaignRuntime Candidate;
    const auto Error=ReadCampaign(Id,Candidate);
    if (!Error.IsEmpty()) return SpatialMessage(TEXT("Campaign rejected: ")+Error);
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("RTSCampaign=")+Id);
}

void ARTSCommander::RTSCampaignChoices()
{
    if (!MissionReport.ChoiceIds.Num()) return SpatialMessage(TEXT("No pending campaign decision"));
    bReportOpen=true;
    for (int32 I=0;I<MissionReport.ChoiceIds.Num();++I)
        SpatialMessage(TEXT("Campaign option ")+MissionReport.ChoiceIds[I]+TEXT(" | ")+MissionReport.ChoiceLabels[I]);
}

void ARTSCommander::RTSCampaignChoose(const FString& ChoiceId)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match || !IsLocalController()) return SpatialMessage(TEXT("Campaign decision requires host authority"));
    auto* Store=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>();
    if (Store->Traveling.IsSet()) return SpatialMessage(TEXT("Campaign travel pending"));
    if (ResumeDecision.IsSet())
    {
        auto Candidate=ResumeDecision.GetValue();
        if (!Candidate.choose(TCHAR_TO_UTF8(*ChoiceId))) return SpatialMessage(TEXT("Invalid campaign choice"));
        ResumeTarget(std::move(Candidate));
        return;
    }
    auto& Run=Store->Session;
    if (!Match->bCampaignWorld || Run.phase()!=rts::CampaignPhase::AwaitingChoice)
        return SpatialMessage(TEXT("No pending campaign decision"));
    if (!Run.choose(TCHAR_TO_UTF8(*ChoiceId))) return SpatialMessage(TEXT("Invalid campaign choice"));
    Match->PublishCampaign();
}

void ARTSCommander::RTSCampaignNext() { TravelCampaign(false); }
void ARTSCommander::RTSCampaignRetry() { TravelCampaign(true); }

void ARTSCommander::TravelCampaign(bool Retry)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match || !IsLocalController())
        return SpatialMessage(TEXT("Campaign progression requires host authority"));
    const auto Error=Match->BeginCampaignTravel(Retry);
    if (!Error.IsEmpty()) SpatialMessage(Error);
}

FString ARTSMatch::BeginCampaignTravel(bool Retry)
{
    if (!bCampaignWorld || !MatchLifecycle.ready() || Mission.waiting()) return TEXT("No running campaign");
    auto* Store=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>();
    if (Store->Traveling.IsSet()) return TEXT("Campaign travel pending");
    auto Candidate=Store->Session;
    if (!Retry && Candidate.phase()==rts::CampaignPhase::AwaitingChoice) return TEXT("Choose a campaign route first");
    if (!(Retry ? Candidate.retry() : Candidate.advance()))
        return Retry ? TEXT("No retry available") : TEXT("No eligible next mission");
    rts::MissionDefinition Target;
    const auto Error=ReadMission(UTF8_TO_TCHAR(Candidate.current().c_str()),Target);
    if (!Error.IsEmpty()) return TEXT("Campaign rejected: ")+Error;
    const FString Id=UTF8_TO_TCHAR(Candidate.definition().id.c_str());
    FString Options=FString(FCommandLine::Get()).Contains(TEXT("-RTSCampaign="))
        ? FString() : TEXT("RTSCampaign=")+Id;
    // Re-resolve the validated game entry in the new world, including its local style.
    const FString GameId=UGameplayStatics::ParseOption(OptionsString,TEXT("RTSGame"));
    if (!GameId.IsEmpty())
    {
        Options=TEXT("RTSGame=")+GameId;
        const FString Manifest=UGameplayStatics::ParseOption(OptionsString,TEXT("RTSManifest"));
        if (!Manifest.IsEmpty()) Options+=TEXT("?RTSManifest=")+Manifest;
        const FString EntryId=UGameplayStatics::ParseOption(OptionsString,TEXT("RTSEntry"));
        if (!EntryId.IsEmpty()) Options+=TEXT("?RTSEntry=")+EntryId;
        const FString Menu=UGameplayStatics::ParseOption(OptionsString,TEXT("RTSReturnMenu"));
        if (rts::missionName(TCHAR_TO_UTF8(*Menu))) Options+=TEXT("?RTSReturnMenu=")+Menu;
    }
    if (GetNetMode()==NM_Standalone)
    {
        Store->Traveling.Emplace(std::move(Candidate));
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,Options);
        return {};
    }
    // Only live controllers can keep a seat. No name or slot supplied by a client is trusted.
    TSet<FString> Connected;
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (const auto* PC=Cast<ARTSCommander>(It->Get()); PC && !PC->CampaignSeat.IsEmpty())
            Connected.Add(PC->CampaignSeat.ToLower());
    for (const auto& Slot:Target.slots)
        if (!Slot.passive && !Connected.Contains(FString(UTF8_TO_TCHAR(Slot.id.c_str())).ToLower()))
            return TEXT("Campaign transition needs every human player");
    if (GetWorld()->WorldType==EWorldType::PIE)
        return TEXT("Use separate game processes for network campaign travel");
    FString URL=TEXT("/Engine/Maps/Entry?SeamlessTravel");
    if (GetNetMode()==NM_ListenServer) URL+=TEXT("?listen");
    if (!Options.IsEmpty()) URL+=TEXT("?")+Options;
    Store->Traveling.Emplace(std::move(Candidate));
    if (!GetWorld()->ServerTravel(URL,true))
    {
        Store->Traveling.Reset();
        return TEXT("Campaign server travel rejected");
    }
    UE_LOG(LogTemp,Display,TEXT("Campaign server travel target=%s"),UTF8_TO_TCHAR(Target.id.c_str()));
    return {};
}

bool ARTSMatch::ApplyCampaignGrants(rts::MissionDefinition& Input,FString& ErrorMessage)
{
    const auto* Grants=PendingCampaign.incoming();
    if (!Grants) return true;
    const auto& Ledger=Simulation.economy();
    for (auto& Slot:Input.slots)
    {
        if (Slot.passive) continue;
        const auto Found=Grants->find(rts::missionKey(Slot.id));
        if (Found==Grants->end())
        {
            ErrorMessage=TEXT("Missing carryover seat");
            return false;
        }
        const auto& Grant=Found->second;
        auto Values=Grant.extra;
        Values.emplace(1,Grant.metal);
        Values.emplace(2,Grant.energy);
        for (const auto& Row:Values)
        {
            const int Key=Row.first;
            if (!Ledger.caps().count(Key)) { ErrorMessage=TEXT("Missing carryover resource"); return false; }
            const int Opening=Slot.resources.count(Key)?Slot.resources.at(Key):Ledger.opening().at(Key);
            Slot.resources[Key]=rts::campaignOpening(Opening,Row.second,Ledger.caps().at(Key));
        }
        UE_LOG(LogTemp,Display,TEXT("Campaign opening seat=%s metal=%d energy=%d"),
            UTF8_TO_TCHAR(Slot.id.c_str()),Slot.resources.at(1),Slot.resources.at(2));
    }
    return true;
}

void ARTSCommander::RTSCampaignHistory()
{
    if (!Diagnostics()) return;
    const auto& Records=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Session.history();
    if (Records.empty()) return SpatialMessage(TEXT("No campaign results"));
    for (const auto& Record:Records)
        SpatialMessage(FString::Printf(TEXT("Campaign result mission=%s rule=%s tick=%llu winner=%d choice=%s"),
            UTF8_TO_TCHAR(Record.mission.c_str()),UTF8_TO_TCHAR(Record.rule.c_str()),
            static_cast<unsigned long long>(Record.tick),Record.winner,
            Record.choice.empty()?TEXT("-"):UTF8_TO_TCHAR(Record.choice.c_str())));
}

void ARTSCommander::RTSCampaignStatus()
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    SpatialMessage(State && !State->CampaignStatus().IsEmpty()?State->CampaignStatus():FString(TEXT("No campaign")));
}

void ARTSCommander::RTSCampaignMissions()
{
    if (!Diagnostics()) return;
    const auto& List=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Session.definition().missions;
    if (List.empty()) return SpatialMessage(TEXT("No campaign"));
    for (size_t I=0;I<List.size();++I)
        SpatialMessage(FString::Printf(TEXT("Campaign mission %d: %s"),int32(I+1),UTF8_TO_TCHAR(List[I].c_str())));
}

void ARTSCommander::RTSCampaignAbort()
{
    auto* Match=Diagnostics();
    if (!Match) return SpatialMessage(TEXT("Campaign abort requires authority"));
    auto& Run=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Session;
    if (GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Traveling.IsSet())
        return SpatialMessage(TEXT("Campaign travel pending"));
    if (!Run.abort()) return SpatialMessage(TEXT("No abortable campaign"));
    Match->PublishCampaign();
}

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
namespace
{
bool CreateCampaignExample(const FString& Id,const FString& Title,const FString& Summary,const TArray<FString>& List,
                           const TArray<FRTSCampaignLink>& Links={},int Metal=0,int Energy=0,const TArray<FRTSOpeningCamera>& Cameras={},
                           const TArray<FRTSMissionBrief>& Briefings={})
{
    const FString Path=TEXT("/Game/Campaigns/")+Id;
    if (FPackageName::DoesPackageExist(Path)) return true;
    UPackage* Package=CreatePackage(*Path);
    auto* Asset=NewObject<URTSCampaignDefinition>(Package,*Id,RF_Public|RF_Standalone);
    Asset->CampaignId=Id;
    Asset->DisplayName=FText::FromString(Title);
    Asset->Description=FText::FromString(Summary);
    Asset->StartingMission=List[0];
    Asset->Missions=List;
    Asset->Links=Links;
    Asset->OpeningCameras=Cameras;
    Asset->Briefings=Briefings;
    Asset->MetalCarryLimit=Metal;
    Asset->EnergyCarryLimit=Energy;
    if (Links.Num()) Asset->SchemaVersion=2;
    FAssetRegistryModule::AssetCreated(Asset);
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Asset,*File,Save);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSCampaignTest,"RTS.Foundation.Campaign",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSCampaignTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateCampaignExamples")))
    {
        TestTrue(TEXT("Approach"),CreateRTSSequenceExample());
        TestTrue(TEXT("SignalChain"),CreateCampaignExample(TEXT("SignalChain"),TEXT("Signal Chain"),
            TEXT("Choose whether to secure the crossing before lighting the ridge beacon."),
            {TEXT("LastScout"),TEXT("CrossingGuard"),TEXT("RidgeGuard")},
            {{TEXT("LastScout"),TEXT("EastLost"),TEXT("CrossingGuard"),TEXT("Crossing"),TEXT("Secure the river first")},
             {TEXT("LastScout"),TEXT("EastLost"),TEXT("RidgeGuard"),TEXT("Ridge"),TEXT("Race to the beacon")},
             {TEXT("CrossingGuard"),TEXT("EastLost"),TEXT("RidgeGuard")}},120,40,
            {{TEXT("LastScout"),3,45,-60,3300,65,{{3,0,-45,2100,55}},TEXT("Approach"),
                {{0,3,TEXT("Scout"),TEXT("The signal fires have gone dark.")},
                 {3,6,TEXT("Command"),TEXT("Find a way through to the ridge.")}},true},
             {TEXT("CrossingGuard"),3,90,-55,3100,60,{},TEXT(""),
                {{0,3,TEXT("Engineer"),TEXT("Our supplies have reached the ford.")}},true},
             {TEXT("RidgeGuard"),3,-60,-45,3600,60,{},TEXT(""),
                {{0,3,TEXT("Keeper"),TEXT("One last climb to the beacon.")}},true}},
            {{TEXT("LastScout"),TEXT("Broken signals"),TEXT("Outlast the rival scout to control the route."),
                TEXT("Choose the approach to the beacon."),TEXT("The rival patrol controls the route.")},
             {TEXT("CrossingGuard"),TEXT("Hold the ford"),TEXT("Keep your scout alive at the crossing."),
                TEXT("The convoy can pass."),TEXT("The crossing is lost.")},
             {TEXT("RidgeGuard"),TEXT("Light the beacon"),TEXT("Protect your last scout on the ridge."),
                TEXT("Your beacon lights the valley."),TEXT("The rival banner flies over the ridge.")}}));
        TestTrue(TEXT("PassageOfDawn"),CreateCampaignExample(TEXT("PassageOfDawn"),TEXT("Passage of Dawn"),
            TEXT("Secure a foothold and decide where to send the reserve."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion"),TEXT("HoldTheLine")},
            {{TEXT("FinalStand"),TEXT("Captured"),TEXT("IndustrialExpansion"),TEXT("Supply"),TEXT("Rebuild the factory")},
             {TEXT("FinalStand"),TEXT("Captured"),TEXT("HoldTheLine"),TEXT("Defend"),TEXT("Reinforce the line")},
             {TEXT("FinalStand"),TEXT("Timeout"),TEXT("HoldTheLine")},
             {TEXT("IndustrialExpansion"),TEXT("IndustryOnline"),TEXT("HoldTheLine")}},150,60,
            {{TEXT("FinalStand"),3,45,-55,3000,60,{},TEXT(""),
                {{0,3,TEXT("Courier"),TEXT("The reserve awaits your orders.")}}},
             {TEXT("HoldTheLine"),3,-45,-60,3200,60,{},TEXT(""),
                {{0,3,TEXT("Captain"),TEXT("Hold until the convoy is clear.")}}}},
            {{TEXT("FinalStand"),TEXT("First light"),TEXT("Reach the checkpoint at (300, 0, 0) before the deadline."),
                TEXT("Direct the reserve."),TEXT("Fall back to the line.")},
             {TEXT("IndustrialExpansion"),TEXT("Build the reserve"),TEXT("Build a factory and train a soldier."),
                TEXT("The reserve is ready."),TEXT("The factory fell silent.")},
             {TEXT("HoldTheLine"),TEXT("Last light"),TEXT("Hold the line until the convoy escapes."),
                TEXT("The convoy reached safety."),TEXT("The convoy was cut off.")}}));
        TestTrue(TEXT("SharedApproach"),CreateCampaignExample(TEXT("SharedApproach"),TEXT("Shared Approach"),
            TEXT("Two commanders share the approach and vote to skip."),
            {TEXT("LastScout"),TEXT("CrossingGuard")},{},0,0,
            {{TEXT("LastScout"),3,45,-60,3300,65,{{3,0,-45,2100,55}},TEXT("Approach"),
                {{0,3,TEXT("West"),TEXT("Patrols in position.")},{3,6,TEXT("East"),TEXT("Watch the crossing.")}},true},
             {TEXT("CrossingGuard"),3,90,-60,3100,60,{},TEXT(""),{},true}}));
        TestTrue(TEXT("JointWatch"),CreateCampaignExample(TEXT("JointWatch"),TEXT("Joint Watch"),
            TEXT("Coordinate a two-shot patrol even when the optional sequence is missing."),
            {TEXT("LastScout"),TEXT("RidgeGuard")},{},0,0,
            {{TEXT("LastScout"),3,60,-70,3800,70,{{3,-60,-30,2000,50}},TEXT("MissingApproach"),
                {{0,3,TEXT("Patrol"),TEXT("Hold your positions.")},{3,6,TEXT("Patrol"),TEXT("Move to the ridge.")}},true}}));
        TestTrue(TEXT("Crossroads"),CreateCampaignExample(TEXT("Crossroads"),TEXT("Crossroads"),
            TEXT("Decide how to use the captured crossing."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion"),TEXT("HoldTheLine")},
            {{TEXT("FinalStand"),TEXT("Captured"),TEXT("IndustrialExpansion"),TEXT("Supply"),TEXT("Supply the factory")},
             {TEXT("FinalStand"),TEXT("Captured"),TEXT("HoldTheLine"),TEXT("Defend"),TEXT("Reinforce the line")},
             {TEXT("FinalStand"),TEXT("Timeout"),TEXT("HoldTheLine")}},0,0,{},
            {{TEXT("FinalStand"),TEXT("The road divides"),TEXT("Reach (300, 0, 0) in 30 seconds to choose your route."),
              TEXT("The crossing is yours. Decide where to send the convoy."),TEXT("The road closed. Fall back to defend the line.")}}));
        TestTrue(TEXT("ScoutCouncil"),CreateCampaignExample(TEXT("ScoutCouncil"),TEXT("Scout Council"),
            TEXT("The host directs the surviving patrol."),
            {TEXT("LastScout"),TEXT("CrossingGuard"),TEXT("RidgeGuard")},
            {{TEXT("LastScout"),TEXT("EastLost"),TEXT("CrossingGuard"),TEXT("Crossing"),TEXT("Guard the river crossing")},
             {TEXT("LastScout"),TEXT("EastLost"),TEXT("RidgeGuard"),TEXT("Ridge"),TEXT("Take the ridge")}},120,40,{},
            {{TEXT("LastScout"),TEXT("Border patrol"),TEXT("Protect your scout."),
              TEXT("The patrol survived."),TEXT("Your scout was lost.")}}));
        TestTrue(TEXT("FrontierOrders"),CreateCampaignExample(TEXT("FrontierOrders"),TEXT("Frontier Orders"),
            TEXT("Take the crossing to supply the factory or fall back to defend the line."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion"),TEXT("HoldTheLine")},
            {{TEXT("FinalStand"),TEXT("Captured"),TEXT("IndustrialExpansion")},
             {TEXT("FinalStand"),TEXT("Timeout"),TEXT("HoldTheLine")}},0,0,{},
            {{TEXT("FinalStand"),TEXT("Secure the crossing"),
              TEXT("Move the scout to the checkpoint at (300, 0, 0) before the deadline. You have 30 seconds."),
              TEXT("The road is open. Your convoy can reach the factory."),
              TEXT("The convoy missed its window. Fall back to the command factory.")},
             {TEXT("IndustrialExpansion"),TEXT("Supply the front"),
              TEXT("Keep your worker alive. Deliver Metal twice, build a factory and train a soldier before the contract expires."),
              TEXT("The first soldier is ready. The supply route is secure."),
              TEXT("The factory contract failed. Protect your worker and try again.")},
             {TEXT("HoldTheLine"),TEXT("Defend the line"),
              TEXT("Use both guards to protect the command factory against the raiders until relief arrives."),
              TEXT("The line held. Relief has arrived."),TEXT("The defense failed. Regroup and try again.")}}));
        TestTrue(TEXT("ScoutOrders"),CreateCampaignExample(TEXT("ScoutOrders"),TEXT("Scout Orders"),
            TEXT("Two scouts contest the border. Each commander receives a personal report."),
            {TEXT("LastScout")},{},0,0,{},
            {{TEXT("LastScout"),TEXT("Border watch"),TEXT("Keep your scout alive. The first side to lose its scout loses the mission."),
              TEXT("Your scout held the border."),TEXT("Your scout was lost. The border is exposed.")}}));
        TestTrue(TEXT("CheckpointRadio"),CreateCampaignExample(TEXT("CheckpointRadio"),TEXT("Checkpoint Radio"),
            TEXT("Hear from the scouts at the checkpoint and the factory."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion")},{},0,0,
            {{TEXT("FinalStand"),3,45,-60,3300,65,{{3,0,-45,2100,55}},TEXT("Approach"),
                {{0,2.75,TEXT("Scout"),TEXT("I can see the checkpoint. The road is clear.")},
                 {3,6,TEXT("Command"),TEXT("Secure the crossing. We need that road to reach the factory.")}}},
             {TEXT("IndustrialExpansion"),6,90,-50,3600,65,{},TEXT(""),
                {{0,3,TEXT("Engineer"),TEXT("The first convoy made it through.")},
                 {3,6,TEXT("Command"),TEXT("Bring the factory online.")}}}}));
        TestTrue(TEXT("SilentRelay"),CreateCampaignExample(TEXT("SilentRelay"),TEXT("Silent Relay"),
            TEXT("Both scouts receive the same dispatch over fallback camera shots."),
            {TEXT("LastScout"),TEXT("CrossingGuard")},{},0,0,
            {{TEXT("LastScout"),3,90,-60,3100,60,{{3,-30,-40,2200,55}},TEXT("MissingApproach"),
                {{0,3,TEXT("West"),TEXT("East, do you read me?")},
                 {3,6,TEXT("East"),TEXT("Loud and clear. Hold the crossing.")}}}}));
        TestTrue(TEXT("SafeLanding"),CreateCampaignExample(TEXT("SafeLanding"),TEXT("Safe Landing"),
            TEXT("An intentionally absent optional sequence falls back to two tactical shots."),
            {TEXT("FinalStand")},{},0,0,
            {{TEXT("FinalStand"),2,30,-60,3200,65,{{2,-45,-40,1900,55}},TEXT("MissingApproach")}}));
        TestTrue(TEXT("HighApproach"),CreateCampaignExample(TEXT("HighApproach"),TEXT("High Approach"),
            TEXT("Follow a Sequencer camera down to the checkpoint, then return to tactical play."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion")},{},0,0,
            {{TEXT("FinalStand"),2,45,-60,3300,65,{{2,0,-45,2100,55}},TEXT("Approach")}}));
        TestTrue(TEXT("RelayApproach"),CreateCampaignExample(TEXT("RelayApproach"),TEXT("Relay Approach"),
            TEXT("Two commanders view the crossing through local Sequencer cameras."),
            {TEXT("LastScout"),TEXT("CrossingGuard")},{},0,0,
            {{TEXT("LastScout"),3,90,-60,3100,60,{},TEXT("Approach")}}));
        TestTrue(TEXT("SignalHeights"),CreateCampaignExample(TEXT("SignalHeights"),TEXT("Signal Heights"),
            TEXT("Three views of the checkpoint followed by a two-shot factory opening."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion")},{},0,0,
            {{TEXT("FinalStand"),3,45,-65,4400,75,{{2,-30,-35,2600,60},{2,0,-45,1700,50}}},
             {TEXT("IndustrialExpansion"),2,90,-50,3600,65,{{2,-45,-35,2100,55}}}}));
        TestTrue(TEXT("TwinVigil"),CreateCampaignExample(TEXT("TwinVigil"),TEXT("Twin Vigil"),
            TEXT("Observe the crossing while both commanders remain in the live match."),
            {TEXT("LastScout"),TEXT("CrossingGuard")},{},0,0,
            {{TEXT("LastScout"),4,60,-70,3800,70,{{3,-60,-30,2000,50}}}}));
        TestTrue(TEXT("Ridgeline"),CreateCampaignExample(TEXT("Ridgeline"),TEXT("Ridgeline"),
            TEXT("Survey the checkpoint and the factory from two different angles."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion")},{},0,0,
            {{TEXT("FinalStand"),4,45,-30,2800,55},{TEXT("IndustrialExpansion"),3,-60,-50,4200,65}}));
        TestTrue(TEXT("CrossingWatch"),CreateCampaignExample(TEXT("CrossingWatch"),TEXT("Crossing Watch"),
            TEXT("Each commander sees a high view of their own starting position."),
            {TEXT("LastScout"),TEXT("CrossingGuard")},{},0,0,
            {{TEXT("LastScout"),5,90,-70,3800,70}}));
        TestTrue(TEXT("SupplyConvoy"),CreateCampaignExample(TEXT("SupplyConvoy"),TEXT("Supply Convoy"),
            TEXT("Bring available supplies from the checkpoint to the industrial base."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion")},{},150,60));
        TestTrue(TEXT("BorderRelay"),CreateCampaignExample(TEXT("BorderRelay"),TEXT("Border Relay"),
            TEXT("Two commanders travel together to guard the crossing."),
            {TEXT("LastScout"),TEXT("CrossingGuard")},{},120,40));
        TestTrue(TEXT("CheckpointTrail"),CreateCampaignExample(TEXT("CheckpointTrail"),TEXT("Checkpoint Trail"),
            TEXT("Capture the checkpoint and resume at the industrial contract."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion")}));
        TestTrue(TEXT("ReliefWatch"),CreateCampaignExample(TEXT("ReliefWatch"),TEXT("Relief Watch"),
            TEXT("A missed checkpoint leads to a factory contract instead of immediate defense."),
            {TEXT("FinalStand"),TEXT("IndustrialExpansion"),TEXT("HoldTheLine")},
            {{TEXT("FinalStand"),TEXT("Captured"),TEXT("HoldTheLine")},
             {TEXT("FinalStand"),TEXT("Timeout"),TEXT("IndustrialExpansion")},
             {TEXT("IndustrialExpansion"),TEXT("IndustryOnline"),TEXT("HoldTheLine")}}));
        TestTrue(TEXT("ForkedPass"),CreateCampaignExample(TEXT("ForkedPass"),TEXT("Forked Pass"),
            TEXT("Capture the checkpoint to advance or defend the line after a timeout."),
            {TEXT("FinalStand"),TEXT("HoldTheLine"),TEXT("OperationNorthernPass")},
            {{TEXT("FinalStand"),TEXT("Captured"),TEXT("OperationNorthernPass")},
             {TEXT("FinalStand"),TEXT("Timeout"),TEXT("HoldTheLine")},
             {TEXT("HoldTheLine"),TEXT("LineHeld"),TEXT("OperationNorthernPass")}}));
        TestTrue(TEXT("FactoryRelief"),CreateCampaignExample(TEXT("FactoryRelief"),TEXT("Factory Relief"),
            TEXT("A late factory must recover by taking the checkpoint."),
            {TEXT("IndustrialExpansion"),TEXT("FinalStand"),TEXT("HoldTheLine")},
            {{TEXT("IndustrialExpansion"),TEXT("IndustryOnline"),TEXT("HoldTheLine")},
             {TEXT("IndustrialExpansion"),TEXT("ContractExpired"),TEXT("FinalStand")},
             {TEXT("FinalStand"),TEXT("Captured"),TEXT("HoldTheLine")}}));
        TestTrue(TEXT("NorthernFront"),CreateCampaignExample(TEXT("NorthernFront"),TEXT("The Northern Front"),
            TEXT("Build a factory, defend the line and secure the pass."),
            {TEXT("IndustrialExpansion"),TEXT("HoldTheLine"),TEXT("OperationNorthernPass")}));
        TestTrue(TEXT("TrainingCampaign"),CreateCampaignExample(TEXT("TrainingCampaign"),TEXT("Checkpoint Training"),
            TEXT("Reach the checkpoint before the deadline."),{TEXT("FinalStand")}));
        TestTrue(TEXT("BorderCommand"),CreateCampaignExample(TEXT("BorderCommand"),TEXT("Border Command"),
            TEXT("Protect the West scout in a two-player match."),{TEXT("LastScout")}));
    }
    rts::CampaignRuntime Branch;
    if (!TestTrue(TEXT("Resolve decision asset"),ReadCampaign(TEXT("Crossroads"),Branch).IsEmpty())) return false;
    TestTrue(TEXT("Offer routes on capture"),Branch.start("FinalStand") &&
        Branch.finish("FinalStand","Captured",2,256,256) && Branch.options().size()==2 && !Branch.advance());
    TestTrue(TEXT("Choose alternate route once"),Branch.choose("defend") && !Branch.choose("Supply") &&
        Branch.next()=="HoldTheLine" && Branch.advance() && Branch.history().size()==1);
    rts::CampaignRuntime TestRun;
    rts::MissionDefinition First;
    TestFalse(TEXT("Reject unknown campaign"),ReadCampaign(TEXT("MissingCampaign"),TestRun).IsEmpty());
    TestFalse(TEXT("Reject asset paths"),ReadCampaign(TEXT("../NorthernFront"),TestRun).IsEmpty());
    for (const auto* Name:{TEXT("SignalChain"),TEXT("PassageOfDawn"),TEXT("SharedApproach"),TEXT("JointWatch"),TEXT("Crossroads"),TEXT("ScoutCouncil"),TEXT("FrontierOrders"),TEXT("ScoutOrders"),TEXT("CheckpointRadio"),TEXT("SilentRelay"),TEXT("SafeLanding"),TEXT("HighApproach"),TEXT("RelayApproach"),TEXT("SignalHeights"),TEXT("TwinVigil"),TEXT("Ridgeline"),TEXT("CrossingWatch"),TEXT("SupplyConvoy"),TEXT("BorderRelay"),TEXT("CheckpointTrail"),TEXT("ReliefWatch"),TEXT("FactoryRelief"),TEXT("ForkedPass"),TEXT("TrainingCampaign"),TEXT("BorderCommand"),TEXT("northernfront")})
        if (!TestEqual(TEXT("Resolve and validate every mission"),ReadCampaign(Name,TestRun,&First),FString())) return false;
    TestTrue(TEXT("Ordered missions"),TestRun.definition().missions==
        std::vector<std::string>{"IndustrialExpansion","HoldTheLine","OperationNorthernPass"});
    TestTrue(TEXT("Entry matches mission"),First.id=="IndustrialExpansion" && TestRun.start(First.id));
    TestTrue(TEXT("Victory exposes next ID"),TestRun.finish(First.id,"IndustryOnline",381,256,256) &&
        TestRun.next()=="HoldTheLine");
    rts::CampaignCheckpoint Saved;
    rts::CampaignRuntime Restored;
    TestTrue(TEXT("Round trip with live mission rules"),
        rts::decodeCheckpoint(rts::encodeCheckpoint(TestRun),Saved).empty() &&
        ReadCampaign(TEXT("NorthernFront"),Restored).IsEmpty() &&
        rts::restoreCheckpoint(Saved,Restored,MatchesOutcome).empty() && Restored.next()=="HoldTheLine");
    if (Saved.history.empty()) return false;
    Saved.history.front().rule="MissingRule";
    rts::CampaignRuntime Invalid;
    TestTrue(TEXT("Reject retired outcome without starting a mission"),
        ReadCampaign(TEXT("NorthernFront"),Invalid).IsEmpty() &&
        !rts::restoreCheckpoint(Saved,Invalid,MatchesOutcome).empty() &&
        Invalid.phase()==rts::CampaignPhase::Loaded);
    rts::CampaignRuntime Fork;
    if (!TestEqual(TEXT("Branching campaign"),ReadCampaign(TEXT("ForkedPass"),Fork),FString())) return false;
    TestTrue(TEXT("Recovery path rejoins final mission"),Fork.start("FinalStand") &&
        Fork.finish("FinalStand","Timeout",601,-1,3) && Fork.advance() && Fork.current()=="HoldTheLine" &&
        Fork.finish("HoldTheLine","LineHeld",620,3,3) && Fork.advance() &&
        Fork.current()=="OperationNorthernPass" && Fork.history().size()==2);
    return true;
}
#endif
