#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSAnimation.generated.h"

UENUM(BlueprintType)
enum class ERTSMotion : uint8 { Idle, Move, Harvest, Produce, Build, Fire, Hit };

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMotionClip
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Motion")
    ERTSMotion State=ERTSMotion::Idle;
    UPROPERTY(EditAnywhere,Category="Motion",meta=(ClampMin="2",ClampMax="1200"))
    int32 DurationTicks=12;
    UPROPERTY(EditAnywhere,Category="Motion")
    FVector TravelCm=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Motion")
    FRotator Rotation=FRotator::ZeroRotator;

    FTransform Sample(uint64 Age) const;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSAnimationProfile : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Animation",AssetRegistrySearchable)
    FString AnimationId;
    UPROPERTY(EditAnywhere,Category="Animation")
    TArray<FRTSMotionClip> Clips;

    FString ValidateAnimation() const;
    const FRTSMotionClip* Find(ERTSMotion State) const;
};
