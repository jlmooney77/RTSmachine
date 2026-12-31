#include "RTSEntityCatalog.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSOrderTest,"RTS.Foundation.Orders",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSOrderTest::RunTest(const FString&)
{
    using RTSExamples::Save;
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateOrders")))
    {
        const URTSEntityCatalog* Base=nullptr;
        if (!URTSEntityCatalog::Resolve(TEXT("ComposedFleet"),Base).IsEmpty() || Base->Types.Num()!=4) return false;
        if (!Save<URTSEntityCatalog>(TEXT("EntityCatalogs"),TEXT("FieldOrders"),[&](URTSEntityCatalog& Catalog){
            Catalog.CatalogId=TEXT("FieldOrders");
            Catalog.Types=Base->Types;
            Catalog.AdditionalStarts=Base->AdditionalStarts;
            auto Bind=[&](const TCHAR* Id,const TCHAR* Verb)
            {
                auto& Row=Catalog.Orders.AddDefaulted_GetRef();
                Row.OrderId=Id;
                Row.Verb=Verb;
            };
            Bind(TEXT("Deploy"),TEXT("Produce"));
            Bind(TEXT("Recall"),TEXT("CancelProduction"));
            Bind(TEXT("Waypoint"),TEXT("Rally"));
            Bind(TEXT("ResetPoint"),TEXT("ClearRally"));
            Bind(TEXT("Advance"),TEXT("Move"));
            Bind(TEXT("ContinueRoute"),TEXT("AppendMove"));
            Bind(TEXT("Halt"),TEXT("Stop"));
            Bind(TEXT("Extract"),TEXT("Gather"));
            Bind(TEXT("Unload"),TEXT("Deliver"));
            Bind(TEXT("Engage"),TEXT("Attack"));
            Bind(TEXT("AbortSite"),TEXT("CancelBuild"));
            Bind(TEXT("RaiseForge"),TEXT("Build"));
            Catalog.Orders.Last().Building=CastChecked<URTSCatalogEntity>(Catalog.Types[0]);
        })) return false;
        if (!Save<URTSGameDefinition>(TEXT("Games"),TEXT("OrderLab"),[](auto& Game){
            Game.GameId=TEXT("OrderLab");
            Game.DisplayName=FText::FromString(TEXT("Order lab"));
            Game.DefaultEntry=TEXT("Field");
            auto& Entry=Game.Entries.AddDefaulted_GetRef();
            Entry.EntryId=Game.DefaultEntry;
            Entry.TargetId=TEXT("FieldOrders");
            Entry.Target=ERTSGameTarget::Catalog;
            Entry.Access=ERTSGameAccess::Either;
        })) return false;
        if (!Save<URTSGameManifest>(TEXT("Manifests"),TEXT("OrderKit"),[](auto& Root){
            Root.ManifestId=TEXT("OrderKit");
            Root.Title=FText::FromString(TEXT("Order kit"));
            Root.DefaultGame=TEXT("OrderLab");
            Root.GameIds.Add(Root.DefaultGame);
        })) return false;
    }
    const URTSEntityCatalog* Catalog=nullptr;
    if (!URTSEntityCatalog::Resolve(TEXT("FieldOrders"),Catalog).IsEmpty() || Catalog->Orders.Num()!=12) return false;
    TestEqual(TEXT("Catalog"),Catalog->ValidateCatalog(),FString());
    TestEqual(TEXT("Fingerprint"),URTSGameManifest::RequiredRegistry(TEXT("OrderKit")).Len(),32);
    auto* Draft=DuplicateObject<URTSEntityCatalog>(Catalog,GetTransientPackage());
    const auto* Deploy=Draft->FindOrder(TEXT("dEpLoY"));
    TestTrue(TEXT("ID ignores case"),Deploy && Deploy->Rule()==rts::orderRule(rts::Action::Produce));
    TestNull(TEXT("Unknown order"),Draft->FindOrder(TEXT("Missing")));
    Draft->Orders.Swap(0,1);
    TestEqual(TEXT("Reordered"),Draft->ValidateCatalog(),FString());
    auto& Row=Draft->Orders.Last();
    Row.Building=nullptr;
    TestFalse(TEXT("Build needs a type"),Draft->ValidateCatalog().IsEmpty());
    Row.Building=CastChecked<URTSCatalogEntity>(Draft->Types[1]);
    TestFalse(TEXT("Cannot construct a worker"),Draft->ValidateCatalog().IsEmpty());
    Row.Verb=TEXT("Stop");
    TestFalse(TEXT("Unexpected building"),Draft->ValidateCatalog().IsEmpty());
    Row.Building=nullptr;
    Row.Verb=TEXT("Destroy");
    TestFalse(TEXT("Lifecycle command excluded"),Draft->ValidateCatalog().IsEmpty());
    Row.Verb=TEXT("Move");
    Row.OrderId=TEXT("DEPLOY");
    TestFalse(TEXT("Duplicate ID"),Draft->ValidateCatalog().IsEmpty());
    Row.OrderId=TEXT("Bad ID");
    TestFalse(TEXT("Invalid ID"),Draft->ValidateCatalog().IsEmpty());
    return true;
}
#endif
