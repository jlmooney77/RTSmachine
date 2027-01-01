#include "RTSEntityCatalog.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSResourceCatalogTest,"RTS.Foundation.ResourceCatalogs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSResourceCatalogTest::RunTest(const FString&)
{
    const TArray<int32> Sizes{1,2,6,15};
    const URTSEntityCatalog* Workshop=nullptr;
    if (!URTSEntityCatalog::Resolve(TEXT("Workshop"),Workshop).IsEmpty()) return false;
    const bool Create=FParse::Param(FCommandLine::Get(),TEXT("RTSCreateResourceCatalogs"));
    for (const int32 Count:Sizes)
    {
        const FString Id=FString::Printf(TEXT("Market%d"),Count);
        if (Create && !RTSExamples::Save<URTSEntityCatalog>(TEXT("EntityCatalogs"),Id,[&](auto& Asset){
            Asset.CatalogId=Id;
            Asset.Types=Workshop->Types;
            Asset.AdditionalStarts=Workshop->AdditionalStarts;
            auto& Price=Asset.PriceOverrides.AddDefaulted_GetRef();
            Price.TypeKey=102;
            const TCHAR* Labels[]={TEXT("Ore"),TEXT("Water"),TEXT("Timber"),TEXT("Glass"),TEXT("Fiber"),
                TEXT("Fuel"),TEXT("Copper"),TEXT("Sand"),TEXT("Clay"),TEXT("Salt"),TEXT("Stone"),
                TEXT("Quartz"),TEXT("Resin"),TEXT("Grain"),TEXT("Ink")};
            for (int32 I=0;I<Count;++I)
            {
                auto& Row=Asset.Resources.AddDefaulted_GetRef();
                Row.Key=I+1;
                Row.Label=FName(Labels[I]);
                Row.Initial=500;
                Row.Limit=1000;
                auto& Cost=Price.Costs.AddDefaulted_GetRef();
                Cost.ResourceKey=Row.Key;
                Cost.Amount=I+1;
            }
        })) return false;
        const URTSEntityCatalog* Market=nullptr;
        if (!URTSEntityCatalog::Resolve(Id,Market).IsEmpty() || !TestEqual(*Id,Market->Resources.Num(),Count)) return false;
        TestEqual(TEXT("Valid market"),Market->ValidateCatalog(),FString());
        auto* Draft=DuplicateObject<URTSEntityCatalog>(Market,GetTransientPackage());
        if (Draft->PriceOverrides.Num()!=1 || Draft->PriceOverrides[0].Costs.Num()!=Count) return false;
        Draft->PriceOverrides[0].Costs[0].ResourceKey=99;
        TestFalse(TEXT("Missing cost resource"),Draft->ValidateCatalog().IsEmpty());
        Draft->PriceOverrides[0].Costs[0].ResourceKey=1;
        Draft->PriceOverrides[0].TypeKey=999;
        TestFalse(TEXT("Unknown price override"),Draft->ValidateCatalog().IsEmpty());
        Draft->PriceOverrides.Reset();
        if (Count>1)
        {
            Draft->Resources[1].Label=TEXT("ore");
            TestFalse(TEXT("Repeated label"),Draft->ValidateCatalog().IsEmpty());
        }
    }
    if (Create)
    {
        if (!RTSExamples::Save<URTSGameDefinition>(TEXT("Games"),TEXT("Markets"),[&](auto& Game){
            Game.GameId=TEXT("Markets");
            Game.DisplayName=FText::FromString(TEXT("Resource markets"));
            Game.DefaultEntry=TEXT("Market6");
            for (const int32 Count:Sizes)
            {
                auto& Entry=Game.Entries.AddDefaulted_GetRef();
                Entry.EntryId=Entry.TargetId=FString::Printf(TEXT("Market%d"),Count);
                Entry.Access=ERTSGameAccess::Either;
                Entry.Target=ERTSGameTarget::Catalog;
            }
        })) return false;
        if (!RTSExamples::Save<URTSGameManifest>(TEXT("Manifests"),TEXT("ExchangeKit"),[](auto& Root){
            Root.ManifestId=TEXT("ExchangeKit");
            Root.Title=FText::FromString(TEXT("Exchange kit"));
            Root.DefaultGame=TEXT("Markets");
            Root.GameIds.Add(Root.DefaultGame);
        })) return false;
        if (!RTSExamples::Save<URTSCampaignDefinition>(TEXT("Campaigns"),TEXT("ReserveRoute"),[](auto& Campaign){
            Campaign.CampaignId=TEXT("ReserveRoute");
            Campaign.DisplayName=FText::FromString(TEXT("Reserve route"));
            Campaign.Description=FText::FromString(TEXT("Transfer capped spare parts to the industrial base."));
            Campaign.StartingMission=TEXT("FinalStand");
            Campaign.Missions={TEXT("FinalStand"),TEXT("IndustrialExpansion")};
            Campaign.MetalCarryLimit=150;
            Campaign.EnergyCarryLimit=60;
            auto& Row=Campaign.AdditionalResources.AddDefaulted_GetRef();
            Row.Label=TEXT("Parts");
            Row.Initial=80;
            Row.CarryLimit=30;
            Row.Limit=100;
        })) return false;
    }
    TestEqual(TEXT("Registry"),URTSGameManifest::RequiredRegistry(TEXT("ExchangeKit")).Len(),32);
    auto* Route=LoadObject<URTSCampaignDefinition>(nullptr,TEXT("/Game/Campaigns/ReserveRoute.ReserveRoute"));
    rts::CampaignRuntime Run;
    return TestNotNull(TEXT("ReserveRoute"),Route) && TestEqual(TEXT("Carryover"),Route->BuildRuntime(Run),FString());
}
#endif
