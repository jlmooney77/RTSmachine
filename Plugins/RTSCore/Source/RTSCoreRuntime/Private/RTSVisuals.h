#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "RTSModel.h"
#include "RTSAnimation.h"
#include "RTSPresentationSubsystem.h"
#include "RTSVisuals.generated.h"

class URTSEntityDefinition;

// One local presenter owns all mesh batches for this match.
UCLASS(Transient, NotBlueprintable)
class ARTSVisuals : public AActor
{
    GENERATED_BODY()
public:
    ARTSVisuals();
    virtual void PostActorCreated() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    enum class EChange { Added, Updated, Removed };
    DECLARE_MULTICAST_DELEGATE_TwoParams(FChanged,rts::Id,EChange);
    FChanged Changed;
    void Configure(const URTSEntityDefinition& Type);
    void Sync(rts::Id Id, const rts::Entity* Entity, int32 LocalPlayer);
    void SetAnimationTick(uint64 Tick,bool Reset=false);
    void AdvanceRemote(double Ticks);
    void EnableAnimations(bool Enabled);
    void EnableEffects(bool Enabled);
    FString EffectStatus() const;
    FString AudioStatus() const;
    void StopAudio(uint64 Subject=0);
    FString AnimationStatus(uint64 Id) const;
    bool HitParts(rts::Id Id,const FVector& Origin,const FVector& Direction,double& Closest) const;
    int32 Count() const { return Entries.Num(); }
    int32 InstanceCount() const;
    double LabelRadius(int32 Key) const;
private:
    struct FVoice
    {
        uint64 Subject;
        ERTSAudioChannel Channel;
        float Gain;
        TWeakObjectPtr<class UAudioComponent> Component;
    };
    TArray<FVoice> Voices;
    uint64 Routed[4]={};
    uint64 StartedVoices=0;
    void UpdateMix();
    void PlayCue(uint64 Id,ERTSVisualCue Cue,const FVector& Origin);
    // Store only the last permitted report. No references to combat targets.
    struct FObservation
    {
        int32 Owner,Key,Health;
        uint64 Epoch,NextFire;
        bool Building;
    };
    struct FBurst
    {
        uint64 Subject,Start;
        ERTSVisualCue Cue;
        FVector Origin;
        UInstancedStaticMeshComponent* Batch;
        TArray<FPrimitiveInstanceId> Handles;
    };
    TMap<uint64,FObservation> Observations;
    TArray<FBurst> Bursts;
    bool EffectsEnabled=true;
    void ClearEffects(uint64 Subject=0);
    void Observe(uint64 Id,const rts::Entity& Unit,const FTransform& Pose);
    void Emit(uint64 Id,ERTSVisualCue Cue,const FVector& Origin);
    void UpdateBurst(FBurst& Burst,const URTSEffectDefinition& Style);
    void AdvanceEffects();
    void DropBurst(int32 Index);
    struct FMotion
    {
        int32 Health=0;
        uint64 NextFire=0,Discontinuity=0,Start=0,MovingUntil=0;
        ERTSMotion State=ERTSMotion::Idle;
        ERTSMotion Activity=ERTSMotion::Idle;
        FTransform Offset=FTransform::Identity;
    };
    UPROPERTY(Transient)
    TMap<int32,TObjectPtr<URTSAnimationProfile>> Profiles;
    TMap<uint64,FMotion> Tracks;
    uint64 AnimationTick=0;
    double RemoteFraction=0.;
    bool AnimationsEnabled=true;
    void SampleMotion(FMotion& Track,const URTSAnimationProfile& Profile);
    struct FPart
    {
        UInstancedStaticMeshComponent* Batch;
        FPrimitiveInstanceId Handle;
        FTransform Local;
        bool Body;
    };
    struct FPose
    {
        int32 Key;
        bool Local;
        bool Storage;
        bool Deposit;
        FTransform Transform;
    };
    TWeakObjectPtr<URTSPresentationSubsystem> Presentation;
    TMap<int32,FRTSPresentationStyle> Styles;
    TMap<uint64,FPose> Poses;
    UStaticMesh* Resolve(int32 Key,double& Scale) const;
    void Refresh(const FSoftObjectPath& Path);
    void RemoveParts(rts::Id Id);
    void Render(rts::Id Id,const FPose& Frame);
    TMap<uint64,TArray<FPart>> Entries;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> Batches;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Cube;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> Tint;
    UInstancedStaticMeshComponent* BatchFor(UStaticMesh* Mesh,int32 Palette);
    TMap<TPair<UStaticMesh*,int32>,UInstancedStaticMeshComponent*> Lookup;
};
