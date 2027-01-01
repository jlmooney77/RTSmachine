#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSFactionDefinition.generated.h"

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSStatusEffectDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Status")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Status",AssetRegistrySearchable)
    FString StatusId;
    UPROPERTY(EditAnywhere,Category="Status")
    bool bHarmful=false;
    UPROPERTY(EditAnywhere,Category="Status",meta=(ClampMin="1"))
    int32 DurationTicks=60;
    UPROPERTY(EditAnywhere,Category="Status",meta=(ClampMin="1",ClampMax="32"))
    int32 MaxStacks=1;
    UPROPERTY(EditAnywhere,Category="Status",meta=(ClampMin="0"))
    int32 PulseInterval=0;
    UPROPERTY(EditAnywhere,Category="Status")
    int32 HealthPerPulse=0;
    UPROPERTY(EditAnywhere,Category="Status")
    int32 SpeedPercent=0;
    UPROPERTY(EditAnywhere,Category="Status",meta=(ClampMin="0",ClampMax="100"))
    int32 ProtectionPercent=0;
};

UENUM(BlueprintType)
enum class ERTSAbilityEffect : uint8 { EnemyDamage, FriendlyHeal, PassiveHeal, ApplyStatus, Cleanse };

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSAbilityDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Ability")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Ability",AssetRegistrySearchable)
    FString AbilityId;
    UPROPERTY(EditAnywhere,Category="Ability")
    int32 UnitKey=5;
    UPROPERTY(EditAnywhere,Category="Ability")
    ERTSAbilityEffect Effect=ERTSAbilityEffect::EnemyDamage;
    UPROPERTY(EditAnywhere,Category="Ability")
    FString StatusId;
    UPROPERTY(EditAnywhere,Category="Ability",meta=(ClampMin="0"))
    int32 Amount=1;
    UPROPERTY(EditAnywhere,Category="Ability",meta=(ClampMin="1"))
    int32 CooldownTicks=60;
    UPROPERTY(EditAnywhere,Category="Active",meta=(ClampMin="0"))
    int32 RangeCm=0;
    UPROPERTY(EditAnywhere,Category="Active",meta=(ClampMin="0"))
    int32 CastTicks=0;
    UPROPERTY(EditAnywhere,Category="Active",meta=(ClampMin="0"))
    int32 Metal=0;
    UPROPERTY(EditAnywhere,Category="Active",meta=(ClampMin="0"))
    int32 Energy=0;
    UPROPERTY(EditAnywhere,Category="Passive",meta=(ClampMin="0",ClampMax="100"))
    int32 ThresholdPercent=0;
};

UENUM(BlueprintType)
enum class ERTSUpgradeStat : uint8 { MaxHealth, Damage, Speed, GatherRate, BuildRate };

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSAttributeModifier
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Modifier")
    ERTSUpgradeStat Attribute=ERTSUpgradeStat::MaxHealth;
    UPROPERTY(EditAnywhere,Category="Modifier",meta=(ClampMin="-1000000",ClampMax="1000000"))
    int32 Flat=0;
    UPROPERTY(EditAnywhere,Category="Modifier",meta=(ClampMin="-100",ClampMax="1000"))
    int32 Percent=0;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSUpgradeDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Upgrade")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Upgrade",AssetRegistrySearchable)
    FString UpgradeId;
    UPROPERTY(EditAnywhere,Category="Upgrade")
    int32 UnitKey=5;
    UPROPERTY(EditAnywhere,Category="Upgrade")
    TArray<FRTSAttributeModifier> Modifiers;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSTechnologyDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Technology")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Technology",AssetRegistrySearchable)
    FString TechnologyId;
    UPROPERTY(EditAnywhere,Category="Technology")
    TArray<FString> Prerequisites;
    UPROPERTY(EditAnywhere,Category="Technology",meta=(ClampMin="0"))
    int32 Metal=0;
    UPROPERTY(EditAnywhere,Category="Technology",meta=(ClampMin="0"))
    int32 Energy=0;
    UPROPERTY(EditAnywhere,Category="Technology",meta=(ClampMin="1"))
    int32 ResearchTicks=40;
    UPROPERTY(EditAnywhere,Category="Technology")
    TArray<int32> UnlockUnits;
    UPROPERTY(EditAnywhere,Category="Technology")
    TArray<FString> Upgrades;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSFactionLoadout
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Opening",meta=(ClampMin="0",ClampMax="2000"))
    int32 Metal=500;
    UPROPERTY(EditAnywhere,Category="Opening",meta=(ClampMin="0",ClampMax="1000"))
    int32 Energy=250;
    UPROPERTY(EditAnywhere,Category="Opening")
    TArray<int32> StartingUnits={3,3,3};
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSFactionDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Faction")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Faction",AssetRegistrySearchable)
    FString FactionId;
    UPROPERTY(EditAnywhere,Category="Faction")
    FText DisplayName;
    UPROPERTY(EditAnywhere,Category="Faction",meta=(MultiLine="true"))
    FText Description;
    UPROPERTY(EditAnywhere,Category="Faction")
    FLinearColor Accent=FLinearColor::White;
    UPROPERTY(EditAnywhere,Category="Faction")
    FRTSFactionLoadout Loadout;
    UPROPERTY(EditAnywhere,Category="Catalog")
    TArray<int32> Units={1,3,5};
    UPROPERTY(EditAnywhere,Category="Catalog")
    TArray<int32> Buildings={4,8,11,12};
    UPROPERTY(EditAnywhere,Category="Permissions")
    TArray<int32> Construction={4,11};
    UPROPERTY(EditAnywhere,Category="Permissions")
    TArray<int32> Production={5};
    UPROPERTY(EditAnywhere,Category="References")
    TArray<FString> Technologies;
    UPROPERTY(EditAnywhere,Category="References")
    TArray<FString> Abilities;
};

