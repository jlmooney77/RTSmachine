#pragma once
#include "CoreMinimal.h"
#include "RTSEffectDefinition.h"
#include "RTSAudioDefinition.generated.h"

UENUM(BlueprintType)
enum class ERTSAudioChannel : uint8 { Combat, Support, Construction };

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSAudioDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Audio",AssetRegistrySearchable)
    FString AudioId;
    UPROPERTY(EditAnywhere,Category="Audio")
    ERTSVisualCue Cue=ERTSVisualCue::Impact;
    UPROPERTY(EditAnywhere,Category="Audio")
    ERTSAudioChannel Channel=ERTSAudioChannel::Combat;
    UPROPERTY(EditAnywhere,Category="Audio")
    TObjectPtr<class USoundWave> Clip;
    UPROPERTY(EditAnywhere,Category="Audio",meta=(ClampMin="0",ClampMax="1"))
    float Gain=.65f;
    UPROPERTY(EditAnywhere,Category="Audio",meta=(ClampMin="0",ClampMax="99999"))
    float InnerCm=2000.f;
    UPROPERTY(EditAnywhere,Category="Audio",meta=(ClampMin="1",ClampMax="100000"))
    float OuterCm=8500.f;
    FString ValidateAudio() const;
};

// Three cue channels and one master. Mute never overwrites a volume.
struct RTSCORERUNTIME_API FRTSAudioMix
{
    static constexpr int32 Master=3;
    int32 Volume[4]={100,100,100,100};
    bool Muted[4]={};
    void Load();
    bool Set(const FString& Channel,int32 Value,bool Mute,bool Save);
    float Level(ERTSAudioChannel Channel) const;
    FString Describe() const;
};
