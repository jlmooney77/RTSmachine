#include "RTSEntityCatalog.h"
#include "RTSAnimation.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"

FString URTSCapabilityDefinition::ValidateCapability() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*CapabilityId))) return TEXT("Invalid capability ID");
    bool Valid=false;
    switch (Kind)
    {
    case ERTSPartKind::Mobility: Valid=FMath::IsFinite(SpeedCmPerSecond) && SpeedCmPerSecond>0; break;
    case ERTSPartKind::Harvest: Valid=CargoCapacity>0 && GatherRate>0; break;
    case ERTSPartKind::Builder: Valid=BuildRate>0; break;
    case ERTSPartKind::Weapon: Valid=Damage>0 && CooldownTicks>0 && FMath::IsFinite(RangeCm) && RangeCm>0; break;
    case ERTSPartKind::Production: Valid=ProductionTicks>0; break;
    case ERTSPartKind::Deposit: Valid=DepositKey>0 && InitialStock>0; break;
    case ERTSPartKind::Storage: Valid=true; break;
    case ERTSPartKind::Construction: Valid=BuildWork>0 && FMath::IsFinite(FootprintHalfWidth) && FootprintHalfWidth>0; break;
    default: return TEXT("Unknown capability kind");
    }
    if (!Valid) return CapabilityId+TEXT(" requires positive finite values");
    return {};
}

FString URTSCatalogEntity::Compose(rts::Definition& Out) const
{
    auto Result=Super::ToDefinition();
    auto& Stats=Result.attributes;
    if (!Capabilities.IsEmpty())
    {
        if (bStationary || SpeedCmPerSecond!=500 || CargoCapacity || GatherRate || BuildRate || ProductKey ||
            ProductionTicks!=40 || Damage || CooldownTicks || RangeCm!=0 || DepositKey || InitialStock ||
            bStorage || BuildWork || FootprintHalfWidth!=0)
            return TEXT("Reset flat capability fields before composing an entity");
        Result.spatial.stationary=true;
    }
    TSet<ERTSPartKind> Kinds;
    TSet<FString> Ids;
    for (const auto& Part:Capabilities)
    {
        if (!Part) return TEXT("Missing capability");
        const FString Error=Part->ValidateCapability();
        if (!Error.IsEmpty()) return Error;
        const FString Id=Part->CapabilityId.ToLower();
        if (Ids.Contains(Id) || Kinds.Contains(Part->Kind)) return TEXT("Duplicate capability ID or kind ")+Id;
        Ids.Add(Id);
        Kinds.Add(Part->Kind);
        switch (Part->Kind)
        {
        case ERTSPartKind::Mobility:
            Result.spatial.stationary=false;
            Result.speed=Part->SpeedCmPerSecond;
            break;
        case ERTSPartKind::Harvest:
            Stats.cargoCapacity=Part->CargoCapacity;
            Stats.gatherRate=Part->GatherRate;
            break;
        case ERTSPartKind::Builder: Stats.buildRate=Part->BuildRate; break;
        case ERTSPartKind::Weapon:
            Stats.damage=Part->Damage;
            Stats.cooldownTicks=Part->CooldownTicks;
            Stats.rangeCm=Part->RangeCm;
            break;
        case ERTSPartKind::Production:
            if (!Product || Product==this || Product->Key<=0) return TEXT("Expected a distinct product entity");
            Stats.productKey=Product->Key;
            Result.productionTicks=Part->ProductionTicks;
            break;
        case ERTSPartKind::Storage: Result.storage=true; break;
        case ERTSPartKind::Construction:
            Result.buildWork=Part->BuildWork;
            Result.halfWidth=Part->FootprintHalfWidth;
            break;
        case ERTSPartKind::Deposit:
            Result.depositKey=Part->DepositKey;
            Result.stock=Part->InitialStock;
            break;
        }
    }
    if (Product && !Kinds.Contains(ERTSPartKind::Production)) return TEXT("Product requires Production");
    if (!Capabilities.IsEmpty() && Result.depositKey && (Stats.productKey || Stats.damage))
        return TEXT("Deposits cannot produce or attack");
    if (const char* Error=Result.invalidAttributes()) return UTF8_TO_TCHAR(Error);
    Out=Result;
    return {};
}

rts::Definition URTSCatalogEntity::ToDefinition() const
{
    rts::Definition Result{0,0};
    Compose(Result);
    return Result;
}

FString URTSCatalogEntity::ValidateEntity() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*EntityId)) || DisplayName.IsEmptyOrWhitespace())
        return TEXT("Expected a stable entity ID and display name");
    if (Key<=0 || LifetimeTicks<0 || !FMath::IsFinite(SpeedCmPerSecond) || SpeedCmPerSecond<=0 ||
        SpawnPosition.ContainsNaN() || (bRestrictZ && (!FMath::IsFinite(MinZ) || !FMath::IsFinite(MaxZ) ||
        MinZ>MaxZ || SpawnPosition.Z<MinZ || SpawnPosition.Z>MaxZ)))
        return TEXT("Invalid entity key, lifetime, speed or spawn coordinates");
    rts::Definition Result{0,0};
    const FString Problem=Compose(Result);
    if (!Problem.IsEmpty()) return Problem;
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

