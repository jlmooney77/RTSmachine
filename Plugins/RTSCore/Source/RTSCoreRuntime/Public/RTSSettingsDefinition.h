#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSPreferences.h"
#include "RTSSettingsDefinition.generated.h"

UENUM(BlueprintType)
enum class ERTSHudSize : uint8 { Authored, Compact, Full };

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSSettingsDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,AssetRegistrySearchable,Category="Settings")
    FString SettingsId;
    UPROPERTY(EditAnywhere,Category="Settings",meta=(ClampMin="50",ClampMax="150"))
    int32 CameraSpeed=100;
    UPROPERTY(EditAnywhere,Category="Settings")
    bool bInvertWheel=false;
    UPROPERTY(EditAnywhere,Category="Settings")
    bool bEdgeScroll=false;
    UPROPERTY(EditAnywhere,Category="Settings")
    bool bGrid=true;
    UPROPERTY(EditAnywhere,Category="Settings")
    ERTSHudSize HudSize=ERTSHudSize::Authored;
    UPROPERTY(EditAnywhere,Category="Settings")
    bool bHighContrast=false;
    UPROPERTY(EditAnywhere,Category="Settings")
    bool bSubtitles=true;
    UPROPERTY(EditAnywhere,Category="Settings",meta=(ClampMin="100",ClampMax="150"))
    int32 SubtitleSize=100;

    rts::prefs::Values Values() const;
    FString ValidateSettings() const;
};
