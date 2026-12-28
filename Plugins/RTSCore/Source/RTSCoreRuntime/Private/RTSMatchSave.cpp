#include "RTSMatchSave.h"
#include "RTSMatch.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

#include "RTSVisuals.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
FString MatchFolder()
{
    return FPaths::ProjectSavedDir()/TEXT("SaveGames/Matches");
}

FString MatchPath(const FString& Slot)
{
    return MatchFolder()/(TEXT("slot_")+Slot.ToLower()+TEXT(".rtsg"));
}

bool ValidMatchSlot(const FString& Slot)
{
    return Slot.Len()<=32 && rts::MatchSave::validSlot(TCHAR_TO_UTF8(*Slot));
}

bool ReadMatchFile(const FString& Path,rts::MatchSave::Bytes& Bytes)
{
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
    if (!Reader) return false;
    const int64 Size=Reader->TotalSize();
    if (Size<=0 || Size>int64(rts::MatchSave::maxBytes)) return false;
    Bytes.resize(size_t(Size));
    Reader->Serialize(Bytes.data(),Size);
    return !Reader->IsError() && Reader->Close();
}

bool WriteMatchFile(const FString& Path,const rts::MatchSave::Bytes& Bytes)
{
    auto& Files=IFileManager::Get();
    if (!Files.MakeDirectory(*MatchFolder(),true)) return false;
    const FString Temp=Path+TEXT(".tmp");
    const FString Backup=Path+TEXT(".bak");
    rts::MatchSave::Bytes Readback;
    if (!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Bytes.data(),int64(Bytes.size())),*Temp) ||
        !ReadMatchFile(Temp,Readback) || Readback!=Bytes)
    {
        Files.Delete(*Temp);
        return false;
    }
    const bool Existing=Files.FileExists(*Path);
    if (Existing && !Files.Move(*Backup,*Path,true))
    {
        Files.Delete(*Temp);
        return false;
    }
    if (Files.Move(*Path,*Temp,false)) return true;
    if (Existing) Files.Move(*Path,*Backup,false);
    Files.Delete(*Temp);
    return false;
}
}

ARTSMatch* ARTSCommander::SaveContext()
{
    auto* Match=Diagnostics();
    if (!Match) return nullptr;
    if (GetNetMode()!=NM_Standalone || GetWorld()->GetNumPlayerControllers()!=1)
    {
        SpatialMessage(TEXT("RTS match saves require standalone play"));
        return nullptr;
    }
    const auto* Store=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>();
    if (!GetPlayerState<APlayerState>() || Store->Traveling.IsSet() || Match->CampaignAdvanceDelay>=0 ||
        Match->SharedToken.IsValid() || Match->ScriptOwner.IsValid() || bRunningScript ||
        Match->Mission.waiting() || Match->Performance.IsValid())
    {
        SpatialMessage(TEXT("RTS match save/load unavailable during setup, scripts, benchmarks or travel"));
        return nullptr;
    }
    return Match;
}

void ARTSCommander::RTSSave(const FString& Slot)
{
    if (!ValidMatchSlot(Slot) || !rts::MatchSave::manualSlot(TCHAR_TO_UTF8(*Slot)))
        return SpatialMessage(TEXT("RTS invalid or reserved save slot"));
    SaveMatch(Slot);
}

void ARTSCommander::RTSQuickSave() { SaveMatch(TEXT("Quick")); }
void ARTSCommander::RTSQuickLoad() { LoadMatch(TEXT("Quick"),false); }
void ARTSCommander::RTSLoad(const FString& Slot) { LoadMatch(Slot,false); }
void ARTSCommander::RTSLoadBackup(const FString& Slot) { LoadMatch(Slot,true); }

void ARTSCommander::RTSSaves()
{
    if (!SaveContext()) return;
    TArray<FString> Names;
    IFileManager::Get().FindFiles(Names,*(MatchFolder()/TEXT("slot_*.rtsg")),true,false);
    Names.Sort();
    int32 Count=0;
    for (const auto& Name:Names)
    {
        const FString Slot=FPaths::GetBaseFilename(Name).Mid(5);
        if (!ValidMatchSlot(Slot)) continue;
        const FString Path=MatchPath(Slot);
        SpatialMessage(FString::Printf(TEXT("RTS match slot=%s bytes=%lld backup=%d"),*Slot,
            IFileManager::Get().FileSize(*Path),int32(IFileManager::Get().FileExists(*(Path+TEXT(".bak"))))));
        ++Count;
    }
    SpatialMessage(FString::Printf(TEXT("RTS match slots=%d"),Count));
}

