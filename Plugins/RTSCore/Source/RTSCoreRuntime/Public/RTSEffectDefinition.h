#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSEffectDefinition.generated.h"

UENUM(BlueprintType)
enum class ERTSVisualCue : uint8 { Fire, Impact, Heal, Complete };

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSEffectDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Effect",AssetRegistrySearchable)
    FString EffectId;
    UPROPERTY(EditAnywhere,Category="Effect")
    ERTSVisualCue Cue=ERTSVisualCue::Impact;
    UPROPERTY(EditAnywhere,Category="Effect")
    FLinearColor Color=FLinearColor(1.f,.3f,.06f);
    UPROPERTY(EditAnywhere,Category="Effect",meta=(ClampMin="1",ClampMax="120"))
    int32 DurationTicks=10;
    UPROPERTY(EditAnywhere,Category="Effect",meta=(ClampMin="3",ClampMax="24"))
    int32 Rays=12;
    UPROPERTY(EditAnywhere,Category="Effect",meta=(ClampMin="10",ClampMax="500"))
    double RadiusCm=140.;
    UPROPERTY(EditAnywhere,Category="Effect",meta=(ClampMin="0",ClampMax="500"))
    double RiseCm=60.;
    FString ValidateEffect() const;
};
