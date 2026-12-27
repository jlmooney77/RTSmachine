#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSMission.h"
#include "RTSMissionDefinition.generated.h"

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionPlacement
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Placement")
    FString EntityId;
    UPROPERTY(EditAnywhere,Category="Placement")
    int32 TypeKey=1;
    UPROPERTY(EditAnywhere,Category="Placement")
    FVector Position=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Placement",meta=(ClampMin="0"))
    int32 DepositStock=0;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionSlot
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Player")
    FString SlotId;
    UPROPERTY(EditAnywhere,Category="Player")
    FString StarterId;
    UPROPERTY(EditAnywhere,Category="Roster")
    bool bPassive=false;
    UPROPERTY(EditAnywhere,Category="Roster")
    FVector CameraHome=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Roster")
    TMap<int32,int32> StartingResources;
    UPROPERTY(EditAnywhere,Category="Roster")
    TArray<FRTSMissionPlacement> AdditionalEntities;
    UPROPERTY(EditAnywhere,Category="Player")
    int32 TypeKey=1;
    UPROPERTY(EditAnywhere,Category="Player")
    FVector Position=FVector::ZeroVector;
};

UENUM(BlueprintType)
enum class ERTSMissionKind : uint8 { Boolean, Integer, Fixed, Name, Entity, Player };
UENUM(BlueprintType)
enum class ERTSAudience : uint8 { Everyone, SlotOwner, ServerOnly };

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSStateField
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Id;
    UPROPERTY(EditAnywhere,Category="Mission")
    ERTSAudience Visibility=ERTSAudience::Everyone;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString SlotId;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionVariable : public FRTSStateField
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    ERTSMissionKind Kind=ERTSMissionKind::Integer;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString InitialValue=TEXT("0");
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionTimer : public FRTSStateField
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission",meta=(ClampMin="1"))
    int32 DurationTicks=20;
    UPROPERTY(EditAnywhere,Category="Mission")
    bool bRepeat=false;
    UPROPERTY(EditAnywhere,Category="Mission")
    bool bAutoStart=false;
};

UENUM(BlueprintType)
enum class ERTSObjectiveKind : uint8 { Deliver, Construct, Produce };

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionObjective
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Id;
    UPROPERTY(EditAnywhere,Category="Mission")
    FText Title;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString SlotId;
    UPROPERTY(EditAnywhere,Category="Mission")
    ERTSObjectiveKind Kind=ERTSObjectiveKind::Deliver;
    UPROPERTY(EditAnywhere,Category="Mission",meta=(ClampMin="1"))
    int32 TargetKey=1;
    UPROPERTY(EditAnywhere,Category="Mission",meta=(ClampMin="1"))
    int32 TargetCount=1;
    UPROPERTY(EditAnywhere,Category="Mission",meta=(ClampMin="0"))
    int32 TimeLimitTicks=0;
    UPROPERTY(EditAnywhere,Category="Mission")
    bool bOptional=false;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FString> Prerequisites;
    UPROPERTY(EditAnywhere,Category="Mission")
    ERTSAudience Visibility=ERTSAudience::Everyone;
    UPROPERTY(EditAnywhere,Category="Mission")
    bool bShowMarker=false;
    UPROPERTY(EditAnywhere,Category="Mission",meta=(EditCondition="bShowMarker"))
    FVector MarkerPosition=FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionRegion
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Id;
    UPROPERTY(EditAnywhere,Category="Mission")
    FVector Lower=FVector(-100,-100,-100);
    UPROPERTY(EditAnywhere,Category="Mission")
    FVector Upper=FVector(100,100,100);
    // Empty matches every slot. Both filters apply when specified.
    UPROPERTY(EditAnywhere,Category="Mission")
    FString SlotId;
    // Zero matches every entity type.
    UPROPERTY(EditAnywhere,Category="Mission",meta=(ClampMin="0"))
    int32 TypeKey=0;
    // Optional integer variable. The marker inherits its visibility.
    UPROPERTY(EditAnywhere,Category="Mission")
    FString MarkerVariable;
    UPROPERTY(EditAnywhere,Category="Mission")
    int32 MarkerValue=0;
};

UENUM(BlueprintType)
enum class ERTSTriggerEvent : uint8 { Start, Enter, Exit, Completed, Failed, Expired };
UENUM(BlueprintType)
enum class ERTSTriggerCompare : uint8 { Equal, NotEqual, AtLeast, AtMost };
UENUM(BlueprintType)
enum class ERTSTriggerOp : uint8 { Set, Add, StartTimer, StopTimer, ResetTimer, SpawnGroup, Move, QueueMove, Stop, AdjustResource, Notify, Attack };

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSTriggerCondition
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Variable;
    UPROPERTY(EditAnywhere,Category="Mission")
    ERTSTriggerCompare Comparison=ERTSTriggerCompare::Equal;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Value;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSTriggerAction
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    ERTSTriggerOp Operation=ERTSTriggerOp::Set;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Target;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Value;
    UPROPERTY(EditAnywhere,Category="Mission")
    FVector Destination=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Mission")
    int32 ResourceKey=0;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSGroupMember
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    int32 TypeKey=1;
    UPROPERTY(EditAnywhere,Category="Mission")
    FVector Position=FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionGroup
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Id;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString SlotId;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSGroupMember> Members;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionTrigger
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Id;
    UPROPERTY(EditAnywhere,Category="Mission")
    ERTSTriggerEvent Event=ERTSTriggerEvent::Start;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString SourceId;
    UPROPERTY(EditAnywhere,Category="Mission")
    bool bOnce=true;
    UPROPERTY(EditAnywhere,Category="Mission",meta=(ClampMin="0"))
    int32 DelayTicks=0;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSTriggerCondition> Conditions;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSTriggerAction> Actions;
};

UENUM(BlueprintType)
enum class ERTSOutcomeWhen : uint8 { VariableEquals, TimerExpired, ObjectiveCompleted, ObjectiveFailed,
    AllRequiredCompleted, AnyRequiredFailed, EntityLost };

UENUM(BlueprintType)
enum class ERTSMissionResult : uint8 { Victory, Defeat, Draw };

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSOutcomeRule
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Id;
    UPROPERTY(EditAnywhere,Category="Mission")
    int32 Priority=0;
    UPROPERTY(EditAnywhere,Category="Mission")
    ERTSOutcomeWhen When=ERTSOutcomeWhen::VariableEquals;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString SourceId;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString Value;
    UPROPERTY(EditAnywhere,Category="Mission")
    ERTSMissionResult Result=ERTSMissionResult::Victory;
    UPROPERTY(EditAnywhere,Category="Mission")
    FString WinnerSlot;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSMissionDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,AssetRegistrySearchable,Category="Mission")
    FString MissionId;
    UPROPERTY(EditAnywhere,Category="Mission")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Mission")
    FText DisplayName;
    UPROPERTY(EditAnywhere,Category="Mission")
    FText Description;
    UPROPERTY(EditAnywhere,Category="Mission")
    TSoftObjectPtr<UWorld> Level;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSMissionSlot> PlayerSlots;
    UPROPERTY(EditAnywhere,Category="Mission")
    bool bHeadquartersMatch=false;
    UPROPERTY(EditAnywhere,Category="Mission")
    bool bAllowObservers=true;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSMissionVariable> Variables;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSMissionTimer> Timers;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSMissionObjective> Objectives;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSMissionRegion> Regions;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSMissionTrigger> Triggers;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSMissionGroup> Groups;
    UPROPERTY(EditAnywhere,Category="Mission")
    TArray<FRTSOutcomeRule> Outcomes;

    rts::MissionDefinition ToMission() const;
};
