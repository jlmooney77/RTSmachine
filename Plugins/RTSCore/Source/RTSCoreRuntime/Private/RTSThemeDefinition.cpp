#include "RTSThemeDefinition.h"
#include "RTSMissionState.h"
#include "Misc/PackageName.h"
#include "Animation/AnimSequenceBase.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

UClass* FRTSLibraryAsset::ExpectedClass() const
{
    switch (Kind)
    {
        case ERTSAssetKind::Mesh: return UStaticMesh::StaticClass();
        case ERTSAssetKind::Material: return UMaterialInterface::StaticClass();
        case ERTSAssetKind::Texture: return UTexture::StaticClass();
        case ERTSAssetKind::Sound: return USoundBase::StaticClass();
        case ERTSAssetKind::Animation: return UAnimSequenceBase::StaticClass();
        case ERTSAssetKind::Font: return UFont::StaticClass();
        default: return nullptr;
    }
}

const FRTSLibraryAsset* URTSAssetLibrary::FindAsset(const FString& Id) const
{
    return Assets.FindByPredicate([&](const auto& Row){return Row.AssetId.Equals(Id,ESearchCase::IgnoreCase);});
}

FString URTSAssetLibrary::ValidateLibrary(TArray<FString>* Warnings) const
{
    if (SchemaVersion!=1 || !rts::missionName(TCHAR_TO_UTF8(*LibraryId)) ||
        (!OwnerThemeId.IsEmpty() && !rts::missionName(TCHAR_TO_UTF8(*OwnerThemeId))) || Assets.IsEmpty())
        return TEXT("Expected library schema 1, valid IDs and at least one asset");
    TSet<FString> Seen;
    for (const auto& Row:Assets)
    {
        const FString Key=Row.AssetId.ToLower();
        if (!rts::missionName(TCHAR_TO_UTF8(*Row.AssetId)) || Seen.Contains(Key) || !Row.ExpectedClass())
            return TEXT("Invalid or duplicate library entry ")+Row.AssetId;
        Seen.Add(Key);
        const FSoftObjectPath Path=Row.Asset.ToSoftObjectPath();
        const FString Package=Path.GetLongPackageName();
        if (Package.StartsWith(TEXT("/Game/Themes/")) &&
            (OwnerThemeId.IsEmpty() || !Package.StartsWith(TEXT("/Game/Themes/")+OwnerThemeId+TEXT("/"))))
            return TEXT("Foreign theme asset ")+Row.AssetId;
        if (IsRunningDedicatedServer()) continue; // A server cook can strip client payloads.
        FAssetData Data;
        if (Path.IsValid())
        {
            auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
            Data=Registry.GetAssetByObjectPath(Path);
#if WITH_EDITOR
            if (!Data.IsValid() && FPackageName::DoesPackageExist(Package))
            {
                Registry.ScanPathsSynchronous({FPackageName::GetLongPackagePath(Package)});
                Data=Registry.GetAssetByObjectPath(Path);
            }
#endif
        }
        if (!Data.IsValid())
        {
            if (Row.bRequired) return TEXT("Missing required asset ")+Row.AssetId;
            if (Warnings) Warnings->Add(TEXT("Missing optional asset ")+Row.AssetId);
        }
        else if (!Data.IsInstanceOf(Row.ExpectedClass()))
            return TEXT("Wrong asset class for ")+Row.AssetId;
    }
    return {};
}

FString URTSThemeDefinition::ValidateTheme(const URTSAssetLibrary* Library) const
{
    if (SchemaVersion!=1 || DisplayName.IsEmptyOrWhitespace() || !rts::missionName(TCHAR_TO_UTF8(*ThemeId)))
        return TEXT("Expected theme schema 1, a valid ID and title");
    if (!Library || !Library->LibraryId.Equals(LibraryId,ESearchCase::IgnoreCase))
        return TEXT("Missing library ")+LibraryId;
    if (!Library->OwnerThemeId.IsEmpty() && !Library->OwnerThemeId.Equals(ThemeId,ESearchCase::IgnoreCase))
        return TEXT("Private library belongs to ")+Library->OwnerThemeId;
    const FString Problem=Library->ValidateLibrary();
    if (!Problem.IsEmpty()) return Problem;
    for (const auto& Color:{Hull,Trim,LocalTeam,OtherTeam,Lamp})
        if (!FMath::IsFinite(Color.R) || !FMath::IsFinite(Color.G) || !FMath::IsFinite(Color.B) ||
            Color.R<0 || Color.G<0 || Color.B<0 || Color.A!=1.f) return TEXT("Expected finite opaque palette colors");
    if (LocalTeam.Equals(OtherTeam)) return TEXT("Team colors must differ");
    TSet<int32> Seen;
    for (const auto& Model:Models)
    {
        if (Model.TypeKey<=0 || Seen.Contains(Model.TypeKey) || !FMath::IsFinite(Model.Scale) ||
            Model.Scale<.01 || Model.Scale>100.)
            return FString::Printf(TEXT("Invalid or duplicate theme type %d"),Model.TypeKey);
        Seen.Add(Model.TypeKey);
        const auto* Row=Library->FindAsset(Model.MeshId);
        if (!Row || Row->Kind!=ERTSAssetKind::Mesh) return TEXT("Unknown mesh ID ")+Model.MeshId;
    }
    return {};
}
