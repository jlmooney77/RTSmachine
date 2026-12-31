#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSPreviewDefinition.generated.h"

// Reproducible editor input, never referenced by a runtime package.
UCLASS()
class URTSPreviewDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,AssetRegistrySearchable,Category="Preview")
    FString PreviewId;
    UPROPERTY(EditAnywhere,Category="Preview")
    TObjectPtr<class URTSGameDefinition> Game;
    UPROPERTY(EditAnywhere,Category="Preview")
    FString EntryId;
    UPROPERTY(EditAnywhere,Category="Preview")
    TObjectPtr<class URTSSettingsDefinition> Settings;
    UPROPERTY(EditAnywhere,Category="Preview",meta=(ClampMin="640",ClampMax="3840"))
    int32 Width=1280;
    UPROPERTY(EditAnywhere,Category="Preview",meta=(ClampMin="480",ClampMax="2160"))
    int32 Height=720;

    bool IsEditorOnly() const override { return true; }
    FString ValidatePreview() const;
};
