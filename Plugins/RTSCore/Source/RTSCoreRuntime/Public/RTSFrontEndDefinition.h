#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/GameModeBase.h"
#include "RTSGameDefinition.h"
#include "RTSFrontEndDefinition.generated.h"

// Copy only display and launch information. No asset pointers survive travel.
struct FRTSMenuGame
{
    FString Id,Title;
    TArray<FRTSGameEntry> Entries;
    int32 Default=0;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSFrontEndDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Library",AssetRegistrySearchable)
    FString MenuId;
    UPROPERTY(EditAnywhere,Category="Library")
    FText Title;
    UPROPERTY(EditAnywhere,Category="Library")
    FLinearColor Accent=FLinearColor(.12f,.85f,.68f);
    // Empty discovers all local games. Otherwise preserve authored order.
    UPROPERTY(EditAnywhere,Category="Library")
    TArray<FString> GameIds;
    UPROPERTY(EditAnywhere,Category="Library")
    FString DefaultGame;

    FString Collect(TArray<FRTSMenuGame>& Games) const;
    static FString Resolve(const FString& Id,const URTSFrontEndDefinition*& Menu);
};

// The library is a separate local world without a match, simulation or orders.
UCLASS()
class RTSCORERUNTIME_API ARTSFrontEndMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARTSFrontEndMode();
    virtual void StartPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    TSharedPtr<class SWidget> Library;
};
