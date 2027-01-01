#include "RTSGameDefinition.h"
#include "RTSEntityCatalog.h"
#include "RTSMissionCatalog.h"
#include "RTSSimulationArchive.h"
#include "RTSTerrainDefinition.h"
#include "RTSWorldDefinition.h"
#include "Engine/World.h"

FString FRTSGameEntry::ComposeScenario(rts::MissionDefinition& Out,uint64& Signature) const
{
    if (Target!=ERTSGameTarget::Mission || MapId.IsEmpty() || ScenarioCatalog.IsEmpty())
        return TEXT("A scenario requires a mission, catalog and map");
    rts::MissionDefinition Source;
    FString Error=ReadMission(TargetId,Source);
    if (!Error.IsEmpty()) return Error;
    if (Source.schema!=2 || Source.map!="/Engine/Maps/Entry")
        return TEXT("Expected a schema 2 Entry mission");
    const URTSEntityCatalog* Catalog=nullptr;
    const URTSMapDefinition* Layout=nullptr;
    Error=URTSEntityCatalog::Resolve(ScenarioCatalog,Catalog);
    if (Error.IsEmpty()) Error=Catalog->ValidateCatalog();
    if (Error.IsEmpty()) Error=URTSMapDefinition::Resolve(MapId,Layout);
    if (Error.IsEmpty()) Error=Layout->ValidateMap(Catalog);
    if (!Error.IsEmpty()) return Error;
    if (Catalog->MatchPlayers || Catalog->ObjectiveKey)
        return TEXT("Scenario roster conflicts with catalog match settings");
    if (!Source.outcomes.empty() && !Catalog->VictoryRule.IsEmpty())
        return TEXT("Choose one owner for mission outcomes");
    const auto* Environment=Layout->Environment.Get();
    auto Point=[](const FVector& P){return rts::Vector3{P.X,P.Y,P.Z};};
    std::vector<rts::ScenarioSeat> Players;
    int32 Humans=0;
    for (const auto& Seat:Seats)
    {
        const auto* Start=Layout->Starts.FindByPredicate([&](const auto& Row){
            return Row.StartId.Equals(Seat.StartId,ESearchCase::IgnoreCase);
        });
        if (!Start) return TEXT("Unknown start ")+Seat.StartId;
        if (!Seat.bPassive) ++Humans;
        Players.push_back({TCHAR_TO_UTF8(*Seat.SlotId),TCHAR_TO_UTF8(*Start->StartId),
            Point(Start->Position),Point(Start->Camera),Seat.bPassive});
    }
    if (!Humans || (Humans>1 && Access!=ERTSGameAccess::Host))
        return TEXT("Expected a human slot and Host access for multiple humans");
    std::map<int,int> Bindings;
    for (const auto& Pair:TypeBindings)
    {
        const auto* Type=Catalog->Types.FindByPredicate([&](const auto& Item){
            return CastChecked<URTSCatalogEntity>(Item)->EntityId.Equals(Pair.Value,ESearchCase::IgnoreCase);
        });
        if (!Type || Pair.Key<=0) return TEXT("Unknown scenario type binding ")+Pair.Value;
        Bindings.emplace(Pair.Key,(*Type)->Key);
    }
    const FString Level=Environment->Level.ToSoftObjectPath().GetLongPackageName();
    rts::MissionDefinition Bound;
    auto Problem=rts::composeScenario(Source,TCHAR_TO_UTF8(*Level),Players,Bindings,Bound);
    if (!Problem.empty()) return UTF8_TO_TCHAR(Problem.c_str());

    // Validate the resolved mission against an isolated model, including the actual deployment tick.
    auto Preview=MakeUnique<rts::SimulationState>();
    auto& Model=Preview->model;
    std::vector<rts::Definition> Types;
    for (const auto& Asset:Catalog->Types) Types.push_back(Asset->ToDefinition());
    std::vector<rts::Barrier> Obstacles;
    for (const auto& Area:Catalog->BlockedAreas)
        Obstacles.push_back({Area.Lower.X,Area.Lower.Y,Area.Upper.X,Area.Upper.Y});
    const rts::Bounds Bounds{Point(Environment->Lower),Point(Environment->Upper)};
    TMap<int32,FString> Labels;
    if (!Model.configure(Catalog->Hertz,Types,Bounds,Obstacles,Catalog->NavigationClearance) ||
        (Layout->Terrain && !Model.bindSurface(Layout->Terrain->MakeSurface(),Layout->Starts.Num())) ||
        !RTSConfigureEconomy(Catalog,Model,Labels)) return TEXT("Incompatible world, terrain or economy");
    rts::RuleBook Book;
    Error=Catalog->CompileRules(Book);
    if (!Error.IsEmpty()) return Error;
    if (!ScenarioAI.IsEmpty() && (!Bound.headquartersMatch || Bound.slots.size()!=2 ||
        Bound.slots[0].passive || !Bound.slots[1].passive))
        return TEXT("Scenario AI requires a human first and passive second headquarters seat");
    Problem=Model.bindRules(Book);
    rts::SightRules Vision;
    Error=BindScenarioAI(Model,Vision);
    if (!Error.IsEmpty()) return Error;
    if (Problem.empty()) Problem=Preview->mission.initialize(Bound,Model,Bound.map);
    if (!Problem.empty()) return UTF8_TO_TCHAR(Problem.c_str());
    const uint64 Fingerprint=rts::SimulationArchive::content(*Preview);
    if (!Fingerprint) return TEXT("Cannot fingerprint scenario");
    int Owner=0;
    for (const auto& Slot:Bound.slots)
        if (!Slot.passive && !Preview->mission.admit(++Owner,Model,Slot.id))
            return TEXT("Cannot deploy scenario slot ")+FString(UTF8_TO_TCHAR(Slot.id.c_str()));
    if (Preview->mission.waiting()) return TEXT("Incomplete scenario roster");
    if (Model.usesCatalogAI())
    {
        const auto OwnerId=Preview->mission.owner(1);
        bool Fighter=false,Trainer=false,Builder=false;
        for (const auto& Pair:Model.state())
        {
            if (Pair.second.owner!=OwnerId) continue;
            const auto& Spec=*Model.definition(Pair.second.key);
            Fighter|=!Spec.spatial.stationary && Spec.supports(rts::Capability::Attack);
            Builder|=Spec.supports(rts::Capability::Build);
            Trainer|=Spec.attributes.productKey && Model.definition(Spec.attributes.productKey)->supports(rts::Capability::Attack);
        }
        if (!Fighter && !(Model.computerProfile().strategic() && Trainer))
            return TEXT("Scenario AI needs a mobile fighter or a producer of fighters");
        if (Model.computerProfile().strategic() && !Trainer && !Builder)
            return TEXT("Strategic AI needs a producer or builder");
    }
    Signature=Fingerprint;
    Out=std::move(Bound);
    return {};
}
