#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RTSThemeDefinition.h"
#include "RTSAudioDefinition.h"
#include "RTSHUDDefinition.h"
#include "RTSTacticalMapDefinition.h"
#include "RTSPresentationSubsystem.generated.h"

class UStaticMesh;
struct FStreamableHandle;

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSPresentationStyle
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere,Category="Presentation",meta=(ClampMin="1"))
    int32 TypeKey=1;
    UPROPERTY(EditAnywhere,Category="Presentation")
    TSoftObjectPtr<UStaticMesh> Mesh;
    UPROPERTY(EditAnywhere,Category="Presentation",meta=(ClampMin="0.01",ClampMax="100"))
    double Scale=1.;
    // Resolved theme options. Direct profile meshes keep their authored pivot and materials.
    bool bTeamTint=false;
    bool bAlignToGround=false;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSPresentationProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere,Category="Presentation",meta=(TitleProperty="TypeKey"))
    TArray<FRTSPresentationStyle> Overrides;

    UPROPERTY(EditAnywhere,Category="Presentation")
    TArray<TObjectPtr<URTSEffectDefinition>> Effects;

    UPROPERTY(EditAnywhere,Category="Presentation")
    TArray<TObjectPtr<URTSAudioDefinition>> Audio;

    UPROPERTY(EditAnywhere,Category="Presentation")
    TObjectPtr<URTSHUDDefinition> CommandHUD;
    UPROPERTY(EditAnywhere,Category="Presentation")
    TObjectPtr<URTSTacticalMapDefinition> TacticalMap;

    FString Validate() const;
};

// Shared by the independent live, restored and replay presenters in one world.
UCLASS()
class RTSCORERUNTIME_API URTSPresentationSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Deinitialize() override;
    void ApplyGame(const FString& GameId);
    void ApplyProfile(const FRTSPresentationProfile& Profile,const URTSThemeDefinition* Theme=nullptr,
        const URTSAssetLibrary* Library=nullptr);
    const URTSEffectDefinition* Effect(ERTSVisualCue Cue) const { return Cues.FindRef(Cue); }
    bool HasCues() const { return !Cues.IsEmpty() || !Sounds.IsEmpty(); }
    const URTSAudioDefinition* Sound(ERTSVisualCue Cue) const { return Sounds.FindRef(Cue); }
    UPROPERTY(Transient)
    TObjectPtr<URTSHUDDefinition> CommandHUD;
    UPROPERTY(Transient)
    TObjectPtr<URTSTacticalMapDefinition> TacticalMap;
    FRTSAudioMix Mix;
    DECLARE_MULTICAST_DELEGATE(FMixChanged);
    FMixChanged MixChanged;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    FLinearColor Ink(int32 Index) const;
    UObject* RequestAsset(const FString& Id,ERTSAssetKind Kind);
    DECLARE_MULTICAST_DELEGATE_OneParam(FAssetReady,const FSoftObjectPath&);
    FAssetReady AssetReady;
    const FRTSPresentationStyle* FindStyle(int32 Key) const { return Styles.Find(Key); }
    void RequestMesh(const TSoftObjectPtr<UStaticMesh>& Mesh);
    DECLARE_MULTICAST_DELEGATE_OneParam(FChanged,const FSoftObjectPath&);
    FChanged Changed;
private:
    UPROPERTY(Transient)
    TMap<ERTSVisualCue,TObjectPtr<URTSEffectDefinition>> Cues;
    UPROPERTY(Transient)
    TMap<ERTSVisualCue,TObjectPtr<URTSAudioDefinition>> Sounds;
    TArray<FLinearColor> Palette;
    TMap<FString,FRTSLibraryAsset> Assets;
    void RequestPath(const FSoftObjectPath& Path);
    TMap<int32,FRTSPresentationStyle> Styles;
    TMap<FSoftObjectPath,TSharedPtr<FStreamableHandle>> Loads;
    void Loaded(FSoftObjectPath Path);
};
