#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSMultiplayerDefinition.generated.h"

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSMultiplayerDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,AssetRegistrySearchable,Category="Multiplayer")
    FString RoomId;
    UPROPERTY(EditAnywhere,Category="Multiplayer")
    FText Title;
    UPROPERTY(EditAnywhere,Category="Multiplayer")
    bool bDivide=false;
    UPROPERTY(EditAnywhere,Category="Multiplayer")
    bool bFog=false;
    UPROPERTY(EditAnywhere,Category="Multiplayer")
    bool bObservers=true;

    FString ValidateRoom() const;
    static TArray<FString> Rooms();
    static const URTSMultiplayerDefinition* Resolve(const FString& Id);
};
