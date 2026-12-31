#include "RTSPresentationSubsystem.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "AssetRegistry/AssetRegistryModule.h"

FString FRTSPresentationProfile::Validate() const
{
    if (TacticalMap)
    {
        if (!CommandHUD) return TEXT("Tactical map requires a command HUD");
        const FString Error=TacticalMap->ValidateMap();
        if (!Error.IsEmpty()) return Error;
    }
    if (CommandHUD)
    {
        const FString Error=CommandHUD->ValidateHUD();
        if (!Error.IsEmpty()) return Error;
    }
    TSet<ERTSVisualCue> Bound;
    TSet<FString> Names;
    for (const auto& Asset:Effects)
    {
        if (!Asset) return TEXT("Missing visual effect");
        const FString Problem=Asset->ValidateEffect();
        if (!Problem.IsEmpty()) return Problem;
        if (Bound.Contains(Asset->Cue) || Names.Contains(Asset->EffectId.ToLower()))
            return TEXT("Duplicate effect trigger or ID");
        Bound.Add(Asset->Cue);
        Names.Add(Asset->EffectId.ToLower());
    }
    Bound.Reset();
    Names.Reset();
    for (const auto& Asset:Audio)
    {
        if (!Asset) return TEXT("Missing audio definition");
        const FString Problem=Asset->ValidateAudio();
        if (!Problem.IsEmpty()) return Problem;
        if (Bound.Contains(Asset->Cue) || Names.Contains(Asset->AudioId.ToLower()))
            return TEXT("Duplicate audio trigger or ID");
        Bound.Add(Asset->Cue);
        Names.Add(Asset->AudioId.ToLower());
    }
    TSet<int32> Seen;
    for (const auto& Row:Overrides)
    {
        if (Row.TypeKey<=0 || Seen.Contains(Row.TypeKey) || !FMath::IsFinite(Row.Scale) ||
            Row.Scale<.01 || Row.Scale>100.)
            return FString::Printf(TEXT("Invalid or duplicate presentation style for type %d"),Row.TypeKey);
        Seen.Add(Row.TypeKey);
    }
    return {};
}

bool URTSPresentationSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    const auto* World=Cast<UWorld>(Outer);
    return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld() &&
        World->GetNetMode()!=NM_DedicatedServer;
}

FLinearColor URTSPresentationSubsystem::Ink(int32 Index) const
{
    static const FLinearColor Defaults[]={
        {.035f,.075f,.14f}, {.11f,.23f,.38f}, {.018f,.85f,.58f},
        {1.f,.38f,.035f}, {.84f,.96f,1.f}
    };
    if (Palette.IsValidIndex(Index)) return Palette[Index];
    return Index>=0 && Index<5 ? Defaults[Index] : FLinearColor::White;
}

void URTSPresentationSubsystem::ApplyProfile(const FRTSPresentationProfile& Profile,
    const URTSThemeDefinition* Theme,const URTSAssetLibrary* Library)
{
    if (GetWorld()->GetNetMode()==NM_DedicatedServer) return;
    CommandHUD=Profile.CommandHUD;
    TacticalMap=nullptr;
    Styles.Reset();
    Cues.Reset();
    Sounds.Reset();
    Assets.Reset();
    Palette.Reset();
    if (Theme && Library && Theme->ValidateTheme(Library).IsEmpty())
    {
        Palette={Theme->Hull,Theme->Trim,Theme->LocalTeam,Theme->OtherTeam,Theme->Lamp};
        auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
        for (const auto& Row:Library->Assets)
            if (Row.bRequired || (!Row.Asset.IsNull() && Registry.GetAssetByObjectPath(Row.Asset.ToSoftObjectPath()).IsValid()))
                Assets.Add(Row.AssetId.ToLower(),Row);
        for (const auto& Model:Theme->Models)
        {
            auto& Style=Styles.FindOrAdd(Model.TypeKey);
            Style.TypeKey=Model.TypeKey;
            Style.Scale=Model.Scale;
            if (const auto* Asset=Assets.Find(Model.MeshId.ToLower()))
            {
                Style.Mesh=TSoftObjectPtr<UStaticMesh>(Asset->Asset.ToSoftObjectPath());
                Style.bTeamTint=Model.bTeamTint;
                Style.bAlignToGround=Model.bAlignToGround;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("RTS theme id=%s library=%s models=%d"),*Theme->ThemeId,*Library->LibraryId,Theme->Models.Num());
    }
    if (Profile.Validate().IsEmpty())
    {
        TacticalMap=Profile.TacticalMap;
        for (const auto& Asset:Profile.Audio) Sounds.Add(Asset->Cue,Asset);
        for (const auto& Asset:Profile.Effects) Cues.Add(Asset->Cue,Asset);
        for (const auto& Row:Profile.Overrides)
        {
            auto& Style=Styles.FindOrAdd(Row.TypeKey);
            Style.TypeKey=Row.TypeKey;
            Style.Scale=Row.Scale;
            if (!Row.Mesh.IsNull()) Style=Row;
        }
    }
    for (const auto& Pair:Styles) RequestMesh(Pair.Value.Mesh);
    Changed.Broadcast(FSoftObjectPath());
}

void URTSPresentationSubsystem::RequestMesh(const TSoftObjectPtr<UStaticMesh>& Mesh)
{
    RequestPath(Mesh.ToSoftObjectPath());
}

UObject* URTSPresentationSubsystem::RequestAsset(const FString& Id,ERTSAssetKind Kind)
{
    const auto* Row=Assets.Find(Id.ToLower());
    if (!Row || Row->Kind!=Kind || Row->Asset.IsNull()) return nullptr;
    RequestPath(Row->Asset.ToSoftObjectPath());
    auto* Object=Row->Asset.Get();
    return Object && Object->IsA(Row->ExpectedClass()) ? Object : nullptr;
}

void URTSPresentationSubsystem::RequestPath(const FSoftObjectPath& Path)
{
    if (GetWorld()->GetNetMode()==NM_DedicatedServer || !Path.IsValid() || Loads.Contains(Path)) return;
    // Retain the handle for the lifetime of this world, including across replay seeks.
    auto Handle=UAssetManager::GetStreamableManager().RequestAsyncLoad(Path,
        FStreamableDelegate::CreateUObject(this,&URTSPresentationSubsystem::Loaded,Path));
    Loads.Add(Path,MoveTemp(Handle));
}

void URTSPresentationSubsystem::Loaded(FSoftObjectPath Path)
{
    if (!Loads.Contains(Path)) return;
    if (auto* Object=Path.ResolveObject())
    {
        if (Object->IsA<UStaticMesh>()) Changed.Broadcast(Path);
        for (const auto& Pair:Assets)
            if (Pair.Value.Asset.ToSoftObjectPath()==Path)
            {
                AssetReady.Broadcast(Path);
                return;
            }
    }
    else UE_LOG(LogTemp,Warning,TEXT("RTS presentation using fallback for %s"),*Path.ToString());
}

void URTSPresentationSubsystem::Deinitialize()
{
    Sounds.Reset();
    MixChanged.Clear();
    Cues.Reset();
    Changed.Clear();
    AssetReady.Clear();
    Assets.Reset();
    Palette.Reset();
    for (auto& Pair:Loads)
        if (Pair.Value) Pair.Value->CancelHandle();
    Loads.Reset();
    Styles.Reset();
    UE_LOG(LogTemp,Verbose,TEXT("RTS presentation lifecycle=stopped"));
    Super::Deinitialize();
}
