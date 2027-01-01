#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSPresentationSubsystem.h"
#include "RTSGameDefinition.generated.h"

UENUM(BlueprintType)
enum class ERTSGameTarget : uint8 { Mission, Campaign, Strategy, Catalog };

UENUM(BlueprintType)
enum class ERTSGameAccess : uint8 { Standalone, Host, Either };

namespace rts { struct MissionDefinition; class Model; struct SightRules; }

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSScenarioSeat
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Scenario")
    FString SlotId;
    UPROPERTY(EditAnywhere,Category="Scenario")
    FString StartId;
    UPROPERTY(EditAnywhere,Category="Scenario")
    bool bPassive=false;
};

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

    UPROPERTY(EditAnywhere,Category="Scenario")
    FString ScenarioCatalog;
    UPROPERTY(EditAnywhere,Category="Scenario",meta=(TitleProperty="SlotId"))
    TArray<FRTSScenarioSeat> Seats;
    UPROPERTY(EditAnywhere,Category="Scenario")
    TMap<int32,FString> TypeBindings;

    UPROPERTY(EditAnywhere,Category="Scenario")
    FString ScenarioAI;
    UPROPERTY(EditAnywhere,Category="Scenario",meta=(ClampMin="1",ClampMax="100000"))
    int32 VisionCm=1200;

    FString BindScenarioAI(rts::Model& Model,rts::SightRules& Vision) const;
    bool HasScenario() const { return !ScenarioAI.IsEmpty() || !ScenarioCatalog.IsEmpty() || !Seats.IsEmpty() || !TypeBindings.IsEmpty(); }
    FString ComposeScenario(rts::MissionDefinition& Out,uint64& Signature) const;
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
        const class URTSMapDefinition** SelectedMap=nullptr,FRTSGameEntry* SelectedEntry=nullptr);
};
