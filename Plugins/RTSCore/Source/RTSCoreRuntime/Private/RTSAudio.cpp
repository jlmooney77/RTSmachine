#include "RTSAudioDefinition.h"
#include "RTSPackageProfile.h"
#include "RTSVisuals.h"
#include "RTSMatch.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundWave.h"

namespace RTSAudioSettings
{
constexpr const TCHAR* Section=TEXT("RTSmachine.Audio");
constexpr const TCHAR* Names[]={TEXT("Combat"),TEXT("Support"),TEXT("Construction"),TEXT("Master")};
}

FString URTSAudioDefinition::ValidateAudio() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*AudioId)) || Cue>ERTSVisualCue::Complete ||
        Channel>ERTSAudioChannel::Construction) return TEXT("Invalid audio ID, trigger or channel");
    if (!Clip || Clip->NumChannels!=1 || Clip->bLooping || !FMath::IsFinite(Clip->GetDuration()) ||
        Clip->GetDuration()<=0.f || Clip->GetDuration()>10.f)
        return TEXT("Choose a non-looping mono Sound Wave up to ten seconds long");
    if (!FMath::IsFinite(Gain) || Gain<=0.f || Gain>1.f || !FMath::IsFinite(InnerCm) ||
        !FMath::IsFinite(OuterCm) || InnerCm<0.f || OuterCm<=InnerCm || OuterCm>100000.f)
        return TEXT("Expected positive gain up to one and increasing attenuation distances");
    return {};
}

void FRTSAudioMix::Load()
{
    for (int32 I=0;I<=Master;++I)
    {
        const FString Key=RTSAudioSettings::Names[I];
        int32 Value=100;
        if (GConfig->GetInt(*RTSPackage::Section(RTSAudioSettings::Section),*(Key+TEXT("Volume")),Value,GGameUserSettingsIni))
            Volume[I]=FMath::Clamp(Value,0,100);
        GConfig->GetBool(*RTSPackage::Section(RTSAudioSettings::Section),*(Key+TEXT("Muted")),Muted[I],GGameUserSettingsIni);
    }
}

