#include "RTSThemeDefinition.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSVisuals.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

namespace RTSThemeExamples
{
template<class T,class Configure>
bool Save(const FString& Folder,const FString& Id,Configure Setup)
{
    const FString Path=TEXT("/Game/")+Folder+TEXT("/")+Id;
    if (FPackageName::DoesPackageExist(Path)) return true;
    auto* Package=CreatePackage(*Path);
    T* Asset=NewObject<T>(Package,*Id,RF_Public|RF_Standalone);
    Setup(*Asset);
    FAssetRegistryModule::AssetCreated(Asset);
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Asset,*File,Args);
}

bool Create()
{
    if (!Save<URTSAssetLibrary>(TEXT("AssetLibraries"),TEXT("BasicForms"),[](URTSAssetLibrary& Library)
    {
        Library.LibraryId=TEXT("BasicForms");
        for (const FString Shape:{FString(TEXT("Cube")),FString(TEXT("Cylinder"))})
        {
            auto& Row=Library.Assets.AddDefaulted_GetRef();
            Row.AssetId=Shape;
            Row.Asset=TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/Engine/BasicShapes/")+Shape+TEXT(".")+Shape));
        }
        auto& Material=Library.Assets.AddDefaulted_GetRef();
        Material.AssetId=TEXT("MarkerTint");
        Material.Kind=ERTSAssetKind::Material;
        Material.Asset=TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/Engine/EngineDebugMaterials/LevelColorationUnlitMaterial.LevelColorationUnlitMaterial")));
    })) return false;
    for (bool Cold:{false,true})
    {
        const FString Id=Cold ? TEXT("Glacier") : TEXT("Ember");
        if (!Save<URTSThemeDefinition>(TEXT("Themes"),Id,[&](URTSThemeDefinition& Theme)
        {
            Theme.ThemeId=Id;
            Theme.DisplayName=FText::FromString(Id);
            Theme.LibraryId=TEXT("BasicForms");
            Theme.Hull=Cold ? FLinearColor(.04f,.14f,.25f) : FLinearColor(.23f,.05f,.02f);
            Theme.Trim=Cold ? FLinearColor(.15f,.48f,.7f) : FLinearColor(.65f,.25f,.05f);
            Theme.LocalTeam=Cold ? FLinearColor(.1f,.95f,1.f) : FLinearColor(1.f,.72f,.08f);
            Theme.OtherTeam=Cold ? FLinearColor(1.f,.15f,.32f) : FLinearColor(.18f,.52f,1.f);
            auto& Model=Theme.Models.AddDefaulted_GetRef();
            Model.TypeKey=3;
            Model.MeshId=Cold ? TEXT("Cylinder") : TEXT("Cube");
            Model.Scale=Cold ? 1.6 : 1.4;
        })) return false;
        if (!Save<URTSGameDefinition>(TEXT("Games"),Id+TEXT("Demo"),[&](URTSGameDefinition& Game)
        {
            Game.GameId=Id+TEXT("Demo");
            Game.DisplayName=FText::FromString(Id+TEXT(" Demo"));
            Game.ThemeId=Id;
            Game.DefaultEntry=TEXT("Defense");
            auto& Entry=Game.Entries.AddDefaulted_GetRef();
            Entry.EntryId=Game.DefaultEntry;
            Entry.Target=ERTSGameTarget::Strategy;
            Entry.TargetId=TEXT("BastionWatch");
            Entry.Access=ERTSGameAccess::Either;
        })) return false;
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSThemeTest,"RTS.Foundation.Themes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSThemeTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateThemeExamples")) && !RTSThemeExamples::Create())
    {
        AddError(TEXT("Cannot save theme examples"));
        return false;
    }
    const URTSThemeDefinition* Theme=nullptr;
    const URTSAssetLibrary* Library=nullptr;
    const FString Problem=URTSThemeDefinition::Resolve(TEXT("gLaCiEr"),Theme,Library);
    if (!Problem.IsEmpty()) { AddError(Problem); return false; }
    const auto* CubeAsset=Library->FindAsset(TEXT("Cube"));
    if (!TestNotNull(TEXT("Shared cube"),CubeAsset)) return false;
    auto* Copy=DuplicateObject<URTSAssetLibrary>(Library,GetTransientPackage());
    auto& Extra=Copy->Assets.AddDefaulted_GetRef();
    Extra.AssetId=TEXT("cUbE");
    TestTrue(TEXT("Duplicate case"),Copy->ValidateLibrary().Contains(TEXT("duplicate")));
    Extra.AssetId=TEXT("Absent");
    TestTrue(TEXT("Missing required"),Copy->ValidateLibrary().Contains(TEXT("Missing required")));
    Extra.bRequired=false;
    TArray<FString> Warnings;
    TestTrue(TEXT("Optional fallback"),Copy->ValidateLibrary(&Warnings).IsEmpty() && Warnings.Num()==1);
    auto* Optional=DuplicateObject<URTSThemeDefinition>(Theme,GetTransientPackage());
    if (!TestTrue(TEXT("Example model"),!Optional->Models.IsEmpty())) return false;
    Optional->Models[0].MeshId=Extra.AssetId;
    TestTrue(TEXT("Unassigned optional model allowed"),Optional->ValidateTheme(Copy).IsEmpty());
    Extra.Asset=CubeAsset->Asset;
    Extra.Kind=ERTSAssetKind::Sound;
    TestTrue(TEXT("Wrong class"),Copy->ValidateLibrary().Contains(TEXT("Wrong asset")));
    Extra.Asset=TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/Game/Themes/Ember/Private.Private")));
    TestTrue(TEXT("Shared cannot import private"),Copy->ValidateLibrary().Contains(TEXT("Foreign")));
    Copy->OwnerThemeId=TEXT("Ember");
    TestTrue(TEXT("Private scope"),Theme->ValidateTheme(Copy).Contains(TEXT("Private library")));
    auto* Bad=DuplicateObject<URTSThemeDefinition>(Theme,GetTransientPackage());
    if (!TestTrue(TEXT("Example model"),!Bad->Models.IsEmpty())) return false;
    Bad->Models[0].MeshId=TEXT("MarkerTint");
    TestTrue(TEXT("Only mesh slots"),Bad->ValidateTheme(Library).Contains(TEXT("Unknown mesh")));
    Bad->Models.Reset();
    Bad->LocalTeam=Bad->OtherTeam;
    TestFalse(TEXT("Indistinguishable teams"),Bad->ValidateTheme(Library).IsEmpty());
    FString Options;
    TestTrue(TEXT("Demo launches"),URTSGameDefinition::ResolveLaunch(TEXT("?RTSGame=EmberDemo"),TEXT(""),false,Options).IsEmpty());
    TestTrue(TEXT("Same strategy"),Options.EndsWith(TEXT("?RTSPractice?RTSStrategy=BastionWatch")));
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!TestNotNull(TEXT("World"),World)) return false;
    auto* System=World->GetSubsystem<URTSPresentationSubsystem>();
    auto* View=World->SpawnActor<ARTSVisuals>();
    if (TestNotNull(TEXT("Local presentation"),System) && TestNotNull(TEXT("Presenter"),View))
    {
        rts::Entity Unit{1,3,0,0};
        View->Sync(1,&Unit,1);
        const int32 Parts=View->InstanceCount();
        auto* Missing=DuplicateObject<URTSAssetLibrary>(Library,GetTransientPackage());
        auto& Empty=Missing->Assets.AddDefaulted_GetRef();
        Empty.AssetId=TEXT("Absent");
        Empty.bRequired=false;
        System->ApplyProfile({},Optional,Missing);
        TestEqual(TEXT("Unavailable optional mesh keeps native parts"),View->InstanceCount(),Parts);
        System->ApplyGame(TEXT("GlacierDemo"));
        TestEqual(TEXT("Theme substituted on existing ID"),View->InstanceCount(),3);
        TestTrue(TEXT("Palette"),System->Ink(2).Equals(Theme->LocalTeam));
        TArray<UInstancedStaticMeshComponent*> Batches;
        View->GetComponents(Batches);
        bool TintedAndGrounded=false;
        for (auto* Batch:Batches)
        {
            if (Batch->GetInstanceCount()!=1 || Batch->GetStaticMesh()->GetName()!=TEXT("Cylinder")) continue;
            FTransform Pose;
            Batch->GetInstanceTransform(0,Pose,true);
            const double Ground=Pose.GetLocation().Z+Pose.GetScale3D().Z*Batch->GetStaticMesh()->GetBoundingBox().Min.Z;
            TintedAndGrounded=FMath::IsNearlyZero(Ground,.01) && Cast<UMaterialInstanceDynamic>(Batch->GetMaterial(0))!=nullptr;
        }
        TestTrue(TEXT("Unlit team material and ground contact"),TintedAndGrounded);
        TestNotNull(TEXT("Available typed asset"),System->RequestAsset(TEXT("markertint"),ERTSAssetKind::Material));
        TestNull(TEXT("Kind mismatch"),System->RequestAsset(TEXT("Cube"),ERTSAssetKind::Sound));
        FRTSPresentationProfile Profile;
        auto& Style=Profile.Overrides.AddDefaulted_GetRef();
        Style.TypeKey=3;
        Style.Scale=2.;
        System->ApplyProfile(Profile,Theme,Library);
        const auto* Resolved=System->FindStyle(3);
        TestTrue(TEXT("Scale inherits theme mesh"),Resolved && Resolved->Scale==2. &&
            Resolved->Mesh.ToSoftObjectPath().GetAssetName()==TEXT("Cylinder"));
        Style.Mesh=TSoftObjectPtr<UStaticMesh>(CubeAsset->Asset.ToSoftObjectPath());
        System->ApplyProfile(Profile,Theme,Library);
        Resolved=System->FindStyle(3);
        TestTrue(TEXT("Direct mesh keeps own materials and pivot"),Resolved && !Resolved->bTeamTint && !Resolved->bAlignToGround);
        System->ApplyGame(TEXT("EmberDemo"));
        TestFalse(TEXT("Switch palette"),System->Ink(2).Equals(Theme->LocalTeam));
        Resolved=System->FindStyle(3);
        TestTrue(TEXT("Switch mesh"),Resolved && Resolved->Mesh.ToSoftObjectPath().GetAssetName()==TEXT("Cube"));
        System->ApplyGame(TEXT("IronFront"));
        TestEqual(TEXT("Legacy parts restored"),View->InstanceCount(),Parts);
        TestNull(TEXT("Previous library cleared"),System->RequestAsset(TEXT("Cube"),ERTSAssetKind::Mesh));
    }
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
