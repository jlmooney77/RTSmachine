#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "RTSModel.h"
#include "RTSVisuals.generated.h"

class URTSEntityDefinition;

// One local presenter owns all mesh batches for this match.
UCLASS(Transient, NotBlueprintable)
class ARTSVisuals : public AActor
{
    GENERATED_BODY()
public:
    ARTSVisuals();
    void Configure(const URTSEntityDefinition& Type);
    void Sync(rts::Id Id, const rts::Entity* Entity, int32 LocalPlayer);
    bool HitParts(rts::Id Id,const FVector& Origin,const FVector& Direction,double& Closest) const;
    int32 Count() const { return Entries.Num(); }
    int32 InstanceCount() const;
    double LabelRadius(int32 Key) const;
private:
    struct FPart
    {
        UInstancedStaticMeshComponent* Batch;
        FPrimitiveInstanceId Handle;
        FTransform Local;
    };
    struct FStyle
    {
        TWeakObjectPtr<UStaticMesh> Mesh;
        double Scale;
    };
    TMap<int32,FStyle> Styles;
    TMap<uint64,TArray<FPart>> Entries;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> Batches;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Cube;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> Tint;
    UInstancedStaticMeshComponent* BatchFor(UStaticMesh* Mesh,int32 Palette);
    TMap<TPair<UStaticMesh*,int32>,UInstancedStaticMeshComponent*> Lookup;
};