bool FRTSAudioMix::Set(const FString& Channel,int32 Value,bool Mute,bool Save)
{
    if (Value<0 || Value>(Mute ? 1 : 100)) return false;
    for (int32 I=0;I<=Master;++I)
    {
        const FString Key=RTSAudioSettings::Names[I];
        if (!Channel.Equals(Key,ESearchCase::IgnoreCase)) continue;
        if (Mute) Muted[I]=Value!=0;
        else Volume[I]=Value;
        if (Save)
        {
            if (Mute) GConfig->SetBool(*RTSPackage::Section(RTSAudioSettings::Section),*(Key+TEXT("Muted")),Muted[I],GGameUserSettingsIni);
            else GConfig->SetInt(*RTSPackage::Section(RTSAudioSettings::Section),*(Key+TEXT("Volume")),Value,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        return true;
    }
    return false;
}

float FRTSAudioMix::Level(ERTSAudioChannel Channel) const
{
    const int32 I=int32(Channel);
    return I>=Master || Muted[Master] || Muted[I] ? 0.f : Volume[Master]*Volume[I]/10000.f;
}

FString FRTSAudioMix::Describe() const
{
    FString Result=TEXT("Audio mix");
    for (int32 I=0;I<=Master;++I)
        Result+=FString::Printf(TEXT(" %s=%d%s"),RTSAudioSettings::Names[I],Volume[I],Muted[I] ? TEXT("(muted)") : TEXT(""));
    return Result;
}

void URTSPresentationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    UE_LOG(LogTemp,Verbose,TEXT("RTS presentation lifecycle=started"));
    Mix.Load();
}

void ARTSVisuals::StopAudio(uint64 Subject)
{
    for (int32 I=Voices.Num()-1;I>=0;--I)
    {
        const auto& Voice=Voices[I];
        if (Subject && Voice.Subject!=Subject && Voice.Component.IsValid()) continue;
        if (auto* Component=Voice.Component.Get()) Component->Stop();
        Voices.RemoveAtSwap(I);
    }
}

void ARTSVisuals::UpdateMix()
{
    for (int32 I=Voices.Num()-1;I>=0;--I)
    {
        const auto& Voice=Voices[I];
        auto* Component=Voice.Component.Get();
        const float Level=Presentation->Mix.Level(Voice.Channel)*Voice.Gain;
        if (Component && Component->IsPlaying() && Level>0.f)
            Component->SetVolumeMultiplier(Level);
        else
        {
            if (Component) Component->Stop();
            Voices.RemoveAtSwap(I);
        }
    }
}

void ARTSVisuals::PlayCue(uint64 Id,ERTSVisualCue Cue,const FVector& Origin)
{
    const auto* Sound=Presentation->Sound(Cue);
    if (!Sound || IsHidden() || GetNetMode()==NM_DedicatedServer) return;
    const float Level=Sound->Gain*Presentation->Mix.Level(Sound->Channel);
    if (Level<=0.f) return;
    // Count eligible reports even with -NoSound. Device playback is tracked separately.
    ++Routed[int32(Cue)];
    if (!GetWorld()->AllowAudioPlayback() || !GetWorld()->GetAudioDeviceRaw()) return;
    Voices.RemoveAllSwap([](const FVoice& V){ return !V.Component.IsValid() || !V.Component->IsPlaying(); });
    if (Voices.Num()>=32) return;
    FSoundAttenuationSettings Settings;
    Settings.bAttenuate=true;
    Settings.bSpatialize=true;
    Settings.AttenuationShape=EAttenuationShape::Sphere;
    Settings.AttenuationShapeExtents=FVector(Sound->InnerCm,0,0);
    Settings.FalloffDistance=Sound->OuterCm-Sound->InnerCm;
    Settings.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
    auto* Component=NewObject<UAudioComponent>(this);
    Component->SetAutoActivate(false);
    Component->bAutoDestroy=true;
    Component->bAllowSpatialization=true;
    Component->SetSound(Sound->Clip);
    Component->SetVolumeMultiplier(Level);
    Component->AdjustAttenuation(Settings);
    Component->SetWorldLocation(Origin);
    Component->RegisterComponent();
    Component->Play();
    if (!Component->IsPlaying())
    {
        if (IsValid(Component)) Component->DestroyComponent();
        return;
    }
    ++StartedVoices;
    Voices.Add(FVoice{Id,Sound->Channel,Sound->Gain,Component});
}

FString ARTSVisuals::AudioStatus() const
{
    int32 Active=0;
    for (const auto& V:Voices)
        if (V.Component.IsValid() && V.Component->IsPlaying()) ++Active;
    return FString::Printf(TEXT("Audio routed fire=%llu impact=%llu heal=%llu complete=%llu started=%llu active=%d"),
        (unsigned long long)Routed[0],(unsigned long long)Routed[1],(unsigned long long)Routed[2],
        (unsigned long long)Routed[3],(unsigned long long)StartedVoices,Active);
}

void ARTSCommander::RTSAudio()
{
    if (!IsLocalController()) return;
    if (const auto* System=GetWorld()->GetSubsystem<URTSPresentationSubsystem>())
        SpatialMessage(System->Mix.Describe());
    const auto* View=ReplayMeshes ? ReplayMeshes.Get() : LocalMeshes();
    if (View) SpatialMessage(View->AudioStatus());
}

void ARTSCommander::ChangeMix(const FString& Channel,int32 Value,bool Mute)
{
    if (!IsLocalController()) return;
    auto* System=GetWorld()->GetSubsystem<URTSPresentationSubsystem>();
    if (!System || !System->Mix.Set(Channel,Value,Mute,true))
        return SpatialMessage(TEXT("Use Master, Combat, Support or Construction and volume 0-100 or mute 0/1"));
    System->MixChanged.Broadcast();
    RTSAudio();
}

void ARTSCommander::RTSMute(const FString& Channel,int32 Muted) { ChangeMix(Channel,Muted,true); }
void ARTSCommander::RTSVolume(const FString& Channel,int32 Percent) { ChangeMix(Channel,Percent,false); }
