#include "RTSGameDefinition.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameManifest.h"
#include "RTSEntityCatalog.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

namespace ThoseInfernalFey
{
// Opt-in bootstrap for a clean checkout without the starter assets. Never overwrite edits.
template<class T, class Initialize>
T* Asset(const TCHAR* Folder, const TCHAR* Id, Initialize Setup)
{
    const FString Path = FString::Printf(TEXT("/Game/%s/ThoseInfernalFey/%s"), Folder, Id);
    if (FPackageName::DoesPackageExist(Path))
        return LoadObject<T>(nullptr, *(Path + TEXT(".") + Id));
    UPackage* Package = CreatePackage(*Path);
    T* Object = NewObject<T>(Package, Id, RF_Public | RF_Standalone);
    Setup(*Object);
    FAssetRegistryModule::AssetCreated(Object);
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    const FString Filename = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package, Object, *Filename, Args) ? Object : nullptr;
}

bool Create()
{
    auto* Worker = Asset<URTSCatalogEntity>(TEXT("Entities"), TEXT("TIFTrustee"), [](auto& Unit)
    {
        Unit.EntityId = TEXT("Trustee");
        Unit.DisplayName = FText::FromString(TEXT("Trustee"));
        Unit.Key = 1001;
        Unit.LifetimeTicks = 0;
        Unit.SpeedCmPerSecond = 520.;
        Unit.VisualMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
    });
    if (!Worker) return false;
    if (!Asset<URTSEntityCatalog>(TEXT("EntityCatalogs"), TEXT("TIFOpening"), [Worker](auto& Catalog)
    {
        Catalog.CatalogId = TEXT("TIFOpening");
        Catalog.Types.Add(Worker);
        auto& Move = Catalog.Orders.AddDefaulted_GetRef();
        Move.OrderId = TEXT("Travel");
        Move.Verb = TEXT("Move");
        auto& Stop = Catalog.Orders.AddDefaulted_GetRef();
        Stop.OrderId = TEXT("Halt");
        Stop.Verb = TEXT("Stop");
    })) return false;
    if (!Asset<URTSGameDefinition>(TEXT("Games"), TEXT("ThoseInfernalFey"), [](auto& Game)
    {
        Game.GameId = TEXT("ThoseInfernalFey");
        Game.DisplayName = FText::FromString(TEXT("Those Infernal Fey"));
        Game.DefaultEntry = TEXT("ProvingGround");
        auto& Entry = Game.Entries.AddDefaulted_GetRef();
        Entry.EntryId = Game.DefaultEntry;
        Entry.Target = ERTSGameTarget::Catalog;
        Entry.TargetId = TEXT("TIFOpening");
        Entry.Access = ERTSGameAccess::Standalone;
    })) return false;
    return Asset<URTSGameManifest>(TEXT("Manifests"), TEXT("TIFCore"), [](auto& Root)
    {
        Root.ManifestId = TEXT("TIFCore");
        Root.Title = FText::FromString(TEXT("Those Infernal Fey"));
        Root.DefaultGame = TEXT("ThoseInfernalFey");
        Root.GameIds.Add(Root.DefaultGame);
        Root.bEnableCombat = Root.bEnableAbilities = Root.bEnableAI = false;
    }) != nullptr;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThoseInfernalFeyLaunch, "RTS.Game.ThoseInfernalFey.Launch",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FThoseInfernalFeyLaunch::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(), TEXT("TIFCreateAssets")) && !ThoseInfernalFey::Create())
        return false;
    const FString Root = TEXT("?RTSManifest=TIFCore");
    FString Options;
    FRTSGameEntry Entry;
    const FString Problem = URTSGameDefinition::ResolveLaunch(Root, TEXT(""), false, Options, nullptr, &Entry);
    if (!TestTrue(*FString::Printf(TEXT("Standalone launch: %s"), *Problem), Problem.IsEmpty())) return false;
    TestEqual(TEXT("Default entry"), Entry.EntryId, FString(TEXT("ProvingGround")));
    TestEqual(TEXT("Catalog"), Entry.TargetId, FString(TEXT("TIFOpening")));
    const FString Registry = URTSGameManifest::RequiredRegistry(TEXT("TIFCore"));
    TestEqual(TEXT("Registry"), Registry.Len(), 32);
    TestFalse(TEXT("Omit standalone game from multiplayer offers"),
        URTSGameManifest::Compatible(Registry, URTSGameManifest::Advertise(TEXT(""))));
    TestTrue(TEXT("Standalone only"), !URTSGameDefinition::ResolveLaunch(Root, TEXT(""), true, Options).IsEmpty());
    TestTrue(TEXT("Foreign game"), !URTSGameDefinition::ResolveLaunch(
        Root + TEXT("?RTSGame=Courier"), TEXT(""), false, Options).IsEmpty());
    TestTrue(TEXT("Foreign entry"), !URTSGameDefinition::ResolveLaunch(
        Root + TEXT("?RTSEntry=Route"), TEXT(""), false, Options).IsEmpty());
    const URTSEntityCatalog* Catalog = nullptr;
    if (!URTSEntityCatalog::Resolve(Entry.TargetId, Catalog).IsEmpty() || !Catalog) return false;
    const auto* Trustee = Catalog->Types.Num() == 1 ? Cast<URTSCatalogEntity>(Catalog->Types[0]) : nullptr;
    TestTrue(TEXT("Trustee only"), Trustee && Trustee->Key == 1001 && Trustee->EntityId == TEXT("Trustee"));
    TestTrue(TEXT("Local commands"), Catalog->FindOrder(TEXT("Travel")) &&
        Catalog->FindOrder(TEXT("Halt")) && !Catalog->FindOrder(TEXT("Go")));
    return true;
}
#endif
