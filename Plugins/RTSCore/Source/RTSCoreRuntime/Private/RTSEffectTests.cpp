#include "RTSEffectDefinition.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSExampleAsset.h"
#include "RTSGameDefinition.h"
#include "RTSVisuals.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace RTSEffectExamples
{
bool Create()
{
    using Cue=ERTSVisualCue;
    TArray<URTSEffectDefinition*> Assets;
    auto Make=[&](const FString& Id,Cue Trigger,FLinearColor Color,int Ticks,double Radius,double Rise,int Rays)
    {
        if (!RTSExamples::Save<URTSEffectDefinition>(TEXT("Effects"),Id,[&](URTSEffectDefinition& Asset)
        {
            Asset.EffectId=Id;
            Asset.Cue=Trigger;
            Asset.Color=Color;
            Asset.DurationTicks=Ticks;
            Asset.RadiusCm=Radius;
            Asset.RiseCm=Rise;
            Asset.Rays=Rays;
        })) return false;
        auto* Data=LoadObject<URTSEffectDefinition>(nullptr,*FString::Printf(TEXT("/Game/Effects/%s.%s"),*Id,*Id));
        if (!Data) return false;
        Assets.Add(Data);
        return true;
    };
    if (!Make(TEXT("Flash"),Cue::Fire,{2.f,1.1f,.18f},6,122,20,8) ||
        !Make(TEXT("Sparks"),Cue::Impact,{2.f,.24f,.055f},12,175,90,14) ||
        !Make(TEXT("Recovery"),Cue::Heal,{.09f,1.7f,.52f},16,135,165,10) ||
        !Make(TEXT("Assembly"),Cue::Complete,{.05f,.95f,2.f},24,290,90,20)) return false;
    return RTSExamples::Save<URTSGameDefinition>(TEXT("Games"),TEXT("EffectsLab"),[&](URTSGameDefinition& Game)
    {
        Game.GameId=TEXT("EffectsLab");
        Game.DisplayName=FText::FromString(TEXT("Effects Lab"));
        Game.ThemeId=TEXT("Glacier");
        Game.DefaultEntry=TEXT("Ridge");
        for (auto* Asset:Assets) Game.Presentation.Effects.Add(Asset);
        for (const TCHAR* Id:{TEXT("Ridge"),TEXT("Pass")})
        {
            auto& Row=Game.Entries.AddDefaulted_GetRef();
            Row.EntryId=Id;
            Row.MapId=Id;
            Row.TargetId=TEXT("Workshop");
            Row.Target=ERTSGameTarget::Catalog;
            Row.Access=ERTSGameAccess::Either;
        }
    });
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSEffectsTest,"RTS.Foundation.Effects",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSEffectsTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateEffectExamples")) && !RTSEffectExamples::Create())
    {
        AddError(TEXT("Failed to create effect examples"));
        return false;
    }
    auto* Game=LoadObject<URTSGameDefinition>(nullptr,TEXT("/Game/Games/EffectsLab.EffectsLab"));
    if (!TestTrue(TEXT("Four valid definitions"),Game && Game->Presentation.Effects.Num()==4 &&
        Game->Presentation.Validate().IsEmpty())) return false;
    auto Draft=Game->Presentation;
    Draft.Effects.Add(Game->Presentation.Effects[0]);
    TestFalse(TEXT("Duplicate cue"),Draft.Validate().IsEmpty());
    Draft.Effects.Last()=nullptr;
    TestFalse(TEXT("Missing binding"),Draft.Validate().IsEmpty());
    auto* Invalid=NewObject<URTSEffectDefinition>();
    Invalid->EffectId=TEXT("Test");
    Invalid->DurationTicks=0;
    TestFalse(TEXT("Invalid lifetime"),Invalid->ValidateEffect().IsEmpty());
    Invalid->DurationTicks=5;
    Invalid->Rays=25;
    TestFalse(TEXT("Excess rays"),Invalid->ValidateEffect().IsEmpty());
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!World) return false;
    auto* Profile=World->GetSubsystem<URTSPresentationSubsystem>();
    auto* View=World->SpawnActor<ARTSVisuals>();
    if (Profile && View)
    {
        Profile->ApplyProfile(Game->Presentation);
        rts::Entity Unit{1,102,0,0};
        auto Report=[&](){ View->Sync(1,&Unit,1); };
        auto Expect=[&](const TCHAR* Text){ TestTrue(Text,View->EffectStatus().Contains(Text)); };
        Unit.nextFire=20;
        Report();
        const int32 Base=View->InstanceCount();
        Expect(TEXT("active=0"));
        Unit.health-=5;
        Unit.nextFire=30;
        Report();
        Report();
        Expect(TEXT("active=2 fire=1 impact=1"));
        TestEqual(TEXT("Instanced rays"),View->InstanceCount(),Base+22);
        View->SetAnimationTick(6);
        Expect(TEXT("active=1 fire=0 impact=1"));
        View->Sync(1,nullptr,1);
        TestEqual(TEXT("Hidden removes all parts"),View->InstanceCount(),0);
        Unit.health-=10;
        Report();
        Expect(TEXT("active=0"));
        Unit.health++;
        Report();
        Expect(TEXT("heal=1"));
        ++Unit.discontinuity;
        Unit.health--;
        Report();
        Expect(TEXT("active=0"));
        Unit.site={9,1,2};
        Report();
        Unit.site={0,2,2};
        Report();
        Expect(TEXT("complete=1"));
        View->SetAnimationTick(1,true);
        Report();
        Expect(TEXT("active=0"));
        for (int I=0;I<140;++I) { ++Unit.nextFire; Report(); }
        Expect(TEXT("active=128 "));
        View->EnableEffects(false);
        TestEqual(TEXT("Disable clears rays"),View->InstanceCount(),Base);
        Unit.health--;
        Report();
        View->EnableEffects(true);
        Report();
        Expect(TEXT("active=0"));
        ++Unit.nextFire;
        Report();
        Expect(TEXT("fire=1"));
        View->AdvanceRemote(6.);
        Expect(TEXT("active=0"));
        Profile->ApplyProfile({});
        Unit.health--;
        Report();
        Expect(TEXT("active=0"));
    }
    else AddError(TEXT("Missing world presentation"));
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
