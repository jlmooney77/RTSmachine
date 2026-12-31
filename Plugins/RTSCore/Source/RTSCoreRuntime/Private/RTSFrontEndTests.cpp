#include "RTSFrontEndDefinition.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSFrontEndTest,"RTS.Foundation.FrontEnd",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSFrontEndTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateFrontEnds")))
    {
        if (!RTSExamples::Save<URTSFrontEndDefinition>(TEXT("FrontEnds"),TEXT("Library"),[](auto& Menu)
        {
            Menu.MenuId=TEXT("Library");
            Menu.Title=FText::FromString(TEXT("Game library"));
            Menu.DefaultGame=TEXT("IronFront");
        }) || !RTSExamples::Save<URTSFrontEndDefinition>(TEXT("FrontEnds"),TEXT("Showcase"),[](auto& Menu)
        {
            Menu.MenuId=TEXT("Showcase");
            Menu.Title=FText::FromString(TEXT("Scenario showcase"));
            Menu.GameIds={TEXT("AudioLab"),TEXT("NorthernExpedition"),TEXT("IronFront")};
            Menu.Accent=FLinearColor(1.f,.62f,.24f);
        }))
        {
            AddError(TEXT("Cannot save example menus"));
            return false;
        }
    }
    TArray<FRTSMenuGame> Games;
    const URTSFrontEndDefinition* Menu=nullptr;
    if (!TestTrue(TEXT("Discover"),URTSFrontEndDefinition::Resolve(TEXT("library"),Menu).IsEmpty()) ||
        !TestTrue(TEXT("Collect"),Menu->Collect(Games).IsEmpty())) return false;
    TestTrue(TEXT("Installed games"),Games.Num()>=9);
    for (int32 I=0;I<Games.Num();++I)
    {
        if (I) TestTrue(TEXT("Stable order"),Games[I-1].Id.Compare(Games[I].Id,ESearchCase::IgnoreCase)<0);
        for (const auto& Entry:Games[I].Entries)
            TestTrue(TEXT("Local only"),Entry.Access!=ERTSGameAccess::Host);
    }
    if (!TestTrue(TEXT("Curated"),URTSFrontEndDefinition::Resolve(TEXT("Showcase"),Menu).IsEmpty()) ||
        !TestTrue(TEXT("Curated collection"),Menu->Collect(Games).IsEmpty()) ||
        !TestEqual(TEXT("Only selected games"),Games.Num(),3)) return false;
    TestEqual(TEXT("First game"),Games[0].Id,FString(TEXT("AudioLab")));
    TestEqual(TEXT("Map default"),Games[0].Entries[Games[0].Default].EntryId,FString(TEXT("Ridge")));
    TestEqual(TEXT("Campaign and training"),Games[1].Entries.Num(),2);
    TestEqual(TEXT("No host duel"),Games[2].Entries.Num(),1);
    auto* Copy=DuplicateObject<URTSFrontEndDefinition>(Menu,GetTransientPackage());
    auto Reject=[&](const TCHAR* Why)
    {
        TestTrue(Why,!Copy->Collect(Games).IsEmpty() && Games.IsEmpty());
    };
    Copy->GameIds.Add(TEXT("audiolab"));
    Reject(TEXT("Duplicate IDs"));
    Copy->GameIds.Last()=TEXT("NotInstalled");
    Reject(TEXT("Unknown game"));
    Copy->GameIds.Last()=TEXT("ID?listen");
    Reject(TEXT("URL injection"));
    Copy->GameIds.Pop();
    Copy->DefaultGame=TEXT("EmberDemo");
    Reject(TEXT("Default outside collection"));
    Copy->DefaultGame=TEXT("ironfront");
    TestTrue(TEXT("Case insensitive default"),Copy->Collect(Games).IsEmpty());
    Copy->Accent=FLinearColor::Black;
    Reject(TEXT("Unreadable accent"));
    Copy->Accent=Menu->Accent;
    Copy->Title=FText::GetEmpty();
    Reject(TEXT("Empty heading"));
    TestFalse(TEXT("Unknown menu"),URTSFrontEndDefinition::Resolve(TEXT("MissingMenu"),Menu).IsEmpty());
    return true;
}
#endif
