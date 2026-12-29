#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RTSThemeDefinition.generated.h"

UENUM(BlueprintType)
enum class ERTSAssetKind : uint8 { Mesh, Material, Texture, Sound, Animation, Font };

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSLibraryAsset
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Library")
    FString AssetId;
    UPROPERTY(EditAnywhere,Category="Library")
    ERTSAssetKind Kind=ERTSAssetKind::Mesh;
    UPROPERTY(EditAnywhere,Category="Library")
    TSoftObjectPtr<UObject> Asset;
    UPROPERTY(EditAnywhere,Category="Library")
    bool bRequired=true;

    UClass* ExpectedClass() const;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSAssetLibrary : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Library")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Library",AssetRegistrySearchable)
    FString LibraryId;
    // Blank means shared. A private library can be used by its owner only.
    UPROPERTY(EditAnywhere,Category="Library")
    FString OwnerThemeId;
    UPROPERTY(EditAnywhere,Category="Library",meta=(TitleProperty="AssetId"))
    TArray<FRTSLibraryAsset> Assets;

    FString ValidateLibrary(TArray<FString>* Warnings=nullptr) const;
    const FRTSLibraryAsset* FindAsset(const FString& Id) const;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSThemeModel
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Theme",meta=(ClampMin="1"))
    int32 TypeKey=1;
    UPROPERTY(EditAnywhere,Category="Theme")
    FString MeshId;
    UPROPERTY(EditAnywhere,Category="Theme",meta=(ClampMin="0.01",ClampMax="100"))
    double Scale=1.;
    UPROPERTY(EditAnywhere,Category="Theme")
    bool bTeamTint=true;
    UPROPERTY(EditAnywhere,Category="Theme")
    bool bAlignToGround=true;
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSThemeDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Theme")
    int32 SchemaVersion=1;
    UPROPERTY(EditAnywhere,Category="Theme",AssetRegistrySearchable)
    FString ThemeId;
    UPROPERTY(EditAnywhere,Category="Theme")
    FText DisplayName;
    UPROPERTY(EditAnywhere,Category="Theme")
    FString LibraryId;
    UPROPERTY(EditAnywhere,Category="Theme",meta=(TitleProperty="TypeKey"))
    TArray<FRTSThemeModel> Models;
    UPROPERTY(EditAnywhere,Category="Palette")
    FLinearColor Hull={.035f,.075f,.14f};
    UPROPERTY(EditAnywhere,Category="Palette")
    FLinearColor Trim={.11f,.23f,.38f};
    UPROPERTY(EditAnywhere,Category="Palette")
    FLinearColor LocalTeam={.018f,.85f,.58f};
    UPROPERTY(EditAnywhere,Category="Palette")
    FLinearColor OtherTeam={1.f,.38f,.035f};
    UPROPERTY(EditAnywhere,Category="Palette")
    FLinearColor Lamp={.84f,.96f,1.f};

    FString ValidateTheme(const URTSAssetLibrary* Library) const;
    FString ResolveLibrary(const URTSAssetLibrary*& Library) const;
    static FString Resolve(const FString& Id,const URTSThemeDefinition*& Theme,const URTSAssetLibrary*& Library);
};
