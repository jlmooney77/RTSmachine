#include "RTSEntityCatalog.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSConditionTest,"RTS.Foundation.Conditions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSConditionTest::RunTest(const FString&)
{
    using RTSExamples::Save;
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateConditions")))
    {
        const URTSEntityCatalog* Base=nullptr;
        if (!URTSEntityCatalog::Resolve(TEXT("FieldOrders"),Base).IsEmpty()) return false;
        if (!Save<URTSEntityCatalog>(TEXT("EntityCatalogs"),TEXT("TrialRules"),[&](URTSEntityCatalog& Catalog){
            Catalog.CatalogId=TEXT("TrialRules");
            Catalog.Types=Base->Types;
            Catalog.Orders=Base->Orders;
            Catalog.AdditionalStarts=Base->AdditionalStarts;
            using Fact=ERTSMatchFact;
            auto TestRow=[](FRTSMatchRule& Rule,Fact Kind,int32 Key,int32 Minimum)
            {
                auto& Row=Rule.Tests.AddDefaulted_GetRef();
                Row.Fact=Kind;
                Row.Key=Key;
                Row.Minimum=Minimum;
                if (Kind==Fact::Researched) Row.Technology=TEXT("Permit");
            };
            auto& Opening=Catalog.Conditions.AddDefaulted_GetRef();
            Opening.RuleId=TEXT("Opening");
            TestRow(Opening,Fact::Tick,0,4);
            TestRow(Opening,Fact::Available,1,100);
            TestRow(Opening,Fact::Owned,301,1);
            auto& Licensed=Catalog.Conditions.AddDefaulted_GetRef();
            Licensed.RuleId=TEXT("Licensed");
            Licensed.bAny=true;
            TestRow(Licensed,Fact::Researched,0,1);
            TestRow(Licensed,Fact::Owned,301,2);
            auto& Finish=Catalog.Conditions.AddDefaulted_GetRef();
            Finish.RuleId=TEXT("FirstRig");
            TestRow(Finish,Fact::Researched,0,1);
            TestRow(Finish,Fact::Owned,407,1);
            auto& Study=Catalog.Studies.AddDefaulted_GetRef();
            Study.TechnologyId=TEXT("Permit");
            Study.RuleId=TEXT("Opening");
            Study.Cost=25;
            Study.Ticks=3;
            auto& Gate=Catalog.ProductionRules.AddDefaulted_GetRef();
            Gate.ProductKey=407;
            Gate.RuleId=TEXT("Licensed");
            Catalog.VictoryRule=TEXT("FirstRig");
        })) return false;
        if (!Save<URTSGameDefinition>(TEXT("Games"),TEXT("RuleLab"),[](auto& Game){
            Game.GameId=TEXT("RuleLab");
            Game.DisplayName=FText::FromString(TEXT("Rule lab"));
            Game.DefaultEntry=TEXT("Trial");
            auto& Entry=Game.Entries.AddDefaulted_GetRef();
            Entry.EntryId=Game.DefaultEntry;
            Entry.TargetId=TEXT("TrialRules");
            Entry.Target=ERTSGameTarget::Catalog;
            Entry.Access=ERTSGameAccess::Either;
        })) return false;
        if (!Save<URTSGameManifest>(TEXT("Manifests"),TEXT("RuleKit"),[](auto& Root){
            Root.ManifestId=TEXT("RuleKit");
            Root.Title=FText::FromString(TEXT("Rule kit"));
            Root.DefaultGame=TEXT("RuleLab");
            Root.GameIds.Add(Root.DefaultGame);
        })) return false;
    }
    const URTSEntityCatalog* Catalog=nullptr;
    if (!URTSEntityCatalog::Resolve(TEXT("TrialRules"),Catalog).IsEmpty() || Catalog->Conditions.Num()!=3 ||
        Catalog->Studies.Num()!=1 || Catalog->ProductionRules.Num()!=1) return false;
    TestEqual(TEXT("Valid trial"),Catalog->ValidateCatalog(),FString());
    TestEqual(TEXT("Registry"),URTSGameManifest::RequiredRegistry(TEXT("RuleKit")).Len(),32);
    auto* Draft=DuplicateObject<URTSEntityCatalog>(Catalog,GetTransientPackage());
    auto Reject=[&](const TCHAR* Label,auto& Field,auto Value)
    {
        const auto Original=Field;
        Field=Value;
        TestFalse(Label,Draft->ValidateCatalog().IsEmpty());
        Field=Original;
    };
    Reject(TEXT("Duplicate ID"),Draft->Conditions[1].RuleId,TEXT("OPENING"));
    Reject(TEXT("Unknown rule"),Draft->VictoryRule,TEXT("Absent"));
    Reject(TEXT("Unknown technology"),Draft->Conditions[1].Tests[0].Technology,TEXT("Absent"));
    Reject(TEXT("Unknown resource"),Draft->Conditions[0].Tests[1].Key,999);
    Reject(TEXT("Not a product"),Draft->ProductionRules[0].ProductKey,301);
    Reject(TEXT("Circular prerequisite"),Draft->Studies[0].RuleId,TEXT("FirstRig"));
    Reject(TEXT("No duration"),Draft->Studies[0].Ticks,0);
    TArray<FRTSRuleTest> TooMany;
    TooMany.SetNum(17);
    Reject(TEXT("Predicate budget"),Draft->Conditions[0].Tests,TooMany);
    rts::RuleBook Before,After;
    Draft->CompileRules(Before);
    Draft->Conditions.Swap(0,2);
    Draft->CompileRules(After);
    TestTrue(TEXT("Order independent"),Before.digest()==After.digest());
    ++Draft->Studies[0].Cost;
    Draft->CompileRules(After);
    TestTrue(TEXT("Effective cost changes fingerprint"),Before.digest()!=After.digest());
    return true;
}
#endif
