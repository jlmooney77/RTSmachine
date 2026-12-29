#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSWorldDefinition.generated.h"

class URTSEntityCatalog;

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSWorldDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="World",AssetRegistrySearchable)
    FString WorldId;
    UPROPERTY(EditAnywhere,Category="World")
    TSoftObjectPtr<UWorld> Level;
    UPROPERTY(EditAnywhere,Category="World")
    FVector Lower=FVector(-5000,-5000,-500);
    UPROPERTY(EditAnywhere,Category="World")
    FVector Upper=FVector(5000,5000,2000);

    FString ValidateWorld() const;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMapStart
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Start")
    FString StartId;
    UPROPERTY(EditAnywhere,Category="Start")
    FVector Position=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Start")
    FVector Camera=FVector::ZeroVector;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSMapDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Map",AssetRegistrySearchable)
    FString MapId;
    UPROPERTY(EditAnywhere,Category="Map")
    TObjectPtr<URTSWorldDefinition> Environment;
    UPROPERTY(EditAnywhere,Category="Map")
    TObjectPtr<class URTSTerrainDefinition> Terrain;
    UPROPERTY(EditAnywhere,Category="Map",meta=(TitleProperty="StartId"))
    TArray<FRTSMapStart> Starts;

    FString ValidateMap(const URTSEntityCatalog* Catalog=nullptr) const;
    static FString Resolve(const FString& Id,const URTSMapDefinition*& Found);
};
