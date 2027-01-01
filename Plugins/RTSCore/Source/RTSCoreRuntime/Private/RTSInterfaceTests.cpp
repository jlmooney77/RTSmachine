#include "RTSHUDDefinition.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSInterfaceTest,"RTS.Foundation.DynamicInterfaces",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSInterfaceTest::RunTest(const FString&)
{
    using RTSExamples::Save;
    const bool Create=FParse::Param(FCommandLine::Get(),TEXT("RTSCreateInterfaces"));
    if (Create && !Save<URTSHUDDefinition>(TEXT("HUDs"),TEXT("Ledger"),[](auto& Asset){
        Asset.HudId=TEXT("Ledger");
        Asset.bDynamic=true;
        Asset.Accent=FLinearColor(.96f,.65f,.19f);
        auto Add=[&](const TCHAR* Verb,const TCHAR* Caption,const TCHAR* Help)
        {
            auto& Row=Asset.Controls.AddDefaulted_GetRef();
            Row.Verb=Verb;
            Row.Caption=FText::FromString(Caption);
            Row.Help=FText::FromString(Help);
        };
        Add(TEXT("Produce"),TEXT("Recruit"),TEXT("Queue one unit. Check the cost on each resource page."));
        Add(TEXT("CancelProduction"),TEXT("Refund"),TEXT("Remove the newest order and return its reserved resources."));
        Add(TEXT("Build"),TEXT("Place"),TEXT("Preview a site on the ground before confirming."));
        Add(TEXT("Move"),TEXT("Advance"),TEXT("Choose a destination on the ground."));
        Add(TEXT("Gather"),TEXT("Collect"),TEXT("Harvest the highlighted deposit and return cargo to storage."));
    })) return false;
    auto* Hud=LoadObject<URTSHUDDefinition>(nullptr,TEXT("/Game/HUDs/Ledger.Ledger"));
    if (!Hud || !Hud->bDynamic || Hud->Controls.Num()!=5) return false;
    if (Create)
    {
        if (!Save<URTSGameDefinition>(TEXT("Games"),TEXT("InterfaceLab"),[&](auto& Game){
            Game.GameId=TEXT("InterfaceLab");
            Game.DisplayName=FText::FromString(TEXT("Interface lab"));
            Game.DefaultEntry=TEXT("Exchange");
            Game.Presentation.CommandHUD=Hud;
            auto Add=[&](const TCHAR* Name,const TCHAR* Target)
            {
                auto& Entry=Game.Entries.AddDefaulted_GetRef();
                Entry.EntryId=Name;
                Entry.Target=ERTSGameTarget::Catalog;
                Entry.TargetId=Target;
                Entry.Access=ERTSGameAccess::Either;
            };
            Add(TEXT("Exchange"),TEXT("Market15"));
            Add(TEXT("Field"),TEXT("FieldOrders"));
            Add(TEXT("Research"),TEXT("TrialRules"));
        })) return false;
        if (!Save<URTSGameManifest>(TEXT("Manifests"),TEXT("InterfaceKit"),[](auto& Root){
            Root.ManifestId=TEXT("InterfaceKit");
            Root.Title=FText::FromString(TEXT("Interface kit"));
            Root.DefaultGame=TEXT("InterfaceLab");
            Root.GameIds.Add(Root.DefaultGame);
        })) return false;
    }
    TestEqual(TEXT("Valid controls"),Hud->ValidateHUD(),FString());
    TestEqual(TEXT("All launch entries"),URTSGameManifest::RequiredRegistry(TEXT("InterfaceKit")).Len(),32);
    auto* Bad=DuplicateObject<URTSHUDDefinition>(Hud,GetTransientPackage());
    Bad->Controls[0].Verb=TEXT("Unknown");
    TestFalse(TEXT("Unknown action"),Bad->ValidateHUD().IsEmpty());
    Bad->Controls[0].Verb=Bad->Controls[1].Verb;
    TestFalse(TEXT("Duplicate action"),Bad->ValidateHUD().IsEmpty());
    Bad->Controls[0].Verb=TEXT("Produce");
    Bad->Controls[0].Help=FText::GetEmpty();
    TestFalse(TEXT("Empty explanation"),Bad->ValidateHUD().IsEmpty());
    return true;
}
#endif
