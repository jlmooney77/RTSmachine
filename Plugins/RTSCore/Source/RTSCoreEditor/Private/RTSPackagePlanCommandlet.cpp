#include "RTSPackagePlanCommandlet.h"
#include "RTSGameManifest.h"
#include "RTSGameDefinition.h"
#include "RTSMissionDefinition.h"
#include "RTSCampaignDefinition.h"
#include "RTSEntityCatalog.h"
#include "RTSWorldDefinition.h"
#include "RTSThemeDefinition.h"
#include "RTSFactionDefinition.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/AutomationTest.h"

namespace
{
// Unreal tracks package references. Logical IDs need explicit edges too.
struct FPackageClosure
{
    IAssetRegistry& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    TSet<FName> Seen;
    TArray<FName> Queue;
    FString Error;

    void Add(FName Name)
    {
        if (!Name.ToString().StartsWith(TEXT("/Game/")) || Seen.Contains(Name)) return;
        Seen.Add(Name);
        Queue.Add(Name);
    }

    template<class T>
    void Require(const TCHAR* Folder,FString T::*Key,const FString& Id)
    {
        if (Id.IsEmpty() || !Error.IsEmpty()) return;
        TArray<FAssetData> Rows;
        Registry.GetAssetsByPath(FName(Folder),Rows,true);
        FName Found;
        for (const auto& Row:Rows)
        {
            if (Row.AssetClassPath!=T::StaticClass()->GetClassPathName()) continue;
            const T* Asset=Cast<T>(Row.GetAsset());
            if (!Asset || !(Asset->*Key).Equals(Id,ESearchCase::IgnoreCase)) continue;
            if (!Found.IsNone()) { Error=TEXT("Duplicate dependency ")+Id; return; }
            Found=Row.PackageName;
        }
        if (Found.IsNone()) Error=FString(TEXT("Missing dependency "))+Folder+TEXT("/")+Id;
        else Add(Found);
    }

    void Logical(const UObject* Asset)
    {
        if (const auto* Root=Cast<URTSGameManifest>(Asset))
        {
            for (const auto& Dep:Root->Dependencies) Require(TEXT("/Game/Manifests"),&URTSGameManifest::ManifestId,Dep.ManifestId);
            for (const auto& Id:Root->GameIds) Require(TEXT("/Game/Games"),&URTSGameDefinition::GameId,Id);
        }
        if (const auto* Game=Cast<URTSGameDefinition>(Asset))
        {
            Require(TEXT("/Game/Themes"),&URTSThemeDefinition::ThemeId,Game->ThemeId);
            for (const auto& Entry:Game->Entries)
            {
                switch (Entry.Target)
                {
                case ERTSGameTarget::Mission: Require(TEXT("/Game/Missions"),&URTSMissionDefinition::MissionId,Entry.TargetId); break;
                case ERTSGameTarget::Campaign: Require(TEXT("/Game/Campaigns"),&URTSCampaignDefinition::CampaignId,Entry.TargetId); break;
                case ERTSGameTarget::Strategy: Require(TEXT("/Game/Strategies"),&URTSStrategyDefinition::StrategyId,Entry.TargetId); break;
                case ERTSGameTarget::Catalog: Require(TEXT("/Game/EntityCatalogs"),&URTSEntityCatalog::CatalogId,Entry.TargetId); break;
                }
                Require(TEXT("/Game/MapDefinitions"),&URTSMapDefinition::MapId,Entry.MapId);
                Require(TEXT("/Game/EntityCatalogs"),&URTSEntityCatalog::CatalogId,Entry.ScenarioCatalog);
                Require(TEXT("/Game/AI"),&URTSAIProfileDefinition::ProfileId,Entry.ScenarioAI);
            }
        }
        if (const auto* Theme=Cast<URTSThemeDefinition>(Asset))
            Require(TEXT("/Game/AssetLibraries"),&URTSAssetLibrary::LibraryId,Theme->LibraryId);
        if (const auto* Campaign=Cast<URTSCampaignDefinition>(Asset))
        {
            for (const auto& Id:Campaign->Missions) Require(TEXT("/Game/Missions"),&URTSMissionDefinition::MissionId,Id);
            for (const auto& Camera:Campaign->OpeningCameras)
            {
                const FString Path=TEXT("/Game/Cinematics/")+Camera.LevelSequenceId;
                if (!Camera.LevelSequenceId.IsEmpty() && FPackageName::DoesPackageExist(Path)) Add(FName(*Path));
            }
        }
        if (const auto* Strategy=Cast<URTSStrategyDefinition>(Asset))
        {
            Require(TEXT("/Game/Factions"),&URTSFactionDefinition::FactionId,Strategy->WestFaction);
            Require(TEXT("/Game/Factions"),&URTSFactionDefinition::FactionId,Strategy->EastFaction);
            Require(TEXT("/Game/GameModes"),&URTSGameModeDefinition::ModeId,Strategy->GameModeId);
            Require(TEXT("/Game/AI"),&URTSAIProfileDefinition::ProfileId,Strategy->EastAIProfile);
        }
        if (const auto* Side=Cast<URTSFactionDefinition>(Asset))
        {
            for (const auto& Id:Side->Technologies) Require(TEXT("/Game/Technologies"),&URTSTechnologyDefinition::TechnologyId,Id);
            for (const auto& Id:Side->Abilities) Require(TEXT("/Game/Abilities"),&URTSAbilityDefinition::AbilityId,Id);
        }
        if (const auto* Tech=Cast<URTSTechnologyDefinition>(Asset))
        {
            for (const auto& Id:Tech->Prerequisites) Require(TEXT("/Game/Technologies"),&URTSTechnologyDefinition::TechnologyId,Id);
            for (const auto& Id:Tech->Upgrades) Require(TEXT("/Game/Upgrades"),&URTSUpgradeDefinition::UpgradeId,Id);
        }
        if (const auto* Ability=Cast<URTSAbilityDefinition>(Asset))
            Require(TEXT("/Game/StatusEffects"),&URTSStatusEffectDefinition::StatusId,Ability->StatusId);
    }

