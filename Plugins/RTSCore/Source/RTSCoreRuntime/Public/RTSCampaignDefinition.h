#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RTSCampaign.h"
#include "RTSCampaignDefinition.generated.h"

namespace rts { struct MissionDefinition; }

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSCampaignLink
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Campaign")
    FString SourceMission;
    UPROPERTY(EditAnywhere,Category="Campaign")
    FString OutcomeRule;
    UPROPERTY(EditAnywhere,Category="Campaign")
    FString TargetMission;
    UPROPERTY(EditAnywhere,Category="Decision")
    FString ChoiceId{};
    UPROPERTY(EditAnywhere,Category="Decision")
    FString ChoiceLabel{};
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSCinematicShot
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="0.25",ClampMax="30"))
    double Seconds=2;
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="-180",ClampMax="180"))
    double Yaw=0;
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="-85",ClampMax="-10"))
    double Pitch=-40;
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="300",ClampMax="12000"))
    double Distance=3000;
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="25",ClampMax="110"))
    double FieldOfView=60;
    rts::CameraShot ToShot() const { return {Seconds,Yaw,Pitch,Distance,FieldOfView}; }
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSDialogueCue
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Dialogue",meta=(ClampMin="0",ClampMax="60"))
    double StartSeconds=0;
    UPROPERTY(EditAnywhere,Category="Dialogue",meta=(ClampMin="0",ClampMax="60"))
    double EndSeconds=3;
    UPROPERTY(EditAnywhere,Category="Dialogue")
    FString Speaker;
    UPROPERTY(EditAnywhere,Category="Dialogue")
    FString Line;

    rts::DialogueCue ToCue() const
    {
        return {StartSeconds,EndSeconds,TCHAR_TO_UTF8(*Speaker),TCHAR_TO_UTF8(*Line)};
    }
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSOpeningCamera
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Camera")
    FString Mission;
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="0.25",ClampMax="30"))
    double Seconds=4;
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="-180",ClampMax="180"))
    double Yaw=0;
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="-85",ClampMax="-10"))
    double Pitch=-40;
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="300",ClampMax="12000"))
    double Distance=3000;
    UPROPERTY(EditAnywhere,Category="Camera",meta=(ClampMin="25",ClampMax="110"))
    double FieldOfView=60;
    UPROPERTY(EditAnywhere,Category="Camera")
    TArray<FRTSCinematicShot> FollowUpShots;
    // Optional /Game/Cinematics asset name. The authored shots remain the fallback.
    UPROPERTY(EditAnywhere,Category="Camera")
    FString LevelSequenceId;
    UPROPERTY(EditAnywhere,Category="Dialogue",meta=(TitleProperty="Speaker"))
    TArray<FRTSDialogueCue> Dialogue;
    UPROPERTY(EditAnywhere,Category="Cinematics")
    bool bSharedPlayback=false;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionBrief
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Briefing")
    FString Mission;
    UPROPERTY(EditAnywhere,Category="Briefing")
    FString Title;
    UPROPERTY(EditAnywhere,Category="Briefing")
    FString Orders;
    UPROPERTY(EditAnywhere,Category="Debrief")
    FString Victory;
    UPROPERTY(EditAnywhere,Category="Debrief")
    FString Defeat;
    UPROPERTY(EditAnywhere,Category="Debrief")
    FString Draw=TEXT("Neither side secured the objective.");
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSCampaignResource
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Resource")
    int32 Key=3;
    UPROPERTY(EditAnywhere,Category="Resource")
    FString Label;
    UPROPERTY(EditAnywhere,Category="Resource")
    int32 Initial=0;
    UPROPERTY(EditAnywhere,Category="Resource")
    int32 Limit=100;
    UPROPERTY(EditAnywhere,Category="Resource")
    int32 CarryLimit=10;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSCampaignDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Campaign")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Campaign",meta=(ClampMin="1"))
    int32 ProgressRevision=1;
    UPROPERTY(EditAnywhere,Category="Carryover",meta=(ClampMin="0",ClampMax="2000"))
    int32 MetalCarryLimit=0;
    UPROPERTY(EditAnywhere,Category="Carryover",meta=(ClampMin="0",ClampMax="1000"))
    int32 EnergyCarryLimit=0;
    UPROPERTY(EditAnywhere,Category="Carryover",meta=(TitleProperty="Label"))
    TArray<FRTSCampaignResource> AdditionalResources;
    UPROPERTY(EditAnywhere,Category="Campaign",AssetRegistrySearchable)
    FString CampaignId;
    UPROPERTY(EditAnywhere,Category="Campaign")
    FText DisplayName;
    UPROPERTY(EditAnywhere,Category="Campaign",meta=(MultiLine="true"))
    FText Description;
    UPROPERTY(EditAnywhere,Category="Campaign")
    FString StartingMission;
    UPROPERTY(EditAnywhere,Category="Campaign")
    TArray<FString> Missions;
    UPROPERTY(EditAnywhere,Category="Campaign")
    TArray<FRTSCampaignLink> Links;

    UPROPERTY(EditAnywhere,Category="Cinematics")
    TArray<FRTSOpeningCamera> OpeningCameras;

    UPROPERTY(EditAnywhere,Category="Campaign",meta=(TitleProperty="Mission"))
    TArray<FRTSMissionBrief> Briefings;

    rts::CampaignDefinition ToCampaign() const;
    FString BuildRuntime(rts::CampaignRuntime& Candidate,rts::MissionDefinition* Entry=nullptr) const;
};

UCLASS()
class RTSCORERUNTIME_API URTSCampaignSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
    friend class ARTSMatch;
    friend class ARTSCommander;
    rts::CampaignRuntime Session;
    TOptional<rts::CampaignRuntime> Traveling;
public:
    const rts::CampaignRuntime& GetCampaign() const { return Session; }
    virtual void Deinitialize() override;
};
