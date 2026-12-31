#pragma once
#include "Engine/DataAsset.h"
#include "RTSTacticalMapDefinition.generated.h"

UCLASS()
class RTSCORERUNTIME_API URTSTacticalMapDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,AssetRegistrySearchable,Category="Tactical")
    FString TacticalId;
    UPROPERTY(EditAnywhere,Category="Tactical",meta=(ClampMin="140",ClampMax="280"))
    int32 Size=224;
    UPROPERTY(EditAnywhere,Category="Tactical")
    bool bUseWorldBounds=false;
    UPROPERTY(EditAnywhere,Category="Tactical",meta=(EditCondition="!bUseWorldBounds"))
    FVector2D Lower=FVector2D(-1800,-1800);
    UPROPERTY(EditAnywhere,Category="Tactical",meta=(EditCondition="!bUseWorldBounds"))
    FVector2D Upper=FVector2D(1800,1800);
    UPROPERTY(EditAnywhere,Category="Tactical")
    bool bShowMemory=true;

    FString ValidateMap() const;
};
