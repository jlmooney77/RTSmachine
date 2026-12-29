#include "RTSPresentationSubsystem.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"

FString FRTSPresentationProfile::Validate() const
{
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

void URTSPresentationSubsystem::ApplyProfile(const FRTSPresentationProfile& Profile)
{
    if (GetWorld()->GetNetMode()==NM_DedicatedServer) return;
    Styles.Reset();
    if (Profile.Validate().IsEmpty())
    {
        for (const auto& Row:Profile.Overrides)
        {
            Styles.Add(Row.TypeKey,Row);
            RequestMesh(Row.Mesh);
        }
    }
    Changed.Broadcast(FSoftObjectPath());
}

void URTSPresentationSubsystem::RequestMesh(const TSoftObjectPtr<UStaticMesh>& Mesh)
{
    const auto Path=Mesh.ToSoftObjectPath();
    if (GetWorld()->GetNetMode()==NM_DedicatedServer || !Path.IsValid() || Loads.Contains(Path)) return;
    // Retain the handle for the lifetime of this world, including across replay seeks.
    auto Handle=UAssetManager::GetStreamableManager().RequestAsyncLoad(Path,
        FStreamableDelegate::CreateUObject(this,&URTSPresentationSubsystem::Loaded,Path));
    Loads.Add(Path,MoveTemp(Handle));
}

void URTSPresentationSubsystem::Loaded(FSoftObjectPath Path)
{
    if (!Loads.Contains(Path)) return;
    if (Cast<UStaticMesh>(Path.ResolveObject())) Changed.Broadcast(Path);
    else UE_LOG(LogTemp,Warning,TEXT("RTS presentation using fallback for %s"),*Path.ToString());
}

void URTSPresentationSubsystem::Deinitialize()
{
    Changed.Clear();
    for (auto& Pair:Loads)
        if (Pair.Value) Pair.Value->CancelHandle();
    Loads.Reset();
    Styles.Reset();
    Super::Deinitialize();
}
