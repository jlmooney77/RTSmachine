#include "RTSHUDDefinition.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSCommandHUDTest,"RTS.Foundation.CommandHUD",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSCommandHUDTest::RunTest(const FString&)
{
    for (const bool Compact:{false,true})
    {
        const FString Id=Compact?TEXT("CompactOrders"):TEXT("FieldOrders");
        const FString GameId=Compact?TEXT("CompactLab"):TEXT("CommandLab");
        const bool Create=FParse::Param(FCommandLine::Get(),TEXT("RTSCreateHUDExamples"));
        if (Create && !RTSExamples::Save<URTSHUDDefinition>(TEXT("HUDs"),Id,[&](auto& Asset)
        {
            Asset.HudId=Id;
            Asset.bCompact=Compact;
            Asset.bWorldHealth=!Compact;
            if (Compact) Asset.Accent=FLinearColor(1.f,.62f,.22f);
        })) return false;
        auto* Hud=LoadObject<URTSHUDDefinition>(nullptr,*(TEXT("/Game/HUDs/")+Id+TEXT(".")+Id));
        if (!TestNotNull(TEXT("HUD installed"),Hud)) return false;
        if (Create && !RTSExamples::Save<URTSGameDefinition>(TEXT("Games"),GameId,[&](auto& Asset)
        {
            Asset.GameId=GameId;
            Asset.DisplayName=FText::FromString(Compact?TEXT("Compact Lab"):TEXT("Command Lab"));
            Asset.DefaultEntry=TEXT("Defense");
            Asset.Presentation.CommandHUD=Hud;
            auto Add=[&](const TCHAR* Key,const TCHAR* Mission)
            {
                auto& Entry=Asset.Entries.AddDefaulted_GetRef();
                Entry.EntryId=Key;
                Entry.TargetId=Mission;
            };
            Add(TEXT("Defense"),TEXT("HoldTheLine"));
            Add(TEXT("Industry"),TEXT("IndustrialExpansion"));
            Add(TEXT("Patrol"),TEXT("OperationNorthernPass"));
        })) return false;
        const auto* Game=LoadObject<URTSGameDefinition>(nullptr,*(TEXT("/Game/Games/")+GameId+TEXT(".")+GameId));
        if (!TestNotNull(TEXT("Game installed"),Game)) return false;
        TestTrue(TEXT("Correct profile"),Game->Presentation.CommandHUD==Hud && Hud->bCompact==Compact && Hud->HudId==Id);
        TestEqual(TEXT("Valid HUD game"),Game->ValidateGame(),FString());
        auto* Copy=DuplicateObject<URTSHUDDefinition>(Hud,GetTransientPackage());
        FRTSPresentationProfile Profile;
        Profile.CommandHUD=Copy;
        Copy->ConstructionKey=0;
        TestFalse(TEXT("Bad construction type"),Profile.Validate().IsEmpty());
        Copy->ConstructionKey=4;
        Copy->Accent=FLinearColor::Black;
        TestFalse(TEXT("Unreadable accent"),Profile.Validate().IsEmpty());
        Copy->Accent=Hud->Accent;
        Copy->HudId=TEXT("bad/id");
        TestFalse(TEXT("Bad identifier"),Profile.Validate().IsEmpty());
        for (const auto& Entry:Game->Entries)
        {
            FString Effective;
            TestTrue(TEXT("Local launch"),URTSGameDefinition::ResolveLaunch(
                TEXT("RTSGame=")+GameId+TEXT("?RTSEntry=")+Entry.EntryId,TEXT(""),false,Effective).IsEmpty() &&
                Effective.EndsWith(TEXT("?RTSMission=")+Entry.TargetId));
        }
    }
    return true;
}
#endif
