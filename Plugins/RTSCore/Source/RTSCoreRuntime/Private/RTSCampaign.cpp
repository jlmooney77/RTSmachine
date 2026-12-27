#include "RTSCampaign.h"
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
#endif

rts::CampaignDefinition URTSCampaignDefinition::ToCampaign() const
{
    rts::CampaignDefinition Data;
    Data.schema=SchemaVersion;
    Data.id=TCHAR_TO_UTF8(*CampaignId);
    Data.title=TCHAR_TO_UTF8(*DisplayName.ToString());
    Data.description=TCHAR_TO_UTF8(*Description.ToString());
    Data.entry=TCHAR_TO_UTF8(*StartingMission);
    for (const auto& Id:Missions) Data.missions.emplace_back(TCHAR_TO_UTF8(*Id));
    for (const auto& Link:Links)
        Data.links.push_back({TCHAR_TO_UTF8(*Link.SourceMission),TCHAR_TO_UTF8(*Link.OutcomeRule),
                              TCHAR_TO_UTF8(*Link.TargetMission)});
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

    const auto Data=Found->ToCampaign();
    rts::Model Catalog;
    if (!Catalog.configure(20,rts::prototypeTypes(),{},{},160) ||
        !Catalog.economy().configure({{1,500,2000},{2,250,1000}},{}))
        return TEXT("Invalid default campaign catalog");
    rts::MissionDefinition First;
    const auto Problem=Candidate.load(Data,[&](const std::string& Name)->std::string {
        rts::MissionDefinition Mission;
        const auto Error=ReadMission(UTF8_TO_TCHAR(Name.c_str()),Mission);
        if (!Error.IsEmpty()) return TCHAR_TO_UTF8(*Error);
        if (Mission.schema!=2 || Mission.headquartersMatch || Mission.outcomes.empty())
            return "Expected a schema 2 mission with authored outcomes and the default catalog";
        const auto Issue=rts::validateMission(Mission,Catalog,"/Engine/Maps/Entry");
        if (!Issue.empty()) return Issue;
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

FString DescribeCampaign(const rts::CampaignRuntime& Run)
{
    const auto& Data=Run.definition();
    const auto Next=Run.next();
    return FString::Printf(TEXT("Campaign id=%s state=%s entry=%s next=%s rule=%s tick=%llu winner=%d current=%s results=%d"),
        UTF8_TO_TCHAR(Data.id.c_str()),UTF8_TO_TCHAR(rts::campaignPhaseName(Run.phase())),
        UTF8_TO_TCHAR(Data.entry.c_str()),Next.empty()?TEXT("none"):UTF8_TO_TCHAR(Next.c_str()),
        Run.rule().empty()?TEXT("none"):UTF8_TO_TCHAR(Run.rule().c_str()),
        static_cast<unsigned long long>(Run.endTick()),Run.winnerId(),
        UTF8_TO_TCHAR(Run.current().c_str()),int32(Run.history().size()));
}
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
        if (Run.finish(Definition.id,Result.rule,Result.ended,Result.winner,Mission.owner(I)))
            PublishCampaign();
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
    if (!Match->bSimulationReady || !PadCanTravel() || Match->Rules ||
        FString(FCommandLine::Get()).Contains(TEXT("-RTSMission=")) ||
        FString(FCommandLine::Get()).Contains(TEXT("-RTSCampaign=")))
        return SpatialMessage(TEXT("Start campaigns from an unpinned default session"));
    rts::CampaignRuntime Candidate;
    const auto Error=ReadCampaign(Id,Candidate);
    if (!Error.IsEmpty()) return SpatialMessage(TEXT("Campaign rejected: ")+Error);
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("RTSCampaign=")+Id);
}

void ARTSCommander::RTSCampaignNext() { TravelCampaign(false); }
void ARTSCommander::RTSCampaignRetry() { TravelCampaign(true); }

void ARTSCommander::TravelCampaign(bool Retry)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match || !IsLocalController() || GetNetMode()!=NM_Standalone)
        return SpatialMessage(TEXT("Campaign progression requires standalone authority"));
    if (!Match->bCampaignWorld || !Match->bSimulationReady)
        return SpatialMessage(TEXT("No running campaign"));
    auto* Store=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>();
    if (Store->Traveling.IsSet()) return SpatialMessage(TEXT("Campaign travel pending"));
    auto Candidate=Store->Session;
    if (!(Retry ? Candidate.retry() : Candidate.advance()))
        return SpatialMessage(Retry ? TEXT("No retry available") : TEXT("No eligible next mission"));
    rts::MissionDefinition Target;
    const auto Error=ReadMission(UTF8_TO_TCHAR(Candidate.current().c_str()),Target);
    if (!Error.IsEmpty()) return SpatialMessage(TEXT("Campaign rejected: ")+Error);
    const FString Id=UTF8_TO_TCHAR(Candidate.definition().id.c_str());
    const FString Options=FString(FCommandLine::Get()).Contains(TEXT("-RTSCampaign="))
        ? FString() : TEXT("RTSCampaign=")+Id;
    Store->Traveling.Emplace(std::move(Candidate));
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,Options);
}

void ARTSCommander::RTSCampaignHistory()
{
    if (!Diagnostics()) return;
    const auto& Records=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->Session.history();
    if (Records.empty()) return SpatialMessage(TEXT("No campaign results"));
    for (const auto& Record:Records)
        SpatialMessage(FString::Printf(TEXT("Campaign result mission=%s rule=%s tick=%llu winner=%d"),
            UTF8_TO_TCHAR(Record.mission.c_str()),UTF8_TO_TCHAR(Record.rule.c_str()),
            static_cast<unsigned long long>(Record.tick),Record.winner));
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
                           const TArray<FRTSCampaignLink>& Links={})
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
    rts::CampaignRuntime TestRun;
    rts::MissionDefinition First;
    TestFalse(TEXT("Reject unknown campaign"),ReadCampaign(TEXT("MissingCampaign"),TestRun).IsEmpty());
    TestFalse(TEXT("Reject asset paths"),ReadCampaign(TEXT("../NorthernFront"),TestRun).IsEmpty());
    for (const auto* Name:{TEXT("FactoryRelief"),TEXT("ForkedPass"),TEXT("TrainingCampaign"),TEXT("BorderCommand"),TEXT("northernfront")})
        if (!TestEqual(TEXT("Resolve and validate every mission"),ReadCampaign(Name,TestRun,&First),FString())) return false;
    TestTrue(TEXT("Ordered missions"),TestRun.definition().missions==
        std::vector<std::string>{"IndustrialExpansion","HoldTheLine","OperationNorthernPass"});
    TestTrue(TEXT("Entry matches mission"),First.id=="IndustrialExpansion" && TestRun.start(First.id));
    TestTrue(TEXT("Victory exposes next ID"),TestRun.finish(First.id,"IndustryOnline",381,256,256) &&
        TestRun.next()=="HoldTheLine");
    rts::CampaignRuntime Fork;
    if (!TestEqual(TEXT("Branching campaign"),ReadCampaign(TEXT("ForkedPass"),Fork),FString())) return false;
    TestTrue(TEXT("Recovery path rejoins final mission"),Fork.start("FinalStand") &&
        Fork.finish("FinalStand","Timeout",601,-1,3) && Fork.advance() && Fork.current()=="HoldTheLine" &&
        Fork.finish("HoldTheLine","LineHeld",620,3,3) && Fork.advance() &&
        Fork.current()=="OperationNorthernPass" && Fork.history().size()==2);
    return true;
}
#endif
