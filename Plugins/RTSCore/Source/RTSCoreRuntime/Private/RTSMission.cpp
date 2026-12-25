#include "RTSMissionDefinition.h"
#include "RTSMatch.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/World.h"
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
    for (const auto& Slot:PlayerSlots)
        Result.slots.push_back({TCHAR_TO_UTF8(*Slot.SlotId),TCHAR_TO_UTF8(*Slot.StarterId),
            Slot.TypeKey,{Slot.Position.X,Slot.Position.Y,Slot.Position.Z}});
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
}

FString ARTSMatch::MissionMap() const
{
    const FString Package=GetWorld()->GetOutermost()->GetName();
    return FPackageName::GetLongPackagePath(Package)+TEXT("/")+UGameplayStatics::GetCurrentLevelName(this,true);
}

bool ARTSMatch::ConfigureMission(const FString& Options,FString& ErrorMessage)
{
    const TCHAR* Args=FCommandLine::Get();
    FString Id;
    int32 Requests=0;
    bool MatchOverride=false;
    const TCHAR* Cursor=Args;
    FString Token;
    while (FParse::Token(Cursor,Token,false))
    {
        if (Token.StartsWith(TEXT("-RTSMatchPlayers=")) || Token.StartsWith(TEXT("-RTSObjective="))) MatchOverride=true;
        if (Token.Equals(TEXT("-RTSMission"),ESearchCase::IgnoreCase) || Token.StartsWith(TEXT("-RTSMission=")))
        {
            ++Requests;
            Id=Token.Mid(12);
        }
    }
    const bool FromMap=UGameplayStatics::HasOption(Options,TEXT("RTSMission"));
    if (!FromMap && !Requests) return true;
    TArray<FString> Parts;
    Options.ParseIntoArray(Parts,TEXT("?"),true);
    for (const auto& Part:Parts)
        if (Part.StartsWith(TEXT("RTSMission=")) || Part.Equals(TEXT("RTSMission"),ESearchCase::IgnoreCase)) ++Requests;
    if (Requests>1) ErrorMessage=TEXT("Specify the mission once");
    if (FromMap) Id=UGameplayStatics::ParseOption(Options,TEXT("RTSMission"));
    if (bReference || FParse::Param(Args,TEXT("RTSWorkers")) || FParse::Param(Args,TEXT("RTSDepots")) ||
        MatchOverride ||
        (Rules && Rules->MatchPlayers))
        ErrorMessage=TEXT("Mission conflicts with another startup mode");
    rts::MissionDefinition Input;
    if (ErrorMessage.IsEmpty()) ErrorMessage=ReadMission(Id,Input);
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
    UE_LOG(LogTemp,Display,TEXT("RTS mission initialized id=%s version=%d map=%s slots=%d"),
        *Id,Input.schema,*MissionMap(),static_cast<int32>(Input.slots.size()));
    return true;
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
#endif