void ARTSCommander::SaveMatch(const FString& Slot)
{
    auto* Match=SaveContext();
    if (!Match) return;
    if (bAwaitingStart || Cinematic.active() || SequenceActor || Match->Simulation.outcome().ended)
        return SpatialMessage(TEXT("RTS save requires active gameplay"));
    auto Source=std::make_unique<rts::SimulationState>();
    CaptureState(*Match,*Source);
    rts::MatchSave::Bytes Bytes;
    if (!rts::MatchSave::encode(*Source,TCHAR_TO_UTF8(*Match->MissionMap()),Bytes))
        return SpatialMessage(TEXT("RTS save rejected by simulation"));
    if (!WriteMatchFile(MatchPath(Slot),Bytes))
        return SpatialMessage(TEXT("RTS save failed writing match file"));
    SpatialMessage(FString::Printf(TEXT("RTS saved slot=%s tick=%llu hash=%016llX bytes=%llu"),
        *Slot.ToLower(),Source->model.time(),Source->model.diagnosticHash(),uint64(Bytes.size())));
}

void ARTSCommander::LoadMatch(const FString& Slot,bool Backup)
{
    auto* Match=SaveContext();
    if (!Match) return;
    if (!ValidMatchSlot(Slot)) return SpatialMessage(TEXT("RTS invalid save slot"));
    rts::MatchSave::Bytes Bytes;
    if (!ReadMatchFile(MatchPath(Slot)+(Backup?TEXT(".bak"):TEXT("")),Bytes))
        return SpatialMessage(TEXT("RTS load failed reading match file"));
    auto Current=std::make_unique<rts::SimulationState>();
    CaptureState(*Match,*Current);
    auto Loaded=std::make_unique<rts::SimulationState>();
    const int32 OwnerKey=GetPlayerState<APlayerState>()->GetPlayerId();
    auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    FGuid Identity;
    if (!State || !rts::MatchSave::decode(Bytes,TCHAR_TO_UTF8(*Match->MissionMap()),*Current,OwnerKey,*Loaded) ||
        !FGuid::ParseExact(UTF8_TO_TCHAR(Loaded->matchId.c_str()),EGuidFormats::Digits,Identity) || !Identity.IsValid())
        return SpatialMessage(TEXT("RTS load rejected: corrupt or incompatible match"));

    // Prepare the replacement presenter first. Keep fogged entities out of both
    // the public snapshot and the local mesh batches.
    auto* Visuals=GetWorld()->SpawnActor<ARTSVisuals>();
    if (!Visuals) return SpatialMessage(TEXT("RTS load failed creating visuals"));
    if (Match->Rules)
        for (const auto& Type:Match->Rules->Types) Visuals->Configure(*Type);
    std::map<rts::Id,rts::Entity> Visible;
    const auto* Sight=Loaded->model.sight(OwnerKey);
    for (const auto& Row:Loaded->model.state())
    {
        if (!Match->SightRules.mobile) Visuals->Sync(Row.first,&Row.second,OwnerKey);
        else if (Sight && Loaded->intelligence.permits(Sight,Row.first))
        {
            const auto It=Visible.emplace(Row.first,Loaded->intelligence.report(*Sight,OwnerKey,Row.second)).first;
            Visuals->Sync(Row.first,&It->second,OwnerKey);
        }
    }

    StopCinematic(rts::CameraState::Interrupted);
    ClientEndOpening();
    ResetPad();
    RTSClearSelection();
    Picked={};
    ResumeDecision.Reset();
    bReportOpen=bAwaitingStart=bStrategyOpen=false;
    MissionNotice.Reset();
    Feedback.Reset();
    Match->Recent.Reset();
    if (Match->Presenter) Match->Presenter->Destroy();
    Match->Presenter=Visuals;
    Match->LocalSight=std::move(Visible);
    Match->RuntimeMatchId=State->RuntimeMatchId=Identity;
    Match->RuntimePlayers=std::move(Loaded->participants);
    Match->Simulation=std::move(Loaded->model);
    Match->Mission=std::move(Loaded->mission);
    Match->IntelRules=Loaded->intelligence;
    Match->FirstOwner=Loaded->firstOwner;
    Match->NativeJoinIndex=Loaded->joinIndex;
    Match->PendingCampaign=std::move(Loaded->pendingCampaign);
    auto* Store=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>();
    Store->Session=std::move(Loaded->campaign);
    if (Match->bCampaignWorld) Match->PublishCampaign();

    const auto& Model=Match->Simulation;
    Match->PublishedSight=Model.sightChanged();
    Match->PublishedTerritory=Model.territoryChanged();
    State->SeedAuthority(Model,Match->SightRules.mobile!=0);
    PrivateView.ResetAuthority();
    if (Match->SightRules.mobile) PrivateView.ProjectFor(Model,OwnerKey,Match->IntelRules,{},true);
    if (const auto* Wallet=Model.economy().find(OwnerKey)) NextTrade=Wallet->lastRequest;
    Funds=Match->BalanceFor(OwnerKey);
    if (Match->Mission.active()) Match->RefreshMissionViews();
    Match->LastAutoTick=Model.time();
    SpatialMessage(FString::Printf(TEXT("RTS loaded slot=%s tick=%llu hash=%016llX backup=%d"),
        *Slot.ToLower(),Model.time(),Model.diagnosticHash(),int32(Backup)));
}

