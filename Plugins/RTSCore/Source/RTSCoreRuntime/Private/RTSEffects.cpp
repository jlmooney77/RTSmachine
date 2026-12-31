#include "RTSEffectDefinition.h"
#include "RTSVisuals.h"
#include "RTSMatch.h"
#include "Materials/MaterialInstanceDynamic.h"

FString URTSEffectDefinition::ValidateEffect() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*EffectId)) || Cue>ERTSVisualCue::Complete ||
        DurationTicks<1 || DurationTicks>120 || Rays<3 || Rays>24 ||
        !FMath::IsFinite(RadiusCm) || RadiusCm<10. || RadiusCm>500. ||
        !FMath::IsFinite(RiseCm) || RiseCm<0. || RiseCm>500.)
        return TEXT("Invalid effect ID, trigger, lifetime, ray count or size");
    if (!FMath::IsFinite(Color.R) || !FMath::IsFinite(Color.G) || !FMath::IsFinite(Color.B) || Color.A!=1.f || Color.R<0 || Color.G<0 || Color.B<0 ||
        Color.GetMax()>4.f || Color.R+Color.G+Color.B<=0.f)
        return TEXT("Use a visible opaque effect color with RGB channels from 0 to 4");
    return {};
}

void ARTSVisuals::DropBurst(int32 Index)
{
    const auto& Burst=Bursts[Index];
    for (const auto Handle:Burst.Handles) Burst.Batch->RemoveInstanceById(Handle);
    Bursts.RemoveAtSwap(Index);
}

void ARTSVisuals::ClearEffects(uint64 Subject)
{
    StopAudio(Subject);
    if (Subject) Observations.Remove(Subject);
    else Observations.Reset();
    for (int32 I=Bursts.Num()-1;I>=0;--I)
        if (!Subject || Bursts[I].Subject==Subject) DropBurst(I);
}

void ARTSVisuals::Observe(uint64 Id,const rts::Entity& Unit,const FTransform& Pose)
{
    const FObservation Current{Unit.owner,Unit.key,Unit.health,Unit.discontinuity,Unit.nextFire,
        Unit.site.required>0 && Unit.site.done<Unit.site.required};
    if (const auto* Last=Observations.Find(Id))
    {
        if (Last->Owner!=Current.Owner || Last->Key!=Current.Key || Last->Epoch!=Current.Epoch)
            ClearEffects(Id);
        else
        {
            const FVector Center=Pose.GetLocation();
            if (Current.NextFire>Last->NextFire)
                Emit(Id,ERTSVisualCue::Fire,Center+Pose.GetRotation().GetForwardVector()*95.);
            if (Current.Health<Last->Health) Emit(Id,ERTSVisualCue::Impact,Center);
            if (Current.Health>Last->Health) Emit(Id,ERTSVisualCue::Heal,Center);
            if (Last->Building && Unit.site.complete() && Unit.site.done==Unit.site.required) Emit(Id,ERTSVisualCue::Complete,Center);
        }
    }
    Observations.Add(Id,Current);
}

void ARTSVisuals::Emit(uint64 Id,ERTSVisualCue Cue,const FVector& Origin)
{
    PlayCue(Id,Cue,Origin);
    const auto* Style=Presentation->Effect(Cue);
    if (!EffectsEnabled || !Style || !Cube || !Tint || Bursts.Num()>=128) return;
    // Negative palette slots below -1 isolate the effect material from model batches.
    auto* Batch=BatchFor(Cube,-2-int32(Cue));
    auto* Material=Cast<UMaterialInstanceDynamic>(Batch->GetMaterial(0));
    if (!Material)
    {
        Material=UMaterialInstanceDynamic::Create(Tint,Batch);
        Batch->SetMaterial(0,Material);
    }
    Material->SetVectorParameterValue(TEXT("Color"),Style->Color);
    auto& Burst=Bursts.Add_GetRef(FBurst{Id,AnimationTick,Cue,Origin,Batch,{}});
    UpdateBurst(Burst,*Style);
}

void ARTSVisuals::UpdateBurst(FBurst& Burst,const URTSEffectDefinition& Style)
{
    const double T=double(AnimationTick-Burst.Start)/Style.DurationTicks;
    const double Remaining=1.-T;
    const bool Ring=Burst.Cue==ERTSVisualCue::Complete || Burst.Cue==ERTSVisualCue::Heal;
    const double Radius=Style.RadiusCm*(1.-.72*Remaining*Remaining);
    const bool Create=Burst.Handles.IsEmpty();
    for (int32 I=0;I<Style.Rays;++I)
    {
        const double Angle=2.*UE_DOUBLE_PI*I/Style.Rays+(Ring ? .45*T : 0.);
        const FVector Radial(FMath::Cos(Angle),FMath::Sin(Angle),0.);
        const double Lift=Ring ? Style.RiseCm*T : Style.RiseCm*4.*T*Remaining;
        const double Height=(Ring ? 15. : 90.)+Lift*(I%2 ? 1. : .75);
        const FVector Point=Burst.Origin+Radial*Radius+FVector(0.,0.,Height);
        const double Length=Ring ? Radius*5./Style.Rays : Style.RadiusCm*(I%2 ? .46 : .29);
        const FVector Scale(Length*Remaining/100.,.095*Remaining,.12*Remaining);
        const FTransform Part(FQuat(FVector::UpVector,Angle+(Ring ? UE_DOUBLE_PI*.5 : 0.)),Point,Scale);
        if (Create) Burst.Handles.Add(Burst.Batch->AddInstanceById(Part,true));
        else Burst.Batch->UpdateInstanceTransformById(Burst.Handles[I],Part,true,true);
    }
}

void ARTSVisuals::AdvanceEffects()
{
    for (int32 I=Bursts.Num()-1;I>=0;--I)
    {
        auto& Burst=Bursts[I];
        const auto* Style=Presentation.IsValid() ? Presentation->Effect(Burst.Cue) : nullptr;
        if (!Style || AnimationTick-Burst.Start>=uint64(Style->DurationTicks) ||
            Burst.Handles.Num()!=Style->Rays) DropBurst(I);
        else UpdateBurst(Burst,*Style);
    }
}

void ARTSVisuals::EnableEffects(bool Enabled)
{
    if (EffectsEnabled==Enabled) return;
    EffectsEnabled=Enabled;
    while (!Bursts.IsEmpty()) DropBurst(Bursts.Num()-1);
}

FString ARTSVisuals::EffectStatus() const
{
    int32 Counts[4]={};
    for (const auto& Burst:Bursts) ++Counts[int32(Burst.Cue)];
    return FString::Printf(TEXT("Effects enabled=%d active=%d fire=%d impact=%d heal=%d complete=%d"),
        int32(EffectsEnabled),Bursts.Num(),Counts[0],Counts[1],Counts[2],Counts[3]);
}

void ARTSCommander::RTSEffectStats()
{
    if (!IsLocalController()) return;
    const auto* View=ReplayMeshes ? ReplayMeshes.Get() : LocalMeshes();
    SpatialMessage(View ? View->EffectStatus() : FString(TEXT("Effects unavailable")));
}

void ARTSCommander::RTSEffects(int32 Enabled)
{
    if (!IsLocalController()) return;
    auto* View=ReplayMeshes ? ReplayMeshes.Get() : LocalMeshes();
    if (!View || (Enabled!=0 && Enabled!=1)) return SpatialMessage(TEXT("Use RTSEffects 0 or 1 with an active view"));
    View->EnableEffects(Enabled!=0);
    RTSEffectStats();
}