    FString Resolve(const FString& Root,TArray<FString>& Lines)
    {
        Registry.ScanPathsSynchronous({TEXT("/Game")});
        const FString Fingerprint=URTSGameManifest::RequiredRegistry(Root);
        if (Fingerprint.IsEmpty()) return TEXT("Invalid package root ")+Root;
        Require(TEXT("/Game/Manifests"),&URTSGameManifest::ManifestId,Root);
        for (int32 Index=0;Index<Queue.Num() && Error.IsEmpty();++Index)
        {
            const FName Name=Queue[Index];
            TArray<FAssetData> Rows;
            Registry.GetAssetsByPackageName(Name,Rows);
            if (Rows.IsEmpty() || Name.ToString().StartsWith(TEXT("/Game/Editor/")))
                return TEXT("Missing or editor-only package ")+Name.ToString();
            for (const auto& Row:Rows)
                if (Row.AssetClassPath.GetPackageName()==FName(TEXT("/Script/RTSCoreRuntime")))
                    Logical(Row.GetAsset());
            TArray<FName> Refs;
            Registry.GetDependencies(Name,Refs);
            for (FName Ref:Refs) Add(Ref);
        }
        if (!Error.IsEmpty()) return Error;
        Queue.Sort(FNameLexicalLess());
        Lines.Add(Fingerprint);
        for (FName Name:Queue) Lines.Add(Name.ToString());
        return {};
    }
};
}

URTSPackagePlanCommandlet::URTSPackagePlanCommandlet()
{
    IsClient=false;
    IsServer=false;
    IsEditor=true;
    LogToConsole=true;
}

int32 URTSPackagePlanCommandlet::Main(const FString& Params)
{
    FString Root;
    if (!FParse::Value(*Params,TEXT("Root="),Root)) return 2;
    TArray<FString> Lines;
    const FString Error=FPackageClosure().Resolve(Root,Lines);
    if (!Error.IsEmpty()) { UE_LOG(LogTemp,Error,TEXT("%s"),*Error); return 1; }
    return FFileHelper::SaveStringArrayToFile(Lines,*(FPaths::ProjectSavedDir()/TEXT("PackagePlan.txt")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ? 0 : 2;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSPackageClosureTest,"RTS.Foundation.IndependentPackages",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSPackageClosureTest::RunTest(const FString&)
{
    TArray<FString> Desk,Market,Again,Imports;
    TestEqual(TEXT("Desk"),FPackageClosure().Resolve(TEXT("ExtensionKit"),Desk),FString());
    TestEqual(TEXT("Markets"),FPackageClosure().Resolve(TEXT("ExchangeKit"),Market),FString());
    TestEqual(TEXT("Deterministic"),FPackageClosure().Resolve(TEXT("ExtensionKit"),Again),FString());
    TestTrue(TEXT("Stable closure"),Desk==Again);
    TestTrue(TEXT("Independent roots"),Desk.Contains(TEXT("/Game/EntityCatalogs/ExchangeDesk")) &&
        Market.Contains(TEXT("/Game/EntityCatalogs/Market6")) && !Desk.Contains(TEXT("/Game/EntityCatalogs/Market6")) &&
        !Market.Contains(TEXT("/Game/Games/ExtensionLab")));
    TestTrue(TEXT("Entity references"),Desk.ContainsByPredicate([](const FString& P){return P.StartsWith(TEXT("/Game/Entities/"));}));
    TestEqual(TEXT("Imports"),FPackageClosure().Resolve(TEXT("AllianceKit"),Imports),FString());
    TestTrue(TEXT("Transitive games"),Imports.Contains(TEXT("/Game/Manifests/NorthPack")) && Imports.Contains(TEXT("/Game/Manifests/SouthPack")));
    TestFalse(TEXT("Missing root"),FPackageClosure().Resolve(TEXT("MissingPackage913"),Imports).IsEmpty());
    return true;
}
#endif
