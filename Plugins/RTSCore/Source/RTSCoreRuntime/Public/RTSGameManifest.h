#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSGameManifest.generated.h"

namespace rts { struct SystemPolicy; }

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSManifestRequirement
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Dependency")
    FString ManifestId;
    UPROPERTY(EditAnywhere,Category="Dependency",meta=(ClampMin="1"))
    int32 MinimumRevision=1;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSGameBinding
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Registry")
    FString LocalId;
    UPROPERTY(EditAnywhere,Category="Registry")
    FString GameId;
};

// An explicit launch scope. Gameplay assets remain owned by their definitions.
UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSGameManifest : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Manifest")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Manifest",AssetRegistrySearchable)
    FString ManifestId;
    UPROPERTY(EditAnywhere,Category="Manifest")
    FText Title;
    UPROPERTY(EditAnywhere,Category="Manifest",meta=(ClampMin="1"))
    int32 Revision=1;
    UPROPERTY(EditAnywhere,Category="Compatibility")
    int32 SimulationVersion=1;
    UPROPERTY(EditAnywhere,Category="Compatibility")
    int32 ProtocolVersion=5;
    UPROPERTY(EditAnywhere,Category="Compatibility")
    int32 ContentVersion=1;
    UPROPERTY(EditAnywhere,Category="Content")
    TArray<FString> GameIds;
    UPROPERTY(EditAnywhere,Category="Content",meta=(TitleProperty="ManifestId"))
    TArray<FRTSManifestRequirement> Dependencies;
    UPROPERTY(EditAnywhere,Category="Launch")
    FString DefaultGame;
    UPROPERTY(EditAnywhere,Category="Launch")
    FString DefaultEntry;

    // Only the launch root activates systems. Imports export games and bindings.
    UPROPERTY(EditAnywhere,Category="Systems")
    bool bEnableCombat=true;
    UPROPERTY(EditAnywhere,Category="Systems")
    bool bEnableAbilities=true;
    UPROPERTY(EditAnywhere,Category="Systems")
    bool bEnableAI=true;

    rts::SystemPolicy SystemSettings() const;

    // Local names refer only to games owned by this manifest.
    UPROPERTY(EditAnywhere,Category="Content",meta=(TitleProperty="LocalId"))
    TArray<FRTSGameBinding> Bindings;

    FString ValidateManifest() const;
    FString RegistryId() const;
    static FString Advertise(const FString& Only);
    static bool Compatible(const FString& Required,const FString& Offered);
    static FString RequiredRegistry(const FString& Id,rts::SystemPolicy* Policy=nullptr);
    FString SelectGame(FString& GameId,FString& EntryId) const;
};