UENUM(BlueprintType)
enum class ERTSRelation : uint8 { Hostile, Neutral, Allied };

USTRUCT(BlueprintType)
struct FRTSTeamDefinition
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Team")
    FString TeamId;
};

USTRUCT(BlueprintType)
struct FRTSDiplomacyDefinition
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Diplomacy")
    bool bEnabled=false;
    UPROPERTY(EditAnywhere,Category="Diplomacy")
    FRTSTeamDefinition West;
    UPROPERTY(EditAnywhere,Category="Diplomacy")
    FRTSTeamDefinition East;
    UPROPERTY(EditAnywhere,Category="Diplomacy")
    ERTSRelation Initial=ERTSRelation::Hostile;
    UPROPERTY(EditAnywhere,Category="Diplomacy")
    bool bSharedVictory=true;
};

USTRUCT(BlueprintType)
struct FRTSSightWall
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Sight")
    FVector2D Lower=FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Sight")
    FVector2D Upper=FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Sight")
    double TopCm=200;
};

USTRUCT(BlueprintType)
struct FRTSVisibilityDefinition
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Sight")
    bool bEnabled=false;
    UPROPERTY(EditAnywhere,Category="Sight")
    int32 MobileRangeCm=1400;
    UPROPERTY(EditAnywhere,Category="Sight")
    int32 BuildingRangeCm=1000;
    UPROPERTY(EditAnywhere,Category="Sight")
    int32 MemoryTicks=40;
    UPROPERTY(EditAnywhere,Category="Sight")
    bool bShareAlliedSight=false;
    UPROPERTY(EditAnywhere,Category="Sight")
    TArray<FRTSSightWall> Walls;
};

USTRUCT(BlueprintType)
struct FRTSIntelligenceDefinition
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Intelligence")
    bool bReportForeignCargo=false;
    UPROPERTY(EditAnywhere,Category="Intelligence")
    bool bReportForeignStatuses=true;
};

USTRUCT(BlueprintType)
struct FRTSTerritoryDefinition
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Territory")
    FString TerritoryId;
    UPROPERTY(EditAnywhere,Category="Territory")
    FVector Lower=FVector(-350,-350,-100);
    UPROPERTY(EditAnywhere,Category="Territory")
    FVector Upper=FVector(350,350,100);
    UPROPERTY(EditAnywhere,Category="Territory")
    int32 CaptureTicks=40;
    UPROPERTY(EditAnywhere,Category="Territory")
    int32 IncomeTicks=40;
    UPROPERTY(EditAnywhere,Category="Territory")
    int32 ResourceKey=1;
    UPROPERTY(EditAnywhere,Category="Territory")
    int32 Amount=25;
};

USTRUCT(BlueprintType)
struct FRTSLaneObstacle
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Navigation")
    FVector2D Lower=FVector2D(-250,-120);
    UPROPERTY(EditAnywhere,Category="Navigation")
    FVector2D Upper=FVector2D(250,120);
};

