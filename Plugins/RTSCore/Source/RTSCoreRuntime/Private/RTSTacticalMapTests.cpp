#include "RTSTacticalMapDefinition.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSTacticalMapTest,"RTS.Foundation.TacticalMap",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSTacticalMapTest::RunTest(const FString&)
{
    const auto* Campaign=LoadObject<URTSGameDefinition>(nullptr,TEXT("/Game/Games/CommandLab.CommandLab"));
    const auto* Terrain=LoadObject<URTSGameDefinition>(nullptr,TEXT("/Game/Games/TerrainLab.TerrainLab"));
    if (!Campaign || !Terrain) return false;
    for (const bool Wide:{false,true})
    {
        const FString Id=Wide?TEXT("SurveyMap"):TEXT("SectorMap");
        const FString GameId=Wide?TEXT("SurveyLab"):TEXT("TacticalLab");
        const bool Create=FParse::Param(FCommandLine::Get(),TEXT("RTSCreateTacticalExamples"));
        if (Create && !RTSExamples::Save<URTSTacticalMapDefinition>(TEXT("TacticalMaps"),Id,[&](auto& Asset)
        {
            Asset.TacticalId=Id;
            if (Wide)
            {
                Asset.Lower=FVector2D(-4000,-2400);
                Asset.Upper=-Asset.Lower;
                Asset.Size=266;
                Asset.bShowMemory=false;
            }
        })) return false;
        auto* Map=LoadObject<URTSTacticalMapDefinition>(nullptr,*(TEXT("/Game/TacticalMaps/")+Id+TEXT(".")+Id));
        if (!TestNotNull(TEXT("Tactical definition"),Map)) return false;
        auto* Hud=LoadObject<URTSHUDDefinition>(nullptr,Wide?TEXT("/Game/HUDs/CompactOrders.CompactOrders"):TEXT("/Game/HUDs/FieldOrders.FieldOrders"));
        if (Create && !RTSExamples::Save<URTSGameDefinition>(TEXT("Games"),GameId,[&](auto& Asset)
        {
            Asset.GameId=GameId;
            Asset.DisplayName=FText::FromString(Wide?TEXT("Survey Lab"):TEXT("Tactical Lab"));
            Asset.DefaultEntry=TEXT("Patrol");
            Asset.Presentation.CommandHUD=Hud;
            Asset.Presentation.TacticalMap=Map;
            Asset.Entries=Campaign->Entries;
            Asset.Entries.Append(Terrain->Entries);
        })) return false;
        const auto* Game=LoadObject<URTSGameDefinition>(nullptr,*(TEXT("/Game/Games/")+GameId+TEXT(".")+GameId));
        if (!TestNotNull(TEXT("Tactical game"),Game)) return false;
        TestTrue(TEXT("Map and HUD binding"),Game->Presentation.TacticalMap==Map && Game->Presentation.CommandHUD==Hud &&
            Map->TacticalId==Id && Map->bShowMemory!=Wide && Game->Entries.Num()==5);
        TestEqual(TEXT("Valid tactical game"),Game->ValidateGame(),FString());
        FRTSPresentationProfile Profile;
        auto* Copy=DuplicateObject<URTSTacticalMapDefinition>(Map,GetTransientPackage());
        Profile.TacticalMap=Copy;
        TestFalse(TEXT("Missing HUD"),Profile.Validate().IsEmpty());
        Profile.CommandHUD=Hud;
        Copy->Upper.X=Copy->Lower.X;
        TestFalse(TEXT("Empty extent"),Profile.Validate().IsEmpty());
        Copy->bUseWorldBounds=true;
        TestTrue(TEXT("Full world"),Profile.Validate().IsEmpty());
        Copy->Size=281;
        TestFalse(TEXT("Oversized"),Profile.Validate().IsEmpty());
        Copy->Size=140;
        Copy->TacticalId.Empty();
        TestFalse(TEXT("Empty ID"),Profile.Validate().IsEmpty());
    }
    return true;
}
#endif
