#include "RTSEntityCatalog.h"
#include "RTSAnimation.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"

FString URTSCatalogEntity::ValidateEntity() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*EntityId)) || DisplayName.IsEmptyOrWhitespace())
        return TEXT("Expected a stable entity ID and display name");
    if (Key<=0 || LifetimeTicks<0 || !FMath::IsFinite(SpeedCmPerSecond) || SpeedCmPerSecond<=0 ||
        SpawnPosition.ContainsNaN() || (bRestrictZ && (!FMath::IsFinite(MinZ) || !FMath::IsFinite(MaxZ) ||
        MinZ>MaxZ || SpawnPosition.Z<MinZ || SpawnPosition.Z>MaxZ)))
        return TEXT("Invalid entity key, lifetime, speed or spawn coordinates");
    if (const char* Error=ToDefinition().invalidAttributes()) return UTF8_TO_TCHAR(Error);
    if (!FMath::IsFinite(VisualScale) || VisualScale<.01 || VisualScale>100.)
        return TEXT("Visual scale must be between 0.01 and 100");
    if (!VisualMesh.IsNull() && !IsRunningDedicatedServer())
    {
        const auto Path=VisualMesh.ToSoftObjectPath();
        const auto Package=Path.GetLongPackageName();
        if (Package.StartsWith(TEXT("/Game/Themes/"))) return TEXT("Use shared meshes or a theme model override");
        auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
#if WITH_EDITOR
        if (!Registry.GetAssetByObjectPath(Path).IsValid() && FPackageName::DoesPackageExist(Package))
            Registry.ScanPathsSynchronous({FPackageName::GetLongPackagePath(Package)});
#endif
        if (!Registry.GetAssetByObjectPath(Path).IsInstanceOf(UStaticMesh::StaticClass()))
            return TEXT("Missing or invalid static mesh ")+Path.ToString();
    }
    if (Animation)
    {
        const FString Error=Animation->ValidateAnimation();
        if (!Error.IsEmpty()) return Error;
    }
    TSet<int32> Seen;
    for (const auto& Cost:Costs)
    {
        if (Cost.ResourceKey<=0 || Cost.Amount<=0 || Seen.Contains(Cost.ResourceKey))
            return TEXT("Expected positive, unique resource costs");
        Seen.Add(Cost.ResourceKey);
    }
    return {};
}

FString URTSEntityCatalog::ValidateCatalog() const
{
    if (SchemaVersion!=1 || !rts::missionName(TCHAR_TO_UTF8(*CatalogId)) || Types.IsEmpty())
        return TEXT("Expected schema 1, a catalog ID and at least one type");
    TSet<FString> Ids;
    TSet<int32> Keys;
    std::vector<rts::Definition> Definitions;
    for (const auto& Item:Types)
    {
        const auto* Type=Cast<URTSCatalogEntity>(Item);
        if (!Type) return TEXT("Every slot requires an RTS Catalog Entity");
        const FString Problem=Type->ValidateEntity();
        if (!Problem.IsEmpty()) return Type->EntityId+TEXT(": ")+Problem;
        if (Keys.Contains(Type->Key) || Ids.Contains(Type->EntityId.ToLower()))
            return TEXT("Duplicate entity ID or key for ")+Type->EntityId;
        Keys.Add(Type->Key);
        Ids.Add(Type->EntityId.ToLower());
        Definitions.push_back(Type->ToDefinition());
    }
    std::vector<rts::Barrier> Barriers;
    for (const auto& Area:BlockedAreas)
        Barriers.push_back({Area.Lower.X,Area.Lower.Y,Area.Upper.X,Area.Upper.Y});
    const rts::Bounds Bounds{{WorldMin.X,WorldMin.Y,WorldMin.Z},{WorldMax.X,WorldMax.Y,WorldMax.Z}};
    auto Model=MakeUnique<rts::Model>();
    if (!Model->configure(Hertz,Definitions,Bounds,Barriers,NavigationClearance,MatchPlayers,ObjectiveKey))
        return TEXT("Invalid bounds, spawn, barriers, clock, match rules or mobile product reference");
    if (MatchPlayers>AdditionalStarts.Num()+1) return TEXT("Insufficient catalog starts");
    TArray<FVector> Starts{Types[0]->SpawnPosition};
    for (const auto& Point:AdditionalStarts)
    {
        const rts::Vector3 Position{Point.X,Point.Y,Point.Z};
        if (!Bounds.contains(Position) || !Definitions.front().spatial.allows(Position) || Starts.Contains(Point))
            return TEXT("Invalid or duplicate catalog start");
        Starts.Add(Point);
    }
    TMap<int32,FString> Names;
    if (!RTSConfigureEconomy(this,*Model,Names)) return TEXT("Invalid resources or prices");
    for (const auto& Type:Definitions)
    {
        if ((Type.buildWork && !Model->economy().price(Type.key)) ||
            (Type.attributes.productKey && !Model->economy().price(Type.attributes.productKey)))
            return FString::Printf(TEXT("Type %d needs a priced building or product"),Type.key);
        if (Type.depositKey && !Names.Contains(Type.depositKey)) return TEXT("Unknown deposit resource");
    }
    return {};
}
