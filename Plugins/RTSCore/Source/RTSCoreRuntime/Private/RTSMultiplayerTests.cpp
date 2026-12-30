#include "RTSMultiplayerDefinition.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMultiplayerUITest,"RTS.Foundation.MultiplayerUI",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMultiplayerUITest::RunTest(const FString&)
{
    for (bool Divide:{false,true})
    {
        const FString Id=Divide?TEXT("Crossing"):TEXT("Arena");
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMultiplayerExamples")) &&
            !RTSExamples::Save<URTSMultiplayerDefinition>(TEXT("Multiplayer"),Id,[&](auto& Room)
            {
                Room.RoomId=Id;
                Room.Title=FText::FromString(Divide?TEXT("Hidden crossing"):TEXT("Open arena"));
                Room.bDivide=Room.bFog=Divide;
                Room.bObservers=!Divide;
            })) return false;
        const auto* Room=URTSMultiplayerDefinition::Resolve(Id);
        if (!TestNotNull(TEXT("Installed preset"),Room)) return false;
        TestTrue(TEXT("Discovery"),URTSMultiplayerDefinition::Rooms().Contains(Id));
        TestTrue(TEXT("Setup"),Room->bDivide==Divide && Room->bFog==Divide && Room->bObservers!=Divide);
        auto* Copy=DuplicateObject<URTSMultiplayerDefinition>(Room,GetTransientPackage());
        Copy->RoomId=TEXT("?listen");
        TestFalse(TEXT("Reject options"),Copy->ValidateRoom().IsEmpty());
        Copy->RoomId=Id;
        Copy->Title=FText::GetEmpty();
        TestFalse(TEXT("Reject blank heading"),Copy->ValidateRoom().IsEmpty());
    }
    return TestNull(TEXT("Unknown setup"),URTSMultiplayerDefinition::Resolve(TEXT("Invalid?listen")));
}
#endif
