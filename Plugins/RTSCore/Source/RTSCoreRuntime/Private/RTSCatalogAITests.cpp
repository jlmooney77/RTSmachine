#include "RTSGameDefinition.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSExampleAsset.h"
#include "RTSGameManifest.h"
#include "RTSFactionDefinition.h"
#include "RTSEntityCatalog.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSCatalogAITest,"RTS.Foundation.CatalogAI",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSCatalogAITest::RunTest(const FString&)
{
    using RTSExamples::Save;
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateCatalogAI")))
    {
        const URTSEntityCatalog* Base=nullptr;
        if (!URTSEntityCatalog::Resolve(TEXT("FieldOrders"),Base).IsEmpty()) return false;
        if (!Save<URTSCapabilityDefinition>(TEXT("Capabilities"),TEXT("CrystalPocket"),[](auto& Part){
            Part.CapabilityId=TEXT("CrystalPocket");
            Part.Kind=ERTSPartKind::Deposit;
            Part.DepositKey=37;
        })) return false;
        if (!Save<URTSCatalogEntity>(TEXT("Entities"),TEXT("CrystalSeam"),[](auto& Seam){
            Seam.EntityId=TEXT("CrystalSeam");
            Seam.DisplayName=FText::FromString(TEXT("Crystal seam"));
            Seam.Key=713;
            Seam.LifetimeTicks=0;
            Seam.SpawnPosition=FVector(1700,0,0);
            Seam.VisualMesh=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cube.Cube")));
            Seam.Capabilities.Add(LoadObject<URTSCapabilityDefinition>(nullptr,TEXT("/Game/Capabilities/CrystalPocket.CrystalPocket")));
        })) return false;
        if (!Save<URTSEntityCatalog>(TEXT("EntityCatalogs"),TEXT("CrystalFleet"),[&](auto& Catalog){
            Catalog.CatalogId=TEXT("CrystalFleet");
            Catalog.Types=Base->Types;
            Catalog.Orders=Base->Orders;
            Catalog.AdditionalStarts=Base->AdditionalStarts;
            Catalog.Types.Add(LoadObject<URTSCatalogEntity>(nullptr,TEXT("/Game/Entities/CrystalSeam.CrystalSeam")));
            for (int32 Key:{1,2,37})
            {
                auto& Row=Catalog.Resources.AddDefaulted_GetRef();
                Row.Key=Key;
                Row.Label=FName(Key==37 ? TEXT("Crystal") : Key==1 ? TEXT("Metal") : TEXT("Energy"));
                Row.Initial=0;
                Row.Limit=2000;
            }
            auto& Price=Catalog.PriceOverrides.AddDefaulted_GetRef();
            Price.TypeKey=407;
            auto& Cost=Price.Costs.AddDefaulted_GetRef();
            Cost.ResourceKey=37;
            Cost.Amount=30;
        })) return false;
        for (bool Strategic:{false,true})
        {
            const FString Id=Strategic ? TEXT("Prospector") : TEXT("DeckPatrol");
            if (!Save<URTSAIProfileDefinition>(TEXT("AI"),Id,[&](auto& Profile){
                Profile.ProfileId=Id;
                Profile.DecisionTicks=4;
                Profile.OrdersPerDecision=4;
                Profile.EngagementCm=1100;
                Profile.Posts.Add(FVector(-1950,0,0));
                if (Strategic)
                {
                    Profile.AttackWaveSize=4;
                    Profile.FactorySite=FVector(1700,500,0);
                    Profile.OutpostSite=FVector(1700,-500,0);
                    Profile.AssemblyPoint=FVector(1200,0,0);
                }
                else Profile.Posts.Add(FVector(1000,0,0));
            })) return false;
        }
        if (!Save<URTSGameDefinition>(TEXT("Games"),TEXT("PlannerLab"),[](auto& Game){
            Game.GameId=TEXT("PlannerLab");
            Game.DisplayName=FText::FromString(TEXT("Planner lab"));
            Game.DefaultEntry=TEXT("Harvest");
            for (bool Strategic:{true,false})
            {
                auto& Entry=Game.Entries.AddDefaulted_GetRef();
                Entry.EntryId=Strategic ? TEXT("Harvest") : TEXT("Patrol");
                Entry.TargetId=TEXT("TwinBases");
                Entry.MapId=TEXT("LongDeck");
                Entry.ScenarioCatalog=TEXT("CrystalFleet");
                Entry.ScenarioAI=Strategic ? TEXT("Prospector") : TEXT("DeckPatrol");
                auto& Human=Entry.Seats.AddDefaulted_GetRef();
                Human.SlotId=TEXT("West");
                Human.StartId=TEXT("South");
                auto& Bot=Entry.Seats.AddDefaulted_GetRef();
                Bot.SlotId=TEXT("East");
                Bot.StartId=TEXT("North");
                Bot.bPassive=true;
                Entry.TypeBindings.Add(12,TEXT("RelayForge"));
                Entry.TypeBindings.Add(3,TEXT("FieldRig"));
                Entry.TypeBindings.Add(6,TEXT("CrystalSeam"));
                Entry.TypeBindings.Add(7,TEXT("AlloyVein"));
                Entry.TypeBindings.Add(8,TEXT("FieldDock"));
            }
        })) return false;
        if (!Save<URTSGameManifest>(TEXT("Manifests"),TEXT("PlannerKit"),[](auto& Root){
            Root.ManifestId=TEXT("PlannerKit");
            Root.Title=FText::FromString(TEXT("Planner kit"));
            Root.DefaultGame=TEXT("PlannerLab");
            Root.GameIds.Add(Root.DefaultGame);
        })) return false;
    }
    const auto* Game=LoadObject<URTSGameDefinition>(nullptr,TEXT("/Game/Games/PlannerLab.PlannerLab"));
    if (!Game || Game->Entries.Num()!=2 || !TestEqual(TEXT("AI scenarios"),Game->ValidateGame(),FString())) return false;
    TestEqual(TEXT("Manifest"),URTSGameManifest::RequiredRegistry(TEXT("PlannerKit")).Len(),32);
    rts::MissionDefinition Mission;
    uint64 A=0,B=0;
    auto Draft=Game->Entries[0];
    TestEqual(TEXT("Strategic"),Draft.ComposeScenario(Mission,A),FString());
    TestEqual(TEXT("Patrol"),Game->Entries[1].ComposeScenario(Mission,B),FString());
    TestTrue(TEXT("Profile in signature"),A!=B);
    Draft.VisionCm=0;
    TestFalse(TEXT("Invalid sight"),Draft.ComposeScenario(Mission,B).IsEmpty());
    Draft=Game->Entries[0];
    Draft.ScenarioAI=TEXT("UnknownBot");
    TestFalse(TEXT("Unknown bot"),Draft.ComposeScenario(Mission,B).IsEmpty());
    Draft=Game->Entries[0];
    Draft.Access=ERTSGameAccess::Host;
    Draft.Seats[1].bPassive=false;
    TestFalse(TEXT("Human seat"),Draft.ComposeScenario(Mission,B).IsEmpty());
    return true;
}
#endif
