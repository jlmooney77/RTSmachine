#pragma once

#include "CoreMinimal.h"
#include "RTSMatch.h"
#include "RTSEntityCatalog.generated.h"

// Named definitions extend the existing rules assets without migrating legacy projects.
UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSCatalogEntity : public URTSEntityDefinition
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Identity",AssetRegistrySearchable)
    FString EntityId;
    UPROPERTY(EditAnywhere,Category="Identity")
    FText DisplayName;
    UPROPERTY(EditAnywhere,Category="Identity")
    FText Description;
    UPROPERTY(EditAnywhere,Category="RTS|Presentation")
    bool bTeamTint=true;
    UPROPERTY(EditAnywhere,Category="RTS|Presentation")
    bool bAlignToGround=true;

    UPROPERTY(EditAnywhere,Category="RTS|Presentation")
    TObjectPtr<class URTSAnimationProfile> Animation;

    FString ValidateEntity() const;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSCatalogPrice
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Economy")
    int32 TypeKey=0;
    UPROPERTY(EditAnywhere,Category="Economy")
    TArray<FRTSCost> Costs;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSEntityCatalog : public URTSmachineDefinition
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Catalog")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Catalog",AssetRegistrySearchable)
    FString CatalogId;
    UPROPERTY(EditAnywhere,Category="Catalog")
    TArray<FVector> AdditionalStarts;
    UPROPERTY(EditAnywhere,Category="RTS|Economy",meta=(TitleProperty="TypeKey"))
    TArray<FRTSCatalogPrice> PriceOverrides;

    FString ValidateCatalog() const;
    static FString Resolve(const FString& Id,const URTSEntityCatalog*& Found);
};

bool RTSConfigureEconomy(const URTSmachineDefinition* Rules,rts::Model& Simulation,TMap<int32,FString>& ResourceNames);
