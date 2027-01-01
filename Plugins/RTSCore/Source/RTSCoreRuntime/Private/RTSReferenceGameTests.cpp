#include "RTSGameDefinition.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSExampleAsset.h"
#include "RTSGameManifest.h"
#include "RTSEntityCatalog.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"

namespace RTSReferenceGames
{
struct FExample
{
    FString Root,Game,Entry,Catalog;
    bool Combat;
};
const FExample Examples[]={
    {TEXT("CourierKit"),TEXT("Courier"),TEXT("Route"),TEXT("SoloRoute"),false},
    {TEXT("InterceptKit"),TEXT("Intercept"),TEXT("Crossfire"),TEXT("CrystalFleet"),true},
    {TEXT("MillKit"),TEXT("RollingMill"),TEXT("Shift"),TEXT("AssemblyShift"),false}
};

void Bind(URTSEntityCatalog& Catalog,const TCHAR* Id,const TCHAR* Verb)
{
    auto& Row=Catalog.Orders.AddDefaulted_GetRef();
    Row.OrderId=Id;
    Row.Verb=Verb;
}

bool Create()
{
    using RTSExamples::Save;
    auto* Wheels=LoadObject<URTSCapabilityDefinition>(nullptr,TEXT("/Game/Capabilities/Treads.Treads"));
    auto* Line=LoadObject<URTSCapabilityDefinition>(nullptr,TEXT("/Game/Capabilities/AssemblyLine.AssemblyLine"));
    if (!Wheels || !Line) return false;
    if (!Save<URTSCatalogEntity>(TEXT("Entities"),TEXT("Cart"),[&](auto& Type){
        Type.EntityId=TEXT("Cart");
        Type.DisplayName=FText::FromString(TEXT("Courier cart"));
        Type.Key=801;
        Type.LifetimeTicks=0;
        Type.Capabilities.Add(Wheels);
        Type.VisualMesh=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cone.Cone")));
    })) return false;
    auto* Cart=LoadObject<URTSCatalogEntity>(nullptr,TEXT("/Game/Entities/Cart.Cart"));
    if (!Cart) return false;
    if (!Save<URTSCatalogEntity>(TEXT("Entities"),TEXT("Press"),[&](auto& Type){
        Type.EntityId=TEXT("Press");
        Type.DisplayName=FText::FromString(TEXT("Rolling press"));
        Type.Key=802;
        Type.LifetimeTicks=0;
        Type.Product=Cart;
        Type.Capabilities.Add(Line);
        Type.VisualScale=2.;
        Type.VisualMesh=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
    })) return false;
    auto* Press=LoadObject<URTSCatalogEntity>(nullptr,TEXT("/Game/Entities/Press.Press"));
    if (!Press) return false;
    if (!Save<URTSEntityCatalog>(TEXT("EntityCatalogs"),TEXT("SoloRoute"),[&](auto& Catalog){
        Catalog.CatalogId=TEXT("SoloRoute");
        Catalog.Types.Add(Cart);
        Bind(Catalog,TEXT("Go"),TEXT("Move"));
        Bind(Catalog,TEXT("Next"),TEXT("AppendMove"));
        Bind(Catalog,TEXT("Halt"),TEXT("Stop"));
    })) return false;
    if (!Save<URTSEntityCatalog>(TEXT("EntityCatalogs"),TEXT("AssemblyShift"),[&](auto& Catalog){
        Catalog.CatalogId=TEXT("AssemblyShift");
        Catalog.Types={Press,Cart};
        Bind(Catalog,TEXT("Roll"),TEXT("Produce"));
        Bind(Catalog,TEXT("Dispatch"),TEXT("Move"));
        for (int32 Key:{31,32})
        {
            auto& Stock=Catalog.Resources.AddDefaulted_GetRef();
            Stock.Key=Key;
            Stock.Label=FName(Key==31 ? TEXT("Scrap") : TEXT("Plate"));
            Stock.Initial=Key==31 ? 100 : 0;
            Stock.Limit=100;
        }
        auto& Price=Catalog.PriceOverrides.AddDefaulted_GetRef();
        Price.TypeKey=Cart->Key;
        auto& Cost=Price.Costs.AddDefaulted_GetRef();
        Cost.ResourceKey=32;
        Cost.Amount=20;
        auto& Spec=Catalog.Extensions.AddDefaulted_GetRef();
        Spec.Provider=TEXT("Exchange");
        Spec.CommandId=71;
        Spec.bRequired=true;
        Spec.Parameters={{TEXT("Input"),31},{TEXT("Output"),32},{TEXT("Units"),25},{TEXT("Yield"),10},{TEXT("Batches"),1}};
    })) return false;
    auto* Planner=LoadObject<URTSGameDefinition>(nullptr,TEXT("/Game/Games/PlannerLab.PlannerLab"));
    if (!Planner) return false;
    const auto* Patrol=Planner->Entries.FindByPredicate([](const auto& E){return E.EntryId==TEXT("Patrol");});
    if (!Patrol) return false;
    for (const auto& Row:Examples)
    {
        if (!Save<URTSGameDefinition>(TEXT("Games"),Row.Game,[&](auto& Game){
            Game.GameId=Row.Game;
            Game.DisplayName=FText::FromString(FName::NameToDisplayString(Row.Game,false));
            Game.DefaultEntry=Row.Entry;
            auto& Entry=Game.Entries.AddDefaulted_GetRef();
            if (Row.Combat)
            {
                Entry=*Patrol;
                Entry.VisionCm=1600;
            }
            else
            {
                Entry.Target=ERTSGameTarget::Catalog;
                Entry.TargetId=Row.Catalog;
            }
            Entry.EntryId=Row.Entry;
        })) return false;
        if (!Save<URTSGameManifest>(TEXT("Manifests"),Row.Root,[&](auto& Root){
            Root.ManifestId=Row.Root;
            Root.Title=FText::FromString(Row.Game);
            Root.DefaultGame=Row.Game;
            Root.GameIds.Add(Row.Game);
            Root.bEnableCombat=Root.bEnableAI=Row.Combat;
            Root.bEnableAbilities=false;
        })) return false;
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSReferenceGamesTest,"RTS.Foundation.ReferenceGames",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSReferenceGamesTest::RunTest(const FString&)
{
    using namespace RTSReferenceGames;
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateReferenceGames")) && !Create()) return false;
    TSet<FString> Registries;
    for (const auto& Row:Examples)
    {
        rts::SystemPolicy Policy;
        const FString Id=URTSGameManifest::RequiredRegistry(Row.Root,&Policy);
        TestEqual(*Row.Root,Id.Len(),32);
        Registries.Add(Id);
        TestEqual(TEXT("Systems"),Policy.mask(),Row.Combat ? 5u : 0u);
        FString Options;
        FRTSGameEntry Entry;
        TestEqual(*Row.Game,URTSGameDefinition::ResolveLaunch(TEXT("?RTSManifest=")+Row.Root,TEXT(""),false,
            Options,nullptr,&Entry),FString());
        TestEqual(TEXT("Entry"),Entry.EntryId,Row.Entry);
        TestEqual(TEXT("Catalog"),Row.Combat ? Entry.ScenarioCatalog : Entry.TargetId,Row.Catalog);
        TestFalse(TEXT("Reject unrelated game"),URTSGameDefinition::ResolveLaunch(
            TEXT("?RTSManifest=")+Row.Root+TEXT("?RTSGame=Markets"),TEXT(""),false,Options).IsEmpty());
    }
    TestEqual(TEXT("Distinct fingerprints"),Registries.Num(),3);
    const URTSEntityCatalog *Solo=nullptr,*Mill=nullptr;
    if (!URTSEntityCatalog::Resolve(TEXT("SoloRoute"),Solo).IsEmpty() ||
        !URTSEntityCatalog::Resolve(TEXT("AssemblyShift"),Mill).IsEmpty()) return false;
    TestTrue(TEXT("Shared cart with catalog-local price"),Solo->Types.Num()==1 && Mill->Types.Num()==2 &&
        Solo->Types[0]==Mill->Types[1] && Solo->PriceOverrides.IsEmpty() && Mill->PriceOverrides.Num()==1);
    TestTrue(TEXT("Independent orders"),Solo->FindOrder(TEXT("Go")) && !Solo->FindOrder(TEXT("Roll")) &&
        Mill->FindOrder(TEXT("Roll")) && !Mill->FindOrder(TEXT("Go")));
    return true;
}
#endif
