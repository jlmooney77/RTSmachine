#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSPresentationSubsystem.h"
#include "RTSGameDefinition.generated.h"

UENUM(BlueprintType)
enum class ERTSGameTarget : uint8 { Mission, Campaign, Strategy, Catalog };

UENUM(BlueprintType)
enum class ERTSGameAccess : uint8 { Standalone, Host, Either };

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSGameEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere,Category="Entry")
    FString EntryId;
    UPROPERTY(EditAnywhere,Category="Entry")
    ERTSGameTarget Target=ERTSGameTarget::Mission;
    UPROPERTY(EditAnywhere,Category="Entry")
    FString TargetId;
    UPROPERTY(EditAnywhere,Category="Entry")
    ERTSGameAccess Access=ERTSGameAccess::Standalone;

    UPROPERTY(EditAnywhere,Category="Entry")
    FString MapId;

    FString Kind() const;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSGameDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Game")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Game",AssetRegistrySearchable)
    FString GameId;
    UPROPERTY(EditAnywhere,Category="Game")
    FText DisplayName;
    UPROPERTY(EditAnywhere,Category="Game")
    FString DefaultEntry;
    UPROPERTY(EditAnywhere,Category="Game",meta=(TitleProperty="EntryId"))
    TArray<FRTSGameEntry> Entries;

    UPROPERTY(EditAnywhere,Category="Presentation")
    FRTSPresentationProfile Presentation;
    UPROPERTY(EditAnywhere,Category="Presentation")
    FString ThemeId;

    FString ValidateGame() const;
    static FString ResolveLaunch(const FString& Options,const TCHAR* Arguments,bool Host,FString& Effective,
        const class URTSMapDefinition** SelectedMap=nullptr);
};
