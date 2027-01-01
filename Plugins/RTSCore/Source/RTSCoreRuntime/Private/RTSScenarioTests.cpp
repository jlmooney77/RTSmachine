#include "RTSGameDefinition.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSExampleAsset.h"
#include "RTSGameManifest.h"
#include "RTSMissionCatalog.h"
#include "RTSWorldDefinition.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSScenarioTest,"RTS.Foundation.Scenarios",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSScenarioTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateScenarios")))
    {
        if (!RTSExamples::Save<URTSGameDefinition>(TEXT("Games"),TEXT("ScenarioLab"),[](auto& Game){
            Game.GameId=TEXT("ScenarioLab");
            Game.DisplayName=FText::FromString(TEXT("Scenario lab"));
            Game.DefaultEntry=TEXT("CrossSupply");
            auto Add=[&](const TCHAR* Id,const TCHAR* Mission,bool Across,bool Workshop,bool Pair)
            {
                auto& Entry=Game.Entries.AddDefaulted_GetRef();
                Entry.EntryId=Id;
                Entry.Target=ERTSGameTarget::Mission;
                Entry.TargetId=Mission;
                Entry.MapId=Across ? TEXT("CrossDeck") : TEXT("LongDeck");
                Entry.ScenarioCatalog=Workshop ? TEXT("Workshop") : TEXT("FieldOrders");
                Entry.Access=ERTSGameAccess::Either;
                auto& West=Entry.Seats.AddDefaulted_GetRef();
                West.SlotId=TEXT("West");
                West.StartId=Across ? TEXT("West") : TEXT("South");
                Entry.TypeBindings.Add(3,Workshop ? TEXT("Fabricator") : TEXT("FieldRig"));
                Entry.TypeBindings.Add(4,Workshop ? TEXT("AssemblyBay") : TEXT("RelayForge"));
                if (Pair)
                {
                    auto& East=Entry.Seats.AddDefaulted_GetRef();
                    East.SlotId=TEXT("East");
                    East.StartId=Across ? TEXT("East") : TEXT("North");
                    East.bPassive=true;
                }
                else
                {
                    Entry.TypeBindings.Add(5,Workshop ? TEXT("Surveyor") : TEXT("FieldRig"));
                    Entry.TypeBindings.Add(6,Workshop ? TEXT("OreSeam") : TEXT("AlloyVein"));
                    Entry.TypeBindings.Add(8,Workshop ? TEXT("TransferHub") : TEXT("FieldDock"));
                }
            };
            Add(TEXT("CrossSupply"),TEXT("SupplyLine"),true,false,false);
            Add(TEXT("LongSupply"),TEXT("SupplyLine"),false,false,false);
            Add(TEXT("CrossRush"),TEXT("RushOrder"),true,true,false);
            Add(TEXT("SplitWatch"),TEXT("SplitOrders"),false,false,true);
        })) return false;
        if (!RTSExamples::Save<URTSGameManifest>(TEXT("Manifests"),TEXT("ScenarioKit"),[](auto& Root){
            Root.ManifestId=TEXT("ScenarioKit");
            Root.Title=FText::FromString(TEXT("Scenario kit"));
            Root.DefaultGame=TEXT("ScenarioLab");
            Root.GameIds.Add(Root.DefaultGame);
        })) return false;
    }
    const auto* Game=LoadObject<URTSGameDefinition>(nullptr,TEXT("/Game/Games/ScenarioLab.ScenarioLab"));
    if (!Game || Game->Entries.Num()!=4 || !TestEqual(TEXT("Valid scenarios"),Game->ValidateGame(),FString())) return false;
    TestEqual(TEXT("Registry"),URTSGameManifest::RequiredRegistry(TEXT("ScenarioKit")).Len(),32);
    rts::MissionDefinition Cross,Long,Original;
    uint64 A=0,B=0;
    if (!Game->Entries[0].ComposeScenario(Cross,A).IsEmpty() || !Game->Entries[1].ComposeScenario(Long,B).IsEmpty() ||
        !ReadMission(TEXT("SupplyLine"),Original).IsEmpty()) return false;
    TestTrue(TEXT("Distinct layouts"),A!=B && Cross.slots[0].position.y==-1500 && Long.slots[0].position.x==-2500);
    TestTrue(TEXT("Remapped roster"),Cross.slots[0].type==407 && Cross.slots[0].additions[0].type==509 &&
        Cross.slots[0].additions[0].position.y==-1500 && Long.slots[0].additions[0].position.x==-2100);
    TestTrue(TEXT("Resource preserved"),Cross.objectives[0].key==1 && Cross.objectives[1].key==301 &&
        Cross.objectives[2].key==407 && Original.slots[0].type==3 && Original.map=="/Engine/Maps/Entry");
    auto Draft=Game->Entries.Last();
    auto Reject=[&](const TCHAR* Label){TestFalse(Label,Draft.ComposeScenario(Long,B).IsEmpty());};
    Draft.Seats[1].bPassive=false;
    Reject(TEXT("Two humans require host"));
    Draft.Access=ERTSGameAccess::Host;
    TestEqual(TEXT("Host roster"),Draft.ComposeScenario(Long,B),FString());
    Draft.Seats[1].StartId=Draft.Seats[0].StartId;
    Reject(TEXT("Duplicate start"));
    Draft=Game->Entries[0];
    Draft.Seats.Reset();
    Reject(TEXT("Missing slot"));
    Draft=Game->Entries[0];
    Draft.TypeBindings.Add(3,TEXT("AlloyVein"));
    Reject(TEXT("Deposit as starter"));
    Draft.TypeBindings.Add(3,TEXT("Missing"));
    Reject(TEXT("Unknown entity"));
    Draft=Game->Entries[0];
    Draft.TypeBindings.Add(7,TEXT("FieldRig"));
    Reject(TEXT("Unused binding"));
    Draft=Game->Entries[0];
    Draft.Target=ERTSGameTarget::Campaign;
    Reject(TEXT("Mission only"));
    FString Effective;
    const URTSMapDefinition* Layout=nullptr;
    TestEqual(TEXT("Manifest launch"),URTSGameDefinition::ResolveLaunch(
        TEXT("?RTSManifest=ScenarioKit?RTSEntry=LongSupply"),TEXT(""),false,Effective,&Layout),FString());
    TestTrue(TEXT("Selected mission, catalog and map"),Layout && Layout->MapId==TEXT("LongDeck") &&
        Effective.Contains(TEXT("?RTSCatalog=FieldOrders")) && Effective.Contains(TEXT("?RTSMission=SupplyLine")));
    return true;
}
#endif
