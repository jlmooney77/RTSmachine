#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSHUDDefinition.generated.h"

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSInterfaceOrder
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="HUD")
    FString Verb;
    UPROPERTY(EditAnywhere,Category="HUD")
    FText Caption;
    UPROPERTY(EditAnywhere,Category="HUD")
    FText Help;
};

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
    UPROPERTY(EditAnywhere,Category="HUD")
    bool bDynamic=false;
    UPROPERTY(EditAnywhere,Category="HUD",meta=(TitleProperty="Verb"))
    TArray<FRTSInterfaceOrder> Controls;
    FString ValidateHUD() const;
};