void ARTSMatch::StartPlay()
{
    Super::StartPlay();
#if !UE_BUILD_SHIPPING
    if (!bSimulationReady || GetNetMode()!=NM_Standalone) return;
    int32 Seconds=300;
    FParse::Value(FCommandLine::Get(),TEXT("RTSAutoSaveSeconds="),Seconds);
    AutoInterval=uint64(FMath::Clamp(Seconds,0,86400))*Simulation.rate();
    LastAutoTick=Simulation.time();
#endif
}

void ARTSMatch::CheckAutoSave()
{
    if (!AutoInterval || Simulation.time()<LastAutoTick || Simulation.time()-LastAutoTick<AutoInterval ||
        Simulation.outcome().ended || ScriptOwner.IsValid() || SharedToken.IsValid() ||
        Performance.IsValid() || Mission.waiting() || CampaignAdvanceDelay>=0) return;
    auto* PC=Cast<ARTSCommander>(GetWorld()->GetFirstPlayerController());
    if (!PC || PC->bAwaitingStart || PC->Cinematic.active() || PC->SequenceActor ||
        GetWorld()->GetNumPlayerControllers()!=1) return;
    // Throttle failed writes too, including a read-only or full disk.
    LastAutoTick=Simulation.time();
    PC->SaveMatch(TEXT("Auto"));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMatchSaveTest,"RTS.Foundation.SaveLoad",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMatchSaveTest::RunTest(const FString&)
{
    const FString Slot=TEXT("Test")+FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(24);
    const FString Path=MatchPath(Slot);
    TestTrue(TEXT("Slot boundaries"),ValidMatchSlot(Slot) && !ValidMatchSlot(TEXT("../Escape")));
    rts::SimulationState Game,Loaded;
    Game.matchId="Standalone";
    if (!Game.participants.assign(Game.participants.allocate(),"West") ||
        !Game.model.configure(20,{{1,0}}) || !Game.model.setPaused(true) ||
        !Game.model.submit({rts::Action::Spawn,1,1,0})) return false;
    rts::MatchSave::Bytes First,Second,Disk;
    const bool Passed=rts::MatchSave::encode(Game,"World",First) && WriteMatchFile(Path,First) &&
        Game.model.step() && rts::MatchSave::encode(Game,"World",Second) && WriteMatchFile(Path,Second) &&
        ReadMatchFile(Path,Disk) && Disk==Second && rts::MatchSave::decode(Disk,"World",Game,1,Loaded) &&
        Loaded.model.time()==1 && ReadMatchFile(Path+TEXT(".bak"),Disk) && Disk==First &&
        !rts::MatchSave::decode(Disk,"Other",Game,1,Loaded) && Loaded.model.time()==1 &&
        rts::MatchSave::decode(Disk,"World",Game,1,Loaded) && Loaded.model.time()==0 &&
        Loaded.model.step() && Loaded.model.diagnosticHash()==Game.model.diagnosticHash();
    IFileManager::Get().Delete(*Path);
    IFileManager::Get().Delete(*(Path+TEXT(".bak")));
    TestTrue(TEXT("Save, overwrite, reject a mismatched world and recover backup"),Passed);
    return Passed;
}
#endif
