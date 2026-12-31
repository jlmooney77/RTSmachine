#include "RTSFrontEndDefinition.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

namespace RTSReferenceContent
{
struct FVariant
{
    const TCHAR* Id;
    const TCHAR* Theme;
    const TCHAR* HUD;
    const TCHAR* Map;
    bool Compact;
};
constexpr FVariant Variants[]={
    {TEXT("PolarField"),TEXT("Glacier"),TEXT("FieldOrders"),TEXT("SectorMap"),false},
    {TEXT("CinderField"),TEXT("Ember"),TEXT("CompactOrders"),TEXT("SurveyMap"),true}
};

template<class T>
T* Read(const TCHAR* Folder,const TCHAR* Id)
{
    return LoadObject<T>(nullptr,*FString::Printf(TEXT("/Game/%s/%s.%s"),Folder,Id,Id));
}

bool Create()
{
    const auto* Cues=Read<URTSGameDefinition>(TEXT("Games"),TEXT("AudioLab"));
    if (!Cues) return false;
    for (const auto& V:Variants)
    {
        auto* Hud=Read<URTSHUDDefinition>(TEXT("HUDs"),V.HUD);
        auto* Map=Read<URTSTacticalMapDefinition>(TEXT("TacticalMaps"),V.Map);
        if (!Hud || !Map || !RTSExamples::Save<URTSGameDefinition>(TEXT("Games"),V.Id,[&](auto& Game)
        {
            Game.GameId=V.Id;
            Game.DisplayName=FText::FromString(V.Compact?TEXT("Cinder Field"):TEXT("Polar Field"));
            Game.ThemeId=V.Theme;
            Game.DefaultEntry=TEXT("Patrol");
            auto& Patrol=Game.Entries.AddDefaulted_GetRef();
            Patrol.EntryId=Game.DefaultEntry;
            Patrol.TargetId=TEXT("OperationNorthernPass");
            auto& Ridge=Game.Entries.AddDefaulted_GetRef();
            Ridge.EntryId=Ridge.MapId=TEXT("Ridge");
            Ridge.Target=ERTSGameTarget::Catalog;
            Ridge.TargetId=TEXT("Workshop");
            Game.Presentation.CommandHUD=Hud;
            Game.Presentation.TacticalMap=Map;
            Game.Presentation.Audio=Cues->Presentation.Audio;
            Game.Presentation.Effects=Cues->Presentation.Effects;
        })) return false;
    }
    return RTSExamples::Save<URTSFrontEndDefinition>(TEXT("FrontEnds"),TEXT("ReferenceField"),[](auto& Menu)
    {
        Menu.MenuId=TEXT("ReferenceField");
        Menu.Title=FText::FromString(TEXT("Reference field"));
        Menu.DefaultGame=Variants[0].Id;
        for (const auto& V:Variants) Menu.GameIds.Add(V.Id);
    });
}

// A valid custom game can still be unsuitable for comparing the same scenario.
FString Check(const URTSGameDefinition& Game,const FVariant& V)
{
    const FString Error=Game.ValidateGame();
    if (!Error.IsEmpty()) return Error;
    if (Game.GameId!=V.Id || Game.ThemeId!=V.Theme) return TEXT("Unexpected game or theme");
    const auto& P=Game.Presentation;
    if (!P.CommandHUD || P.CommandHUD->HudId!=V.HUD || P.CommandHUD->bCompact!=V.Compact ||
        !P.TacticalMap || P.TacticalMap->TacticalId!=V.Map) return TEXT("Unexpected interface");
    if (P.Audio.Num()!=4 || P.Effects.Num()!=4 || !P.Overrides.IsEmpty()) return TEXT("Unexpected cue or model coverage");
    if (Game.Entries.Num()!=2 || Game.DefaultEntry!=TEXT("Patrol")) return TEXT("Unexpected entry set");
    const auto& A=Game.Entries[0];
    const auto& B=Game.Entries[1];
    if (A.Access!=ERTSGameAccess::Standalone || A.EntryId!=TEXT("Patrol") ||
        A.Target!=ERTSGameTarget::Mission || A.TargetId!=TEXT("OperationNorthernPass") ||
        B.Access!=ERTSGameAccess::Standalone || B.EntryId!=TEXT("Ridge") ||
        B.Target!=ERTSGameTarget::Catalog || B.TargetId!=TEXT("Workshop") || B.MapId!=TEXT("Ridge"))
        return TEXT("Scenario mismatch");
    return {};
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSReferenceContentTest,"RTS.Foundation.ReferenceContent",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSReferenceContentTest::RunTest(const FString&)
{
    using namespace RTSReferenceContent;
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateReferenceContent")) &&
        !TestTrue(TEXT("Save reference content"),Create())) return false;
    const URTSFrontEndDefinition* Menu=nullptr;
    TArray<FRTSMenuGame> Games;
    if (!TestEqual(TEXT("Resolve menu"),URTSFrontEndDefinition::Resolve(TEXT("ReferenceField"),Menu),FString()) ||
        !TestEqual(TEXT("Collect games"),Menu->Collect(Games),FString()) ||
        !TestEqual(TEXT("Explicit list"),Menu->GameIds.Num(),2) ||
        !TestEqual(TEXT("Two local games"),Games.Num(),2)) return false;
    TestEqual(TEXT("Menu default"),Menu->DefaultGame,FString(Variants[0].Id));
    int32 Index=0;
    for (const auto& V:Variants)
    {
        TestEqual(TEXT("Menu order"),Games[Index++].Id,FString(V.Id));
        const auto* Game=Read<URTSGameDefinition>(TEXT("Games"),V.Id);
        if (!TestNotNull(V.Id,Game) || !TestEqual(V.Id,Check(*Game,V),FString())) return false;
        auto* Draft=DuplicateObject<URTSGameDefinition>(Game,GetTransientPackage());
        Draft->Entries[1].MapId=TEXT("Pass");
        TestEqual(TEXT("Other valid map"),Draft->ValidateGame(),FString());
        TestEqual(TEXT("Different scenario rejected"),Check(*Draft,V),FString(TEXT("Scenario mismatch")));
        Draft->Entries=Game->Entries;
        Draft->Presentation.Audio.Reset();
        TestFalse(TEXT("Incomplete cues rejected"),Check(*Draft,V).IsEmpty());
        Draft->Presentation=Game->Presentation;
        Draft->ThemeId=Variants[V.Compact?0:1].Theme;
        TestFalse(TEXT("Duplicate theme rejected"),Check(*Draft,V).IsEmpty());
    }
    return true;
}
#endif
