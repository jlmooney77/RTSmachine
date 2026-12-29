#include "RTSWorldDefinition.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSEntityCatalog.h"
#include "RTSExampleAsset.h"
#include "RTSGameDefinition.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace RTSWorldExamples
{
bool CreateLevel()
{
    const FString Path=TEXT("/Game/Levels/RelayDeck");
    if (FPackageName::DoesPackageExist(Path)) return true;
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube) return false;
    auto* Package=CreatePackage(*Path);
    auto* Level=UWorld::CreateWorld(EWorldType::Editor,false,TEXT("RelayDeck"),Package);
    if (!Level) return false;
    Level->SetFlags(RF_Public|RF_Standalone);
    auto Block=[&](FVector Point,FVector Size)
    {
        auto* Actor=Level->SpawnActor<AStaticMeshActor>(Point,FRotator::ZeroRotator);
        if (!Actor) return false;
        auto* Mesh=Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetWorldScale3D(Size/100.);
        return true;
    };
    // Recessed seams make the boundary and scale visible with the debug grid off.
    bool Ready=Block({0,0,-115},{10000,10000,100});
    for (int X=-2;X<=2;++X)
        for (int Y=-2;Y<=2;++Y)
            Ready&=Block({X*2000.,Y*2000.,-35},{1980,1980,60});
    auto* Exposure=Level->SpawnActor<APostProcessVolume>();
    if (!Exposure) Ready=false;
    else
    {
        Exposure->bUnbound=true;
        auto& Settings=Exposure->Settings;
        Settings.bOverride_AutoExposureMethod=true;
        Settings.AutoExposureMethod=AEM_Manual;
        Settings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
        Settings.AutoExposureApplyPhysicalCameraExposure=false;
        Settings.bOverride_AutoExposureBias=true;
        Settings.AutoExposureBias=0.f;
        Settings.bOverride_BloomIntensity=true;
        Settings.BloomIntensity=0.f;
    }
    for (int Side:{-1,1})
    {
        Ready&=Block({Side*5050.,0,60},{100,10100,150});
        Ready&=Block({0,Side*5050.,60},{10100,100,150});
        for (int Corner:{-1,1})
            Ready&=Block({Side*5050.,Corner*5050.,200},{180,180,440});
    }
    auto* Sun=Level->SpawnActor<ADirectionalLight>(FVector(0.,0.,1500.),FRotator(-48.,-32.,0.));
    if (Sun)
    {
        Sun->GetComponent()->SetMobility(EComponentMobility::Movable);
        Sun->GetComponent()->SetLightColor(FLinearColor(.20f,.32f,.47f));
        Sun->GetComponent()->SetIntensity(6.f);
    }
    FAssetRegistryModule::AssetCreated(Level);
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetMapPackageExtension());
    const bool Saved=Ready && Sun && UPackage::SavePackage(Package,Level,*File,Args);
    Level->DestroyWorld(false);
    return Saved;
}

