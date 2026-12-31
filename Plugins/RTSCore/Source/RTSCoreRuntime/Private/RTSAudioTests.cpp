#include "RTSAudioDefinition.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "AudioDevice.h"
#include "ISubmixBufferListener.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "RTSExampleAsset.h"
#include "RTSGameDefinition.h"
#include "RTSVisuals.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Sound/SoundWave.h"

namespace RTSAudioProbe
{
// Editor test only. Accumulate energy from the game's offline mix, never system audio.
class FMeter final : public ISubmixBufferListener
{
public:
    FCriticalSection Lock;
    double Left=0.,Right=0.;
    int64 Frames=0;
    virtual bool IsRenderingAudio() const override { return true; }
    virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Data,int32 Samples,int32 Channels,int32,double) override
    {
        if (Channels<2) return;
        FScopeLock Guard(&Lock);
        for (int32 I=0;I+1<Samples;I+=Channels)
        {
            Left+=Data[I]*Data[I];
            Right+=Data[I+1]*Data[I+1];
            ++Frames;
        }
    }
};

void Measure(UWorld* World)
{
    if (!World || !World->IsGameWorld() || !FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio"))) return;
    auto* Device=World->GetAudioDeviceRaw();
    if (!Device) return;
    auto Meter=MakeShared<FMeter,ESPMode::ThreadSafe>();
    Device->RegisterSubmixBufferListener(Meter,Device->GetMainSubmixObject());
    FTimerHandle Handle;
    World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Meter]()
    {
        if (auto* Mixer=World->GetAudioDeviceRaw())
            Mixer->UnregisterSubmixBufferListener(Meter,Mixer->GetMainSubmixObject());
        FScopeLock Guard(&Meter->Lock);
        UE_LOG(LogTemp,Display,TEXT("RTS offline frames=%lld left=%.9f right=%.9f"),
            static_cast<long long>(Meter->Frames),Meter->Left,Meter->Right);
    }),3.f,false);
}
FAutoConsoleCommandWithWorld Command(TEXT("RTSAudioMeasure"),TEXT("Measure three seconds of offline stereo energy"),
    FConsoleCommandWithWorldDelegate::CreateStatic(&Measure));
}

