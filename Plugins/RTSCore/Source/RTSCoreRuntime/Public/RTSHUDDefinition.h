#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSHUDDefinition.generated.h"

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSHUDDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="HUD",AssetRegistrySearchable)
    FString HudId;
    UPROPERTY(EditAnywhere,Category="HUD")
    FLinearColor Accent=FLinearColor(.13f,.88f,.71f);
    UPROPERTY(EditAnywhere,Category="HUD")
    bool bCompact=false;
    UPROPERTY(EditAnywhere,Category="HUD")
    bool bWorldHealth=true;
    UPROPERTY(EditAnywhere,Category="HUD",meta=(ClampMin="1"))
    int32 ConstructionKey=4;
    FString ValidateHUD() const;
};