bool Create()
{
    if (!CreateLevel()) return false;
    using RTSExamples::Save;
    if (!Save<URTSWorldDefinition>(TEXT("Worlds"),TEXT("RelayWorld"),[](URTSWorldDefinition& Asset)
    {
        Asset.WorldId=TEXT("RelayWorld");
        Asset.Level=TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Levels/RelayDeck.RelayDeck")));
    })) return false;
    auto* Environment=LoadObject<URTSWorldDefinition>(nullptr,TEXT("/Game/Worlds/RelayWorld.RelayWorld"));
    if (!Environment) return false;
    for (bool Across:{true,false})
    {
        const FString Name=Across ? TEXT("CrossDeck") : TEXT("LongDeck");
        if (!Save<URTSMapDefinition>(TEXT("MapDefinitions"),Name,[&](URTSMapDefinition& Map)
        {
            Map.MapId=Name;
            Map.Environment=Environment;
            for (int Side:{-1,1})
            {
                auto& Row=Map.Starts.AddDefaulted_GetRef();
                Row.StartId=Across ? (Side<0 ? TEXT("West") : TEXT("East")) : (Side<0 ? TEXT("South") : TEXT("North"));
                Row.Position=Across ? FVector(0,Side*1500.,0) : FVector(Side*2500.,0,0);
                Row.Camera=Row.Position*.9;
            }
        })) return false;
    }
    return Save<URTSGameDefinition>(TEXT("Games"),TEXT("AtlasLab"),[](URTSGameDefinition& Game)
    {
        Game.GameId=TEXT("AtlasLab");
        Game.DisplayName=FText::FromString(TEXT("Atlas Lab"));
        Game.ThemeId=TEXT("Glacier");
        Game.DefaultEntry=TEXT("CrossDeck");
        for (const TCHAR* Id:{TEXT("CrossDeck"),TEXT("LongDeck")})
        {
            auto& Row=Game.Entries.AddDefaulted_GetRef();
            Row.EntryId=Id;
            Row.MapId=Id;
            Row.TargetId=TEXT("Workshop");
            Row.Target=ERTSGameTarget::Catalog;
            Row.Access=ERTSGameAccess::Either;
        }
    });
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSWorldTest,"RTS.Foundation.Worlds",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSWorldTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateWorldExamples")) && !RTSWorldExamples::Create())
    {
        AddError(TEXT("Could not generate world fixtures"));
        return false;
    }
    const URTSMapDefinition* Map=nullptr;
    FString Effective;
    auto Resolve=[&](const TCHAR* Options,bool Host=false)
    {
        return URTSGameDefinition::ResolveLaunch(Options,TEXT(""),Host,Effective,&Map).IsEmpty();
    };
    TestTrue(TEXT("Default layout"),Resolve(TEXT("?RTSGame=AtlasLab")) && Map && Map->MapId==TEXT("CrossDeck"));
    TestTrue(TEXT("No stale layout"),Resolve(TEXT("?RTSGame=FoundryLab")) && !Map);
    TestFalse(TEXT("Reject conflicting map"),Resolve(TEXT("?RTSGame=AtlasLab?RTSMap=LongDeck")));
    if (!TestTrue(TEXT("Host alternate layout"),Resolve(TEXT("?RTSGame=AtlasLab?RTSEntry=longdeck"),true)
        && Map && Map->MapId==TEXT("LongDeck") && Map->Starts.Num()==2)) return false;
    auto* Draft=DuplicateObject<URTSMapDefinition>(Map,GetTransientPackage());
    Draft->Environment=DuplicateObject<URTSWorldDefinition>(Map->Environment.Get(),GetTransientPackage());
    auto& World=*Draft->Environment;
    const auto Level=World.Level;
    World.Level.Reset();
    TestFalse(TEXT("Missing world"),Draft->ValidateMap().IsEmpty());
    World.Level=Level;
    const auto Lower=World.Lower;
    World.Lower=World.Upper;
    TestFalse(TEXT("Empty bounds"),World.ValidateWorld().IsEmpty());
    World.Lower=Lower;
    auto& Row=Draft->Starts[1];
    const auto Saved=Row;
    Row.StartId=Draft->Starts[0].StartId.ToLower();
    TestFalse(TEXT("Duplicate names"),Draft->ValidateMap().IsEmpty());
    Row=Saved;
    Row.Camera.Z=World.Upper.Z+10;
    TestFalse(TEXT("Camera outside bounds"),Draft->ValidateMap().IsEmpty());
    Row=Saved;
    Row.Position=Draft->Starts[0].Position;
    TestFalse(TEXT("Duplicate positions"),Draft->ValidateMap().IsEmpty());
    const URTSEntityCatalog* Catalog=nullptr;
    if (!TestTrue(TEXT("Catalog"),URTSEntityCatalog::Resolve(TEXT("Workshop"),Catalog).IsEmpty() && Catalog)) return false;
    Row.Position.X+=100.;
    TestFalse(TEXT("Overlapping footprints"),Draft->ValidateMap(Catalog).IsEmpty());
    Row=Saved;
    TestTrue(TEXT("Valid pair"),Draft->ValidateMap(Catalog).IsEmpty());
    auto* Rules=DuplicateObject<URTSEntityCatalog>(Catalog,GetTransientPackage());
    Rules->MatchPlayers=3;
    TestFalse(TEXT("Not enough seats"),Draft->ValidateMap(Rules).IsEmpty());
    Rules->MatchPlayers=0;
    auto& Barrier=Rules->BlockedAreas.AddDefaulted_GetRef();
    Barrier.Lower=FVector2D(2450,-100);
    Barrier.Upper=FVector2D(2550,100);
    TestFalse(TEXT("Blocked start"),Draft->ValidateMap(Rules).IsEmpty());
    return !HasAnyErrors();
}
#endif
