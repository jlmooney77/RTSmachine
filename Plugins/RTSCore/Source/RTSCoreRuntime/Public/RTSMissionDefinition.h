#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSMission.h"
#include "RTSMissionDefinition.generated.h"

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMissionSlot
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Player")
    FString SlotId;
    UPROPERTY(EditAnywhere,Category="Player")
    FString StarterId;
    UPROPERTY(EditAnywhere,Category="Player")
    int32 TypeKey=1;
    UPROPERTY(EditAnywhere,Category="Player")
    FVector Position=FVector::ZeroVector;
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

    rts::MissionDefinition ToMission() const;
};