const FRTSOrderBinding* URTSEntityCatalog::FindOrder(const FString& Id) const
{
    return Orders.FindByPredicate([&](const auto& Row){return Row.OrderId.Equals(Id,ESearchCase::IgnoreCase);});
}

FString URTSEntityCatalog::CompileRules(rts::RuleBook& Out) const
{
    if (Conditions.Num()>64 || ProductionRules.Num()>64 || Studies.Num()>64)
        return TEXT("Rules, production gates and studies each allow 64 entries");
    const auto Key=[](const FString& Id){return rts::missionKey(TCHAR_TO_UTF8(*Id));};
    rts::RuleBook Book;
    for (const auto& Row:Conditions)
    {
        if (Row.Tests.IsEmpty() || Row.Tests.Num()>16) return TEXT("Expected 1-16 tests for ")+Row.RuleId;
        rts::MatchRule Rule{Row.bAny,{}};
        for (const auto& Test:Row.Tests)
            Rule.tests.push_back({static_cast<rts::MatchFact>(Test.Fact),Test.Key,Test.Minimum,
                Key(Test.Technology),Test.bNegate});
        if (!Book.rules.emplace(Key(Row.RuleId),std::move(Rule)).second)
            return TEXT("Duplicate rule ")+Row.RuleId;
    }
    for (const auto& Gate:ProductionRules)
        if (!Book.production.emplace(Gate.ProductKey,Key(Gate.RuleId)).second)
            return TEXT("Duplicate product gate");
    for (const auto& Study:Studies)
        if (!Book.studies.emplace(Key(Study.TechnologyId),
            rts::Study{Study.ResourceKey,Study.Cost,Study.Ticks,Key(Study.RuleId)}).second)
            return TEXT("Duplicate technology ")+Study.TechnologyId;
    Book.victory=Key(VictoryRule);
    Out=std::move(Book);
    return {};
}

FString URTSEntityCatalog::ValidateCatalog() const
{
    if (SchemaVersion!=1 || !rts::missionName(TCHAR_TO_UTF8(*CatalogId)) || Types.IsEmpty())
        return TEXT("Expected schema 1, a catalog ID and at least one type");
    TSet<FString> Ids;
    TMap<FString,const URTSCapabilityDefinition*> Parts;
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
        if (Type->Product && !Types.Contains(Type->Product.Get())) return TEXT("Product outside catalog");
        for (const auto& Part:Type->Capabilities)
        {
            const FString Id=Part->CapabilityId.ToLower();
            auto& Known=Parts.FindOrAdd(Id);
            if (Known && Known!=Part.Get()) return TEXT("Conflicting capability assets ")+Id;
            Known=Part.Get();
        }
        Keys.Add(Type->Key);
        Ids.Add(Type->EntityId.ToLower());
        Definitions.push_back(Type->ToDefinition());
    }
    TSet<FString> OrderIds;
    for (const auto& Row:Orders)
    {
        const auto* Rule=Row.Rule();
        if (!Rule || !rts::missionName(TCHAR_TO_UTF8(*Row.OrderId)) || OrderIds.Contains(Row.OrderId.ToLower()))
            return TEXT("Invalid order ID, duplicate or unknown verb for ")+Row.OrderId;
        OrderIds.Add(Row.OrderId.ToLower());
        if (Rule->action==rts::Action::Build ?
            (!Row.Building || !Types.Contains(Row.Building.Get()) || !Row.Building->ToDefinition().buildWork) :
            Row.Building!=nullptr) return TEXT("Expected a local building only for Build on ")+Row.OrderId;
        if (std::none_of(Definitions.begin(),Definitions.end(),[Rule](const auto& D){return Rule->allows(D);}))
            return TEXT("No capable type for ")+Row.OrderId;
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
    FString EconomyError=TEXT("Invalid resources, prices or conversion rates");
    if (!RTSConfigureEconomy(this,*Model,Names,&EconomyError)) return EconomyError;
    rts::RuleBook Book;
    const FString RuleError=CompileRules(Book);
    if (!RuleError.IsEmpty()) return RuleError;
    const auto Binding=Model->bindRules(Book);
    if (!Binding.empty()) return UTF8_TO_TCHAR(Binding.c_str());
    for (const auto& Type:Definitions)
    {
        if ((Type.buildWork && !Model->economy().price(Type.key)) ||
            (Type.attributes.productKey && !Model->economy().price(Type.attributes.productKey)))
            return FString::Printf(TEXT("Type %d needs a priced building or product"),Type.key);
        if (Type.depositKey && !Names.Contains(Type.depositKey)) return TEXT("Unknown deposit resource");
    }
    return {};
}
