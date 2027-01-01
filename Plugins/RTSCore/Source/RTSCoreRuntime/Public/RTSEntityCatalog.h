#pragma once

#include "CoreMinimal.h"
#include "RTSMatch.h"
#include "RTSExtensions.h"
#include "RTSEntityCatalog.generated.h"

UENUM(BlueprintType)
enum class ERTSPartKind : uint8
{
    Mobility, Harvest, Builder, Weapon, Production, Deposit, Storage, Construction
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSCapabilityDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Composition",AssetRegistrySearchable)
    FString CapabilityId;
    UPROPERTY(EditAnywhere,Category="Composition")
    ERTSPartKind Kind=ERTSPartKind::Mobility;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Mobility",EditConditionHides))
    double SpeedCmPerSecond=520.;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Harvest",EditConditionHides))
    int32 CargoCapacity=45;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Harvest",EditConditionHides))
    int32 GatherRate=5;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Builder",EditConditionHides))
    int32 BuildRate=3;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Weapon",EditConditionHides))
    int32 Damage=9;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Weapon",EditConditionHides))
    int32 CooldownTicks=10;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Weapon",EditConditionHides))
    double RangeCm=700.;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Production",EditConditionHides))
    int32 ProductionTicks=8;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Deposit",EditConditionHides))
    int32 DepositKey=1;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Deposit",EditConditionHides))
    int32 InitialStock=400;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Construction",EditConditionHides))
    int32 BuildWork=60;
    UPROPERTY(EditAnywhere,Category="Composition",meta=(EditCondition="Kind == ERTSPartKind::Construction",EditConditionHides))
    double FootprintHalfWidth=170.;

    FString ValidateCapability() const;
};

// Named definitions extend the existing rules assets without migrating legacy projects.
UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSCatalogEntity : public URTSEntityDefinition
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Identity",AssetRegistrySearchable)
    FString EntityId;
    UPROPERTY(EditAnywhere,Category="Identity")
    FText DisplayName;
    UPROPERTY(EditAnywhere,Category="Identity")
    FText Description;
    UPROPERTY(EditAnywhere,Category="RTS|Presentation")
    bool bTeamTint=true;
    UPROPERTY(EditAnywhere,Category="RTS|Presentation")
    bool bAlignToGround=true;

    UPROPERTY(EditAnywhere,Category="RTS|Presentation")
    TObjectPtr<class URTSAnimationProfile> Animation;

    UPROPERTY(EditAnywhere,Category="Composition")
    TArray<TObjectPtr<URTSCapabilityDefinition>> Capabilities;
    UPROPERTY(EditAnywhere,Category="Composition")
    TObjectPtr<URTSCatalogEntity> Product;

    FString Compose(rts::Definition& Out) const;
    virtual rts::Definition ToDefinition() const override;
    FString ValidateEntity() const;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSCatalogPrice
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Economy")
    int32 TypeKey=0;
    UPROPERTY(EditAnywhere,Category="Economy")
    TArray<FRTSCost> Costs;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSOrderBinding
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Orders")
    FString OrderId;
    UPROPERTY(EditAnywhere,Category="Orders")
    FString Verb;
    UPROPERTY(EditAnywhere,Category="Orders")
    TObjectPtr<URTSCatalogEntity> Building;

    const rts::OrderRule* Rule() const { return rts::orderRule(std::string(TCHAR_TO_UTF8(*Verb))); }
};

UENUM(BlueprintType)
enum class ERTSMatchFact : uint8 { Tick, Available, Owned, Researched };

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSRuleTest
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Rules")
    ERTSMatchFact Fact=ERTSMatchFact::Tick;
    UPROPERTY(EditAnywhere,Category="Rules")
    int32 Key=0;
    UPROPERTY(EditAnywhere,Category="Rules")
    int32 Minimum=1;
    UPROPERTY(EditAnywhere,Category="Rules")
    FString Technology;
    UPROPERTY(EditAnywhere,Category="Rules")
    bool bNegate=false;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSMatchRule
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Rules")
    FString RuleId;
    UPROPERTY(EditAnywhere,Category="Rules")
    bool bAny=false;
    UPROPERTY(EditAnywhere,Category="Rules")
    TArray<FRTSRuleTest> Tests;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSProductGate
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Rules")
    int32 ProductKey=0;
    UPROPERTY(EditAnywhere,Category="Rules")
    FString RuleId;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSCatalogStudy
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Rules")
    FString TechnologyId;
    UPROPERTY(EditAnywhere,Category="Rules")
    FString RuleId;
    UPROPERTY(EditAnywhere,Category="Rules")
    int32 ResourceKey=1;
    UPROPERTY(EditAnywhere,Category="Rules")
    int32 Cost=1;
    UPROPERTY(EditAnywhere,Category="Rules")
    int32 Ticks=1;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSEntityCatalog : public URTSmachineDefinition
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Catalog")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Catalog",AssetRegistrySearchable)
    FString CatalogId;
    UPROPERTY(EditAnywhere,Category="Catalog")
    TArray<FVector> AdditionalStarts;
    UPROPERTY(EditAnywhere,Category="RTS|Economy",meta=(TitleProperty="TypeKey"))
    TArray<FRTSCatalogPrice> PriceOverrides;
    UPROPERTY(EditAnywhere,Category="RTS|Economy",meta=(TitleProperty="Provider"))
    TArray<FRTSExtensionSpec> Extensions;

    UPROPERTY(EditAnywhere,Category="Orders",meta=(TitleProperty="OrderId"))
    TArray<FRTSOrderBinding> Orders;
    const FRTSOrderBinding* FindOrder(const FString& Id) const;
    UPROPERTY(EditAnywhere,Category="Rules",meta=(TitleProperty="RuleId"))
    TArray<FRTSMatchRule> Conditions;
    UPROPERTY(EditAnywhere,Category="Rules",meta=(TitleProperty="ProductKey"))
    TArray<FRTSProductGate> ProductionRules;
    UPROPERTY(EditAnywhere,Category="Rules",meta=(TitleProperty="TechnologyId"))
    TArray<FRTSCatalogStudy> Studies;
    UPROPERTY(EditAnywhere,Category="Rules")
    FString VictoryRule;
    FString CompileRules(rts::RuleBook& Out) const;
    FString ValidateCatalog() const;
    static FString Resolve(const FString& Id,const URTSEntityCatalog*& Found);
};

bool RTSConfigureEconomy(const URTSmachineDefinition* Rules,rts::Model& Simulation,TMap<int32,FString>& ResourceNames,FString* Problem=nullptr);
