#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "RTSModel.h"
#include "RTSMatch.generated.h"

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSEntityDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="RTS")
    int32 Key = 1;
    UPROPERTY(EditAnywhere, Category="RTS")
    int32 LifetimeTicks = 40;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSmachineDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="RTS")
    int32 Hertz = 20;
    UPROPERTY(EditAnywhere, Category="RTS")
    TArray<TObjectPtr<URTSEntityDefinition>> Types;
};

UCLASS()
class RTSCORERUNTIME_API ARTSCommander : public APlayerController
{
    GENERATED_BODY()
public:
    UFUNCTION(Exec)
    void RTSRemove(int32 EntityNumber);
    UFUNCTION(Server, Reliable)
    void ServerRemove(int32 EntityNumber);
};

UCLASS()
class RTSCORERUNTIME_API ARTSMatch : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARTSMatch();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Tick(float DeltaSeconds) override;
    void RequestRemoval(ARTSCommander* Caller, int32 Number);
private:
    UPROPERTY(EditDefaultsOnly, Category="RTS")
    TObjectPtr<URTSmachineDefinition> Rules;
    rts::Model Simulation;
    int32 Starter = 1;
};
