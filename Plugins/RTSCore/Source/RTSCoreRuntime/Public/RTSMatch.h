#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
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
    void RTSHelp();
    UFUNCTION(Exec)
    void RTSHUD();
    UFUNCTION(Exec)
    void RTSStats();
    UFUNCTION(Exec)
    void RTSSpawn(int32 TypeKey);
    UFUNCTION(Exec)
    void RTSPause();
    UFUNCTION(Exec)
    void RTSResume();
    UFUNCTION(Exec)
    void RTSStep();
    UFUNCTION(Exec)
    void RTSRemove(int32 EntityNumber);
    UFUNCTION(Server, Reliable)
    void ServerRemove(int32 EntityNumber);
private:
    class ARTSMatch* Diagnostics();
};

UCLASS()
class RTSCORERUNTIME_API ARTSDebugHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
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
    friend class ARTSCommander;
    friend class ARTSDebugHUD;
    void PublishEvents();
    FString Summary() const;
    TArray<FString> Recent;
    bool bPanelVisible = true;
    rts::Model Simulation;
    int32 Starter = 1;
};
