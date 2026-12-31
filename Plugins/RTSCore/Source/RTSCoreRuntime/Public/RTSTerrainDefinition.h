#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "RTSTerrain.h"
#include "RTSTerrainDefinition.generated.h"

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSTerrainDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Terrain",AssetRegistrySearchable)
    FString TerrainId;
    UPROPERTY(EditAnywhere,Category="Terrain")
    FVector2D Origin=FVector2D(-5000,-5000);
    UPROPERTY(EditAnywhere,Category="Terrain")
    int32 Columns=20;
    UPROPERTY(EditAnywhere,Category="Terrain")
    int32 Rows=20;
    UPROPERTY(EditAnywhere,Category="Terrain")
    int32 CellCm=500;
    UPROPERTY(EditAnywhere,Category="Terrain")
    int32 WalkGradePercent=50;
    UPROPERTY(EditAnywhere,Category="Terrain")
    int32 BuildGradePercent=5;
    UPROPERTY(EditAnywhere,Category="Terrain")
    int32 SightRangeCm=4000;
    // Corner samples, increasing X first, starting at Origin.
    UPROPERTY(EditAnywhere,Category="Terrain")
    TArray<int32> HeightsCm;
    rts::GroundSurface MakeSurface() const;
    FString ValidateTerrain() const;
};

UCLASS(NotBlueprintable)
class ARTSTerrainSurface : public AActor
{
    GENERATED_BODY()
    UPROPERTY(ReplicatedUsing=OnRep_Profile)
    TObjectPtr<URTSTerrainDefinition> Profile;
    UFUNCTION()
    void OnRep_Profile();
    rts::GroundSurface Field;
public:
    ARTSTerrainSurface();
    void Initialize(URTSTerrainDefinition* Data);
    static const ARTSTerrainSurface* Find(UWorld* World);
    const rts::GroundSurface& Grid() const { return Field; }
    const FString& Id() const { return Profile->TerrainId; }
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
