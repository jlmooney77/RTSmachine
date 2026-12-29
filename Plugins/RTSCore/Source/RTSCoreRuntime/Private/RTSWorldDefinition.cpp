#include "RTSWorldDefinition.h"
#include "RTSEntityCatalog.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"

namespace RTSWorldRules
{
rts::Vector3 Point(const FVector& V) { return {V.X,V.Y,V.Z}; }
}

FString URTSWorldDefinition::ValidateWorld() const
{
    using namespace RTSWorldRules;
    if (!rts::missionName(TCHAR_TO_UTF8(*WorldId)) || !rts::Bounds{Point(Lower),Point(Upper)}.valid())
        return TEXT("Expected a world ID and finite increasing XYZ bounds");
    const auto Path=Level.ToSoftObjectPath();
    const FString Package=Path.GetLongPackageName();
    if (!Package.StartsWith(TEXT("/Game/Levels/")) || !Path.GetSubPathString().IsEmpty() ||
        !FPackageName::DoesPackageExist(Package))
        return TEXT("Choose a saved level under /Game/Levels");
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
#if WITH_EDITOR
    if (!Registry.GetAssetByObjectPath(Path).IsValid()) Registry.ScanPathsSynchronous({TEXT("/Game/Levels")});
#endif
    if (Registry.GetAssetByObjectPath(Path).AssetClassPath!=UWorld::StaticClass()->GetClassPathName())
        return TEXT("Expected a registered Unreal world at ")+Path.ToString();
    return {};
}

FString URTSMapDefinition::ValidateMap(const URTSEntityCatalog* Catalog) const
{
    using namespace RTSWorldRules;
    if (!rts::missionName(TCHAR_TO_UTF8(*MapId)) || !Environment || Starts.IsEmpty() || Starts.Num()>64)
        return TEXT("Expected a map ID, world and 1 to 64 starts");
    const FString Problem=Environment->ValidateWorld();
    if (!Problem.IsEmpty()) return Problem;
    const rts::Bounds Bounds{Point(Environment->Lower),Point(Environment->Upper)};
    double Radius=0.;
    if (Catalog)
    {
        if (Catalog->Types.IsEmpty() || Catalog->MatchPlayers>Starts.Num())
            return TEXT("Insufficient map starts or empty catalog");
        for (const auto& Type:Catalog->Types)
            if (!Type || !Type->ToDefinition().spatial.valid(Bounds))
                return TEXT("Catalog spawn outside world bounds");
        Radius=Catalog->Types[0]->FootprintHalfWidth;
    }
    TSet<FString> Names;
    for (int32 I=0;I<Starts.Num();++I)
    {
        const auto& Row=Starts[I];
        if (!rts::missionName(TCHAR_TO_UTF8(*Row.StartId)) || Names.Contains(Row.StartId.ToLower()))
            return TEXT("Missing or duplicate start ID");
        Names.Add(Row.StartId.ToLower());
        const auto P=Point(Row.Position);
        if (!Bounds.contains(P) || !Bounds.contains(Point(Row.Camera)) ||
            !Bounds.contains({P.x-Radius,P.y-Radius,P.z}) || !Bounds.contains({P.x+Radius,P.y+Radius,P.z}))
            return TEXT("Start, footprint or camera outside world: ")+Row.StartId;
        for (int32 J=0;J<I;++J)
        {
            const FVector Delta=Row.Position-Starts[J].Position;
            if (FMath::Max(FMath::Abs(Delta.X),FMath::Abs(Delta.Y))<=2.*Radius)
                return TEXT("Overlapping starts: ")+Row.StartId;
        }
        if (!Catalog) continue;
        if (!Catalog->Types[0]->ToDefinition().spatial.allows(P))
            return TEXT("Starter altitude rejected: ")+Row.StartId;
        const double Margin=FMath::Max(Radius,Catalog->NavigationClearance);
        for (const auto& Block:Catalog->BlockedAreas)
            if (P.x>=Block.Lower.X-Margin && P.x<=Block.Upper.X+Margin &&
                P.y>=Block.Lower.Y-Margin && P.y<=Block.Upper.Y+Margin)
                return TEXT("Blocked start: ")+Row.StartId;
    }
    return {};
}