USTRUCT(BlueprintType)
struct FRTSNavigationDefinition
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Navigation")
    bool bEnabled=false;
    UPROPERTY(EditAnywhere,Category="Navigation")
    int32 AirType=5;
    UPROPERTY(EditAnywhere,Category="Navigation")
    int32 AltitudeCm=600;
    UPROPERTY(EditAnywhere,Category="Navigation")
    int32 SpacingCm=90;
    UPROPERTY(EditAnywhere,Category="Navigation")
    int32 YieldTicks=4;
    UPROPERTY(EditAnywhere,Category="Navigation")
    TArray<FRTSLaneObstacle> Ground;
    UPROPERTY(EditAnywhere,Category="Navigation")
    TArray<FRTSLaneObstacle> Air;
};

USTRUCT(BlueprintType)
struct FRTSFormationDefinition
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Formation")
    bool bEnabled=false;
    UPROPERTY(EditAnywhere,Category="Formation")
    FString Pattern=TEXT("Line");
    UPROPERTY(EditAnywhere,Category="Formation")
    int32 SlotSpacingCm=300;
};

namespace rts { struct AIProfile; }

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSAIProfileDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="AI")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="AI",AssetRegistrySearchable)
    FString ProfileId;
    bool IsValidProfile() const;
    rts::AIProfile ToProfile() const;
    UPROPERTY(EditAnywhere,Category="AI")
    int32 DecisionTicks=10;
    UPROPERTY(EditAnywhere,Category="AI")
    int32 OrdersPerDecision=2;
    UPROPERTY(EditAnywhere,Category="AI")
    int32 EngagementCm=1000;
    UPROPERTY(EditAnywhere,Category="AI")
    TArray<FVector> Posts;

    // Zero keeps legacy guard and patrol behavior.
    UPROPERTY(EditAnywhere,Category="Strategy",meta=(ClampMin="0",ClampMax="16"))
    int32 AttackWaveSize=0;
    UPROPERTY(EditAnywhere,Category="Strategy")
    FVector FactorySite=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Strategy")
    FVector OutpostSite=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Strategy")
    FVector AssemblyPoint=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,Category="Strategy")
    TArray<FString> ResearchOrder;
};

UENUM(BlueprintType)
enum class ERTSVictoryMode : uint8 { Headquarters, Elimination, Hill };

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSGameModeDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Mode")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Mode",AssetRegistrySearchable)
    FString ModeId;
    bool IsValidMode() const;
    UPROPERTY(EditAnywhere,Category="Mode")
    ERTSVictoryMode Victory=ERTSVictoryMode::Headquarters;
    UPROPERTY(EditAnywhere,Category="Mode")
    FString HillTerritory;
    UPROPERTY(EditAnywhere,Category="Mode")
    int32 HoldTicks=0;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSStrategyDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Strategy")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Strategy",AssetRegistrySearchable)
    FString StrategyId;

    // Shared by the editor preview and the standalone match browser.
    FString ValidateStrategy(TArray<FString>& Summary) const;
    static TArray<FString> StrategyIds();
    static FString ValidateLibrary();
    UPROPERTY(EditAnywhere,Category="Strategy")
    FString WestFaction=TEXT("Reference");
    UPROPERTY(EditAnywhere,Category="Strategy")
    FString EastFaction=TEXT("Reference");
    UPROPERTY(EditAnywhere,Category="Strategy")
    FRTSDiplomacyDefinition Diplomacy;
    UPROPERTY(EditAnywhere,Category="Strategy")
    FRTSVisibilityDefinition Visibility;
    UPROPERTY(EditAnywhere,Category="Strategy")
    FRTSIntelligenceDefinition Intelligence;
    UPROPERTY(EditAnywhere,Category="Strategy")
    TArray<FRTSTerritoryDefinition> Territories;
    UPROPERTY(EditAnywhere,Category="Strategy")
    FRTSNavigationDefinition Navigation;
    UPROPERTY(EditAnywhere,Category="Strategy")
    FRTSFormationDefinition Formation;
    UPROPERTY(EditAnywhere,Category="Strategy")
    FString EastAIProfile;
    UPROPERTY(EditAnywhere,Category="Strategy")
    FString GameModeId;
};