namespace RTSAudioExamples
{
bool Create()
{
    using Channel=ERTSAudioChannel;
    using Trigger=ERTSVisualCue;
    TArray<URTSAudioDefinition*> Assets;
    auto Make=[&](const FString& Id,Trigger Cue,Channel Bus,float Gain,float Range)
    {
        auto* Wave=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Audio/Clips/%s.%s"),*Id,*Id));
        const FString Name=Id+TEXT("Audio");
        if (!Wave || !RTSExamples::Save<URTSAudioDefinition>(TEXT("AudioDefinitions"),Name,[&](URTSAudioDefinition& Asset)
        {
            Asset.AudioId=Name;
            Asset.Channel=Bus;
            Asset.Cue=Cue;
            Asset.Gain=Gain;
            Asset.OuterCm=Range;
            Asset.Clip=Wave;
        })) return false;
        auto* Data=LoadObject<URTSAudioDefinition>(nullptr,*FString::Printf(TEXT("/Game/AudioDefinitions/%s.%s"),*Name,*Name));
        if (!Data) return false;
        Assets.Add(Data);
        return true;
    };
    if (!Make(TEXT("Discharge"),Trigger::Fire,Channel::Combat,.56f,9500.f) ||
        !Make(TEXT("Ricochet"),Trigger::Impact,Channel::Combat,.4f,8000.f) ||
        !Make(TEXT("Restore"),Trigger::Heal,Channel::Support,.32f,6500.f) ||
        !Make(TEXT("Latch"),Trigger::Complete,Channel::Construction,.5f,10000.f)) return false;
    auto* Example=LoadObject<URTSGameDefinition>(nullptr,TEXT("/Game/Games/EffectsLab.EffectsLab"));
    if (!Example) return false;
    return RTSExamples::Save<URTSGameDefinition>(TEXT("Games"),TEXT("AudioLab"),[&](URTSGameDefinition& Game)
    {
        Game.GameId=TEXT("AudioLab");
        Game.DisplayName=FText::FromString(TEXT("Audio Lab"));
        Game.ThemeId=Example->ThemeId;
        Game.Entries=Example->Entries;
        Game.DefaultEntry=Example->DefaultEntry;
        Game.Presentation.Effects=Example->Presentation.Effects;
        for (auto* Asset:Assets) Game.Presentation.Audio.Add(Asset);
    });
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSAudioTest,"RTS.Foundation.Audio",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSAudioTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateAudioExamples")) && !RTSAudioExamples::Create())
    {
        AddError(TEXT("Could not generate AudioLab"));
        return false;
    }
    auto* Game=LoadObject<URTSGameDefinition>(nullptr,TEXT("/Game/Games/AudioLab.AudioLab"));
    if (!TestTrue(TEXT("Four bindings"),Game && Game->Presentation.Audio.Num()==4)) return false;
    auto Draft=Game->Presentation;
    Draft.Effects.Reset();
    const FString Error=Draft.Validate();
    if (!TestTrue(TEXT("Valid without visual effects ")+Error,Error.IsEmpty())) return false;
    auto* Copy=DuplicateObject<URTSAudioDefinition>(Draft.Audio[0].Get(),GetTransientPackage());
    Draft.Audio.Add(Copy);
    TestFalse(TEXT("Duplicate trigger"),Draft.Validate().IsEmpty());
    Draft.Audio.Pop();
    Copy->OuterCm=Copy->InnerCm;
    TestFalse(TEXT("No falloff"),Copy->ValidateAudio().IsEmpty());
    Copy->OuterCm=9000;
    Copy->Gain=1.1f;
    TestFalse(TEXT("Excess gain"),Copy->ValidateAudio().IsEmpty());
    Copy->Gain=.6f;
    Copy->Clip=nullptr;
    TestFalse(TEXT("Missing clip"),Copy->ValidateAudio().IsEmpty());

    FRTSAudioMix Mix;
    using Bus=ERTSAudioChannel;
    TestTrue(TEXT("Volume"),Mix.Set(TEXT("master"),50,false,false) && Mix.Set(TEXT("Combat"),40,false,false));
    TestEqual(TEXT("Product"),Mix.Level(Bus::Combat),.2f);
    TestFalse(TEXT("Reject invalid"),Mix.Set(TEXT("Combat"),101,false,false) ||
        Mix.Set(TEXT("Support"),2,true,false) || Mix.Set(TEXT("Other"),50,false,false));
    Mix.Set(TEXT("Master"),1,true,false);
    TestEqual(TEXT("Master silences all"),Mix.Level(Bus::Construction),0.f);
    Mix.Set(TEXT("Master"),0,true,false);
    TestEqual(TEXT("Mute preserves volume"),Mix.Level(Bus::Combat),.2f);

    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!World) return false;
    auto* System=World->GetSubsystem<URTSPresentationSubsystem>();
    auto* View=World->SpawnActor<ARTSVisuals>();
    if (System && View)
    {
        System->Mix=FRTSAudioMix{};
        System->ApplyProfile(Draft);
        View->EnableEffects(false);
        rts::Entity Unit{1,102,0,0};
        auto Report=[&](){ View->Sync(1,&Unit,1); };
        auto Expect=[&](const TCHAR* Text){ TestTrue(Text,View->AudioStatus().Contains(Text)); };
        Unit.nextFire=10;
        Report();
        Expect(TEXT("fire=0 impact=0"));
        Unit.health-=10;
        ++Unit.nextFire;
        Report();
        Report();
        Expect(TEXT("fire=1 impact=1"));
        View->Sync(1,nullptr,1);
        Unit.health-=10;
        ++Unit.nextFire;
        Report();
        Expect(TEXT("fire=1 impact=1"));
        Expect(TEXT("active=0"));
        System->Mix.Set(TEXT("Combat"),1,true,false);
        Unit.health++;
        ++Unit.nextFire;
        Unit.site={10,1,2};
        Report();
        Unit.site={0,2,2};
        Report();
        Expect(TEXT("fire=1 impact=1 heal=1 complete=1"));
        System->Mix.Set(TEXT("Combat"),0,true,false);
        View->SetAnimationTick(0,true);
        Unit.health--;
        Report();
        ++Unit.discontinuity;
        Unit.health--;
        Report();
        Expect(TEXT("impact=1"));
        System->ApplyProfile({});
        ++Unit.nextFire;
        Report();
        Expect(TEXT("fire=1"));
    }
    else AddError(TEXT("Missing game presenter"));
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
