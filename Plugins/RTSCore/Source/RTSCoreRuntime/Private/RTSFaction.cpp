#include "RTSFaction.h"
#include "RTSBalance.h"
#include "HAL/IConsoleManager.h"
#include "RTSFactionDefinition.h"
#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

namespace
{
TArray<FAssetData> FactionAssets(const TCHAR* Root,const UClass* Class)
{
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
#if WITH_EDITOR
    Registry.ScanPathsSynchronous({FString(Root)});
#endif
    TArray<FAssetData> Rows;
    Registry.GetAssetsByPath(FName(Root),Rows,true);
    Rows.RemoveAll([&](const FAssetData& Row){return Row.AssetClassPath!=Class->GetClassPathName();});
    Rows.Sort([](const auto& A,const auto& B){return A.PackageName.LexicalLess(B.PackageName);});
    return Rows;
}

rts::Faction ReadFaction(const URTSFactionDefinition& Asset)
{
    rts::Faction Data;
    Data.schema=Asset.SchemaVersion;
    Data.id=TCHAR_TO_UTF8(*Asset.FactionId);
    Data.title=TCHAR_TO_UTF8(*Asset.DisplayName.ToString());
    Data.resources={{1,Asset.Loadout.Metal},{2,Asset.Loadout.Energy}};
    auto Copy=[](const TArray<int32>& Keys,std::vector<int>& To)
    {
        To.clear();
        for (int32 Key:Keys) To.push_back(Key);
    };
    Copy(Asset.Loadout.StartingUnits,Data.starters);
    Copy(Asset.Units,Data.units);
    Copy(Asset.Buildings,Data.buildings);
    Copy(Asset.Construction,Data.builds);
    Copy(Asset.Production,Data.products);
    for (const auto& Id:Asset.Technologies) Data.technologies.emplace_back(TCHAR_TO_UTF8(*Id));
    for (const auto& Id:Asset.Abilities) Data.abilities.emplace_back(TCHAR_TO_UTF8(*Id));
    return Data;
}

rts::AIProfile ReadProfile(const URTSAIProfileDefinition* Asset)
{
    rts::AIProfile Profile={TCHAR_TO_UTF8(*Asset->ProfileId),Asset->DecisionTicks,Asset->OrdersPerDecision,Asset->EngagementCm};
    Profile.wave=Asset->AttackWaveSize;
    auto Position=[](const FVector& V){ return rts::Vector3{V.X,V.Y,V.Z}; };
    Profile.factory=Position(Asset->FactorySite);
    Profile.outpost=Position(Asset->OutpostSite);
    Profile.rally=Position(Asset->AssemblyPoint);
    for (const auto& Tech:Asset->ResearchOrder) Profile.research.emplace_back(TCHAR_TO_UTF8(*Tech));
    for (const auto& Point:Asset->Posts) Profile.posts.push_back({Point.X,Point.Y,Point.Z});
    return Profile;
}

rts::GameModeRules ReadMode(const URTSGameModeDefinition* Asset)
{
    return {TCHAR_TO_UTF8(*Asset->ModeId),static_cast<rts::VictoryMode>(Asset->Victory),
        TCHAR_TO_UTF8(*Asset->HillTerritory),Asset->HoldTicks};
}

struct FactionLibrary
{
    rts::FactionCatalog Catalog;
    TMap<FString,FLinearColor> Colors;
    TMap<FString,FString> Descriptions;
    FString Load(const rts::Model& Model)
    {
        std::map<std::string,rts::StatusEffect> Effects;
        for (const auto& Row:FactionAssets(TEXT("/Game/StatusEffects"),URTSStatusEffectDefinition::StaticClass()))
        {
            const auto* Asset=Cast<URTSStatusEffectDefinition>(Row.GetAsset());
            if (!Asset) return TEXT("Unreadable status ")+Row.PackageName.ToString();
            rts::StatusEffect Data{TCHAR_TO_UTF8(*Asset->StatusId),Asset->DurationTicks,Asset->MaxStacks,
                Asset->PulseInterval,Asset->HealthPerPulse,Asset->SpeedPercent,Asset->ProtectionPercent,
                Asset->bHarmful,Asset->SchemaVersion};
            if (!Data.valid() || !Effects.emplace(rts::missionKey(Data.id),Data).second)
                return TEXT("Invalid or duplicate status ")+Asset->StatusId;
        }
        rts::AbilityBook Abilities;
        for (const auto& Row:FactionAssets(TEXT("/Game/Abilities"),URTSAbilityDefinition::StaticClass()))
        {
            const auto* Asset=Cast<URTSAbilityDefinition>(Row.GetAsset());
            if (!Asset) return TEXT("Unreadable ability ")+Row.PackageName.ToString();
            rts::Ability Data{TCHAR_TO_UTF8(*Asset->AbilityId),Asset->UnitKey,
                static_cast<rts::AbilityEffect>(Asset->Effect),Asset->Amount,Asset->RangeCm,
                Asset->CastTicks,Asset->CooldownTicks,{},Asset->ThresholdPercent,Asset->SchemaVersion};
            if (!Asset->StatusId.IsEmpty())
            {
                const auto It=Effects.find(rts::missionKey(TCHAR_TO_UTF8(*Asset->StatusId)));
                if (It==Effects.end()) return TEXT("Unknown status ")+Asset->StatusId;
                Data.status=It->second;
            }
            if (Asset->Metal) Data.costs[1]=Asset->Metal;
            if (Asset->Energy) Data.costs[2]=Asset->Energy;
            const auto* Type=Model.definition(Data.unit);
            if (!Type || Type->spatial.stationary || Type->lifetime || !Data.valid(Model.economy()) ||
                !Abilities.emplace(rts::missionKey(Data.id),Data).second)
                return TEXT("Invalid or duplicate ability ")+Asset->AbilityId;
        }
        std::map<std::string,rts::Upgrade> Upgrades;
        for (const auto& Row:FactionAssets(TEXT("/Game/Upgrades"),URTSUpgradeDefinition::StaticClass()))
        {
            const auto* Asset=Cast<URTSUpgradeDefinition>(Row.GetAsset());
            if (!Asset) return TEXT("Unreadable upgrade ")+Row.PackageName.ToString();
            rts::Upgrade Data{TCHAR_TO_UTF8(*Asset->UpgradeId),Asset->UnitKey,{},Asset->SchemaVersion};
            for (const auto& Mod:Asset->Modifiers)
                Data.modifiers.push_back({static_cast<rts::Stat>(Mod.Attribute),Mod.Flat,Mod.Percent});
            if (!rts::validUpgrade(Data,Model.definition(Data.unit)) ||
                !Upgrades.emplace(rts::missionKey(Data.id),Data).second)
                return TEXT("Invalid or duplicate upgrade ")+Asset->UpgradeId;
        }
        rts::TechnologyCatalog Techs;
        for (const auto& Row:FactionAssets(TEXT("/Game/Technologies"),URTSTechnologyDefinition::StaticClass()))
        {
            const auto* Asset=Cast<URTSTechnologyDefinition>(Row.GetAsset());
            if (!Asset) return TEXT("Unreadable technology ")+Row.PackageName.ToString();
            rts::Technology Tech;
            Tech.id=TCHAR_TO_UTF8(*Asset->TechnologyId);
            Tech.schema=Asset->SchemaVersion;
            Tech.ticks=Asset->ResearchTicks;
            if (Asset->Metal) Tech.costs[1]=Asset->Metal;
            if (Asset->Energy) Tech.costs[2]=Asset->Energy;
            for (const auto& Dep:Asset->Prerequisites) Tech.prerequisites.emplace_back(TCHAR_TO_UTF8(*Dep));
            for (int32 Key:Asset->UnlockUnits)
            {
                const auto* Type=Model.definition(Key);
                if (!Type || Type->spatial.stationary || !Model.economy().price(Key))
                    return TEXT("Invalid technology unit in ")+Asset->TechnologyId;
                Tech.unlocks.push_back(Key);
            }
            std::set<std::string> Granted;
            for (const auto& Ref:Asset->Upgrades)
            {
                const auto Key=rts::missionKey(TCHAR_TO_UTF8(*Ref));
                const auto It=Upgrades.find(Key);
                if (It==Upgrades.end() || !Granted.insert(Key).second)
                    return Asset->TechnologyId+TEXT(": invalid or duplicate upgrade ")+Ref;
                Tech.upgrades.push_back(It->second);
            }
            const auto Problem=Techs.add(Model.economy(),std::move(Tech));
            if (!Problem.empty()) return UTF8_TO_TCHAR(Problem.c_str());
        }
        const auto GraphError=Techs.validate();
        if (!GraphError.empty()) return UTF8_TO_TCHAR(GraphError.c_str());
        for (const auto& Row:FactionAssets(TEXT("/Game/Factions"),URTSFactionDefinition::StaticClass()))
        {
            const auto* Asset=Cast<URTSFactionDefinition>(Row.GetAsset());
            if (!Asset) return TEXT("Unreadable faction ")+Row.PackageName.ToString();
            auto Data=ReadFaction(*Asset);
            for (const auto& Ref:Data.abilities)
            {
                const auto It=Abilities.find(rts::missionKey(Ref));
                if (It==Abilities.end()) return Asset->FactionId+TEXT(": unknown ability ")+UTF8_TO_TCHAR(Ref.c_str());
                Data.book.insert(*It);
            }
            const auto Problem=Data.resolve(Techs);
            if (!Problem.empty()) return Asset->FactionId+TEXT(": ")+UTF8_TO_TCHAR(Problem.c_str());
            const auto Error=Catalog.add(Model,Data);
            if (!Error.empty()) return UTF8_TO_TCHAR(Error.c_str());
            Colors.Add(Asset->FactionId,Asset->Accent);
            Descriptions.Add(Asset->FactionId,Asset->Description.ToString());
        }
        return {};
    }
    FString Strategy(const FString& Id,FString& West,FString& East,rts::TeamRules* Rules=nullptr,rts::SightRules* Sight=nullptr,
        rts::Intelligence* Intel=nullptr,std::vector<rts::TerritorySpec>* Territories=nullptr,
        rts::NavigationRules* Navigation=nullptr,rts::FormationRules* Formation=nullptr,
        rts::AIProfile* Computer=nullptr,rts::GameModeRules* Mode=nullptr,
        const URTSStrategyDefinition* Draft=nullptr) const
    {
        const URTSStrategyDefinition* Match=Draft;
        for (const auto& Row:FactionAssets(TEXT("/Game/Strategies"),URTSStrategyDefinition::StaticClass()))
        {
            const auto* Asset=Cast<URTSStrategyDefinition>(Row.GetAsset());
            if (Asset && Asset==Draft) continue;
            if (!Asset) return TEXT("Unreadable strategy ")+Row.PackageName.ToString();
            if (!Asset->StrategyId.Equals(Id,ESearchCase::IgnoreCase)) continue;
            if (Match) return TEXT("Duplicate strategy ID ")+Id;
            Match=Asset;
        }
        if (!Match || Match->SchemaVersion!=1 || !rts::missionName(TCHAR_TO_UTF8(*Id)))
            return TEXT("Unknown or invalid strategy ")+Id;
        const auto& D=Match->Diplomacy;
        rts::TeamRules Teams;
        if (D.bEnabled)
        {
            Teams={TCHAR_TO_UTF8(*D.West.TeamId),TCHAR_TO_UTF8(*D.East.TeamId),
                static_cast<int>(D.Initial),D.bSharedVictory};
            if (!Teams.valid()) return TEXT("Invalid team definitions in ")+Id;
        }
        const auto& V=Match->Visibility;
        rts::SightRules Vision;
        if (V.bEnabled)
        {
            Vision={V.MobileRangeCm,V.BuildingRangeCm,V.MemoryTicks,V.bShareAlliedSight};
            for (const auto& Wall:V.Walls)
                Vision.walls.push_back({{Wall.Lower.X,Wall.Lower.Y,Wall.Upper.X,Wall.Upper.Y},Wall.TopCm});
            if (!Vision.valid() || (Vision.share && !D.bEnabled)) return TEXT("Invalid visibility in ")+Id;
        }
        std::vector<rts::TerritorySpec> Zones;
        for (const auto& Z:Match->Territories)
            Zones.push_back({TCHAR_TO_UTF8(*Z.TerritoryId),{{Z.Lower.X,Z.Lower.Y,Z.Lower.Z},
                {Z.Upper.X,Z.Upper.Y,Z.Upper.Z}},Z.CaptureTicks,Z.IncomeTicks,Z.ResourceKey,Z.Amount});
        if (!rts::validTerritories(Zones,{})) return TEXT("Invalid territories in ")+Id;
        rts::GameModeRules Selected;
        if (!Match->GameModeId.IsEmpty())
        {
            for (const auto& Row:FactionAssets(TEXT("/Game/GameModes"),URTSGameModeDefinition::StaticClass()))
            {
                const auto* Asset=Cast<URTSGameModeDefinition>(Row.GetAsset());
                if (!Asset) return TEXT("Unreadable game mode ")+Row.PackageName.ToString();
                if (!Asset->ModeId.Equals(Match->GameModeId,ESearchCase::IgnoreCase)) continue;
                if (Selected.enabled() || Asset->SchemaVersion!=1)
                    return TEXT("Duplicate or incompatible game mode ")+Match->GameModeId;
                Selected=ReadMode(Asset);
            }
            if (!Selected.valid() || (Selected.kind==rts::VictoryMode::Hill &&
                std::none_of(Zones.begin(),Zones.end(),[&](const auto& Zone){return Selected.scores(Zone);})))
                return TEXT("Missing or invalid game mode or hill territory in ")+Id;
        }
        if (Mode) *Mode=Selected;
        rts::NavigationRules Lanes;
        const auto& Nav=Match->Navigation;
        if (Nav.bEnabled)
        {
            Lanes={Nav.AirType,Nav.AltitudeCm,Nav.SpacingCm,Nav.YieldTicks};
            for (const auto& B:Nav.Ground) Lanes.ground.push_back({B.Lower.X,B.Lower.Y,B.Upper.X,B.Upper.Y});
            for (const auto& B:Nav.Air) Lanes.air.push_back({B.Lower.X,B.Lower.Y,B.Upper.X,B.Upper.Y});
            if (!Lanes.valid({})) return TEXT("Invalid navigation in ")+Id;
        }
        rts::FormationRules Pattern;
        if (Match->Formation.bEnabled)
        {
            Pattern.spacing=Match->Formation.SlotSpacingCm;
            if (!rts::parseShape(TCHAR_TO_UTF8(*Match->Formation.Pattern),Pattern.shape) || !Pattern.valid(Lanes))
                return TEXT("Invalid formation in ")+Id;
        }
        rts::AIProfile Profile;
        if (!Match->EastAIProfile.IsEmpty())
        {
            const auto* Seat=Catalog.find(TCHAR_TO_UTF8(*Match->EastFaction));
            if (!Vision.mobile || !Seat)
                return TEXT("AI requires visibility and an East faction in ")+Id;
            for (const auto& Row:FactionAssets(TEXT("/Game/AI"),URTSAIProfileDefinition::StaticClass()))
            {
                const auto* Asset=Cast<URTSAIProfileDefinition>(Row.GetAsset());
                if (!Asset) return TEXT("Unreadable AI profile ")+Row.PackageName.ToString();
                if (!Asset->ProfileId.Equals(Match->EastAIProfile,ESearchCase::IgnoreCase)) continue;
                if (Profile.enabled() || Asset->SchemaVersion!=1)
                    return TEXT("Duplicate or incompatible AI profile ")+Match->EastAIProfile;
                Profile=ReadProfile(Asset);
            }
            if (!Profile.valid({})) return TEXT("Missing or invalid AI profile ")+Match->EastAIProfile;
            if (Profile.strategic())
            {
                auto Has=[](const auto& List,int Key){ return std::find(List.begin(),List.end(),Key)!=List.end(); };
                if (!Has(Seat->starters,3) || !Has(Seat->builds,4) || !Has(Seat->builds,11) ||
                    !Has(Seat->products,5) || !Profile.supportsTree(Seat->tree))
                    return TEXT("Invalid strategic AI sites, research order or East loadout in ")+Id;
            }
            else if (std::find(Seat->starters.begin(),Seat->starters.end(),5)==Seat->starters.end())
                return TEXT("Tactical AI requires an East soldier in ")+Id;
        }
        if (Computer) *Computer=Profile;
        if (Formation) *Formation=Pattern;
        if (Navigation) *Navigation=std::move(Lanes);
        if (Territories) *Territories=std::move(Zones);
        if (Intel) *Intel={Match->Intelligence.bReportForeignCargo,Match->Intelligence.bReportForeignStatuses};
        if (Sight) *Sight=Vision;
        if (Rules) *Rules=Teams;
        West=Match->WestFaction;
        East=Match->EastFaction;
        for (const auto& Name:{West,East})
            if (!Catalog.find(TCHAR_TO_UTF8(*Name))) return TEXT("Unknown faction ")+Name;
        return {};
    }
};

FString Keys(const std::vector<int>& Values)
{
    TArray<FString> Names;
    for (int Key:Values) Names.Add(FString::FromInt(Key));
    return FString::Join(Names,TEXT(","));
}

FString LoadNativeLibrary(FactionLibrary& Library)
{
    rts::Model Model;
    if (!Model.configure(20,rts::referenceTypes()) || !rts::configureNativeEconomy(Model.economy()))
        return TEXT("Invalid native catalog");
    return Library.Load(Model);
}

FString InspectFaction(const FString& Id,const FString& Field)
{
    FactionLibrary Library;
    const auto Error=LoadNativeLibrary(Library);
    if (!Error.IsEmpty()) return Error;
    const auto* Data=Library.Catalog.find(TCHAR_TO_UTF8(*Id));
    if (!Data) return TEXT("Unknown faction ")+Id;
    const FString Name=UTF8_TO_TCHAR(Data->id.c_str());
    if (Field==TEXT("Validate")) return TEXT("Faction validation passed: ")+Name;
    if (Field==TEXT("Units")) return Name+TEXT(" units=")+Keys(Data->units)+TEXT(" production=")+Keys(Data->products);
    if (Field==TEXT("Buildings")) return Name+TEXT(" buildings=")+Keys(Data->buildings)+TEXT(" construction=")+Keys(Data->builds);
    return FString::Printf(TEXT("Faction id=%s title=%s metal=%d energy=%d starters=%s | %s"),*Name,
        UTF8_TO_TCHAR(Data->title.c_str()),Data->resources.at(1),Data->resources.at(2),
        *Keys(Data->starters),*Library.Descriptions.FindChecked(Name));
}
}

rts::AIProfile URTSAIProfileDefinition::ToProfile() const
{
    return ReadProfile(this);
}

bool URTSAIProfileDefinition::IsValidProfile() const
{
    return SchemaVersion==1 && ReadProfile(this).valid({});
}

bool URTSGameModeDefinition::IsValidMode() const
{
    return SchemaVersion==1 && ReadMode(this).valid();
}

FString URTSStrategyDefinition::ValidateLibrary()
{
    FactionLibrary Library;
    return LoadNativeLibrary(Library);
}

TArray<FString> URTSStrategyDefinition::StrategyIds()
{
    TArray<FString> Ids;
    for (const auto& Row:FactionAssets(TEXT("/Game/Strategies"),StaticClass()))
        if (const auto* Asset=Cast<URTSStrategyDefinition>(Row.GetAsset()))
            if (rts::missionName(TCHAR_TO_UTF8(*Asset->StrategyId))) Ids.AddUnique(Asset->StrategyId);
    Ids.Sort([](const FString& A,const FString& B){return A.Compare(B,ESearchCase::IgnoreCase)<0;});
    return Ids;
}

namespace
{
FString ReviewStrategy(const FString& Id,const URTSStrategyDefinition* Draft,TArray<FString>& Summary,rts::BalanceReport* Report=nullptr)
{
    Summary.Reset();
    FactionLibrary Library;
    FString Error=LoadNativeLibrary(Library);
    if (!Error.IsEmpty()) return Error;
    FString West,East;
    rts::TeamRules Teams;
    rts::SightRules Sight;
    std::vector<rts::TerritorySpec> Zones;
    rts::NavigationRules Lanes;
    rts::FormationRules Pattern;
    rts::AIProfile AI;
    rts::GameModeRules Mode;
    Error=Library.Strategy(Id,West,East,&Teams,&Sight,nullptr,&Zones,&Lanes,&Pattern,&AI,&Mode,Draft);
    if (!Error.IsEmpty()) return Error;
    const auto* A=Library.Catalog.find(TCHAR_TO_UTF8(*West));
    const auto* B=Library.Catalog.find(TCHAR_TO_UTF8(*East));
    rts::Model Game;
    if (!A || !B || !Game.configure(20,rts::referenceTypes(),{},rts::referenceObstacles(),160,2,rts::headquarters) ||
        !rts::configureNativeEconomy(Game.economy()) || !A->assign(Game,1) || !B->assign(Game,2))
        return TEXT("Invalid native loadout");
    if ((Lanes.enabled() && !Game.bindNavigation(Lanes)) || (Pattern.enabled() && !Game.bindFormation(Pattern)) ||
        !rts::validDeployment(Game,-1,A->starters) || !rts::validDeployment(Game,1,B->starters))
        return TEXT("Invalid lanes, formation or blocked starting position");
    if ((!Teams.west.empty() && !Game.bindTeams(Teams,1,2)) || (Sight.mobile && !Game.bindSight(Sight,1,2)) ||
        (!Zones.empty() && !Game.bindTerritories(Zones,1,2)) || (Mode.enabled() && !Game.bindGameMode(Mode)))
        return TEXT("Check the team, sight, territory and mode settings");
    if (AI.enabled() && !Game.bindAI(AI,2)) return TEXT("Check East AI permissions, navigation and waypoints");
    if (!rts::deployBases(Game,1,2,A->starters,B->starters)) return TEXT("Base deployment failed");
    Game.setPaused(true);
    if (!Game.step() || !Game.outcome().started ||
        Game.state().size()!=10+A->starters.size()+B->starters.size()) return TEXT("Incomplete starting roster");
    if (AI.strategic())
    {
        const auto Worker=std::find_if(Game.state().begin(),Game.state().end(),[](const auto& Pair){
            return Pair.second.owner==2 && Pair.second.key==3;
        });
        if (Worker==Game.state().end()) return TEXT("Missing East worker");
        for (int Key:{4,11})
        {
            const auto Result=Game.preview(2,Worker->first,Key,Key==4 ? AI.factory : AI.outpost);
            if (Result!=rts::Result::Started && Result!=rts::Result::Unaffordable)
                return TEXT("Blocked East AI building site");
        }
    }
    if (Report)
    {
        if (!AI.strategic()) return TEXT("Balance requires a strategic East AI");
        *Report=rts::measureOpening(Game,2,AI.research.size());
    }
    const FString Goal=Mode.kind==rts::VictoryMode::Hill ?
        FString::Printf(TEXT("Hold %s for %d ticks or destroy HQ"),UTF8_TO_TCHAR(Mode.hill.c_str()),Mode.holdTicks) :
        Mode.kind==rts::VictoryMode::Elimination ? TEXT("Eliminate every unit and building") : TEXT("Destroy the enemy headquarters");
    Summary.Add(Goal);
    auto Seat=[](const TCHAR* Name,const FString& Faction,const rts::Faction& Side){
        TArray<FString> Units;
        std::map<int,int32> Counts;
        for (int Key:Side.starters) ++Counts[Key];
        for (const auto& Pair:Counts)
        {
            const TCHAR* Unit=Pair.first==3 ? TEXT("worker") : Pair.first==5 ? TEXT("soldier") : TEXT("vehicle");
            Units.Add(FString::Printf(TEXT("%d %s%s"),Pair.second,Unit,Pair.second==1 ? TEXT("") : TEXT("s")));
        }
        return FString::Printf(TEXT("%s    %s    %d M / %d E    %s"),Name,*Faction,
            Side.resources.at(1),Side.resources.at(2),*FString::Join(Units,TEXT(", ")));
    };
    Summary.Add(Seat(TEXT("West"),West,*A));
    Summary.Add(Seat(TEXT("East"),East,*B));
    Summary.Add(AI.enabled() ? FString(TEXT("East AI    "))+UTF8_TO_TCHAR(AI.id.c_str()) :
        FString(TEXT("East    Passive in practice / human when hosted")));
    Summary.Add(FString::Printf(TEXT("%s    %d %s    %s"),Sight.mobile ? TEXT("Fog on") : TEXT("Fog off"),
        static_cast<int32>(Zones.size()),Zones.size()==1 ? TEXT("territory") : TEXT("territories"),Pattern.enabled() ? UTF8_TO_TCHAR(rts::shapeName(Pattern.shape)) :
        Lanes.enabled() ? TEXT("Layered routes") : TEXT("Free movement")));
    Summary.Add(Mode.enabled() ? FString(TEXT("Mode    "))+UTF8_TO_TCHAR(Mode.id.c_str()) : FString(TEXT("Mode    Headquarters")));
    return {};
}
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommand RTSBalanceCommand(TEXT("RTSBalance"),
    TEXT("RTSBalance <StrategyId> - simulate up to 1400 ticks against idle West in isolation"),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        if (Args.Num()!=1 || !rts::missionName(TCHAR_TO_UTF8(*Args[0])))
        {
            UE_LOG(LogTemp,Display,TEXT("Usage: RTSBalance <StrategyId>"));
            return;
        }
        TArray<FString> Summary;
        rts::BalanceReport Report;
        const FString Error=ReviewStrategy(Args[0],nullptr,Summary,&Report);
        if (!Error.IsEmpty())
        {
            UE_LOG(LogTemp,Display,TEXT("Balance unavailable: %s"),*Error);
            return;
        }
        const TCHAR* Result=!Report.ended ? TEXT("Timeout") : Report.winner==2 ? TEXT("East") :
            Report.winner==1 ? TEXT("West") : TEXT("Draw");
        UE_LOG(LogTemp,Display,TEXT("Balance %s result=%s tick=%llu research=%llu capture=%llu assault=%llu training=%llu rejected=%llu hold=%d peak=%d"),
            *Args[0],Result,Report.ticks,Report.research,Report.capture,Report.assault,Report.trained,
            Report.rejected,Report.hold,Report.peak);
    }));
#endif

FString URTSStrategyDefinition::ValidateStrategy(TArray<FString>& Summary) const
{
    return ReviewStrategy(StrategyId,this,Summary);
}

void ARTSCommander::RTSStrategyValidate(const FString& Id)
{
    TArray<FString> Summary;
    const FString Error=ReviewStrategy(Id,nullptr,Summary);
    if (!Error.IsEmpty()) return SpatialMessage(Error);
    SpatialMessage(TEXT("Strategy validation passed: ")+Id);
    for (const auto& Line:Summary) SpatialMessage(Line);
}

void ARTSCommander::PreviewStrategy()
{
    StrategyPreview.Reset();
    StrategyError=StrategyIds.IsValidIndex(StrategyMenu.index) ?
        ReviewStrategy(StrategyIds[StrategyMenu.index],nullptr,StrategyPreview) : FString(TEXT("No strategies installed"));
}

bool ARTSMatch::ConfigureFactions(const FString& Options,FString& Error)
{
    const TCHAR* Cursor=FCommandLine::Get();
    FString Token;
    TMap<FString,FString> Args;
    while (FParse::Token(Cursor,Token,false))
    {
        for (const FString& Key:{FString(TEXT("-RTSStrategy")),FString(TEXT("-RTSWestFaction")),FString(TEXT("-RTSEastFaction"))})
        {
            if (!Token.Equals(Key,ESearchCase::IgnoreCase) && !Token.StartsWith(Key+TEXT("="))) continue;
            const FString Value=Token.Mid(Key.Len()+1);
            if (Args.Contains(Key) || !rts::missionName(TCHAR_TO_UTF8(*Value)))
            {
                Error=TEXT("Expected a single valid ID for ")+Key;
                return false;
            }
            Args.Add(Key,Value);
        }
    }
    TArray<FString> Parts;
    Options.ParseIntoArray(Parts,TEXT("?"),true);
    for (const auto& Part:Parts)
    {
        if (!Part.StartsWith(TEXT("RTSStrategy=")) && !Part.Equals(TEXT("RTSStrategy"),ESearchCase::IgnoreCase)) continue;
        const FString Value=Part.Mid(12);
        if (!Args.IsEmpty() || !rts::missionName(TCHAR_TO_UTF8(*Value)))
        {
            Error=TEXT("Expected one strategy without seat overrides");
            return false;
        }
        Args.Add(TEXT("-RTSStrategy"),Value);
    }
    if (bLobby)
    {
        if (!Args.IsEmpty()) { Error=TEXT("Configure factions in the lobby"); return false; }
        FactionLibrary OptionsLibrary;
        Error=OptionsLibrary.Load(Simulation);
        if (!Error.IsEmpty()) return false;
        for (const auto& Pair:OptionsLibrary.Catalog.entries)
        {
            const auto& Data=Pair.second;
            LobbyFactions.Add(FactionSeat{Data,OptionsLibrary.Colors.FindChecked(UTF8_TO_TCHAR(Data.id.c_str()))});
        }
        if (LobbyFactions.IsEmpty()) { Error=TEXT("Lobby requires faction assets"); return false; }
        Lobby.seats[1].faction=LobbyFactions.Num()>1 ? 1 : 0;
        return true;
    }
    if (Args.IsEmpty()) return true;
    if (!bReference || (Args.Contains(TEXT("-RTSStrategy")) && Args.Num()!=1))
    {
        Error=TEXT("Use a strategy or seat IDs with RTSPractice or RTSReference");
        return false;
    }
    FactionLibrary Library;
    Error=Library.Load(Simulation);
    if (!Error.IsEmpty()) return false;
    FString West=TEXT("Reference"),East=West;
    if (const FString* Id=Args.Find(TEXT("-RTSStrategy")))
    {
        rts::NavigationRules Lanes;
        rts::FormationRules Pattern;
        Error=Library.Strategy(*Id,West,East,&TeamRules,&SightRules,&IntelRules,&TerritoryRules,&Lanes,&Pattern,&EastAI,&VictoryRules);
        if (!Error.IsEmpty()) return false;
        if (!Simulation.systems().ai) EastAI={};
        UE_LOG(LogTemp,Display,TEXT("Strategy configured %s practice=%d"),**Id,bPractice ? 1 : 0);
        if (Lanes.enabled())
        {
            const auto* A=Library.Catalog.find(TCHAR_TO_UTF8(*West));
            const auto* B=Library.Catalog.find(TCHAR_TO_UTF8(*East));
            if (!A || !B || !Simulation.bindNavigation(Lanes) ||
                (Pattern.enabled() && !Simulation.bindFormation(Pattern)) ||
                !rts::validDeployment(Simulation,-1,A->starters) || !rts::validDeployment(Simulation,1,B->starters))
            {
                Error=TEXT("Invalid formation, navigation or obstructed deployment in ")+*Id;
                return false;
            }
        }
    }
    else
    {
        if (const auto* Value=Args.Find(TEXT("-RTSWestFaction"))) West=*Value;
        if (const auto* Value=Args.Find(TEXT("-RTSEastFaction"))) East=*Value;
    }
    if (EastAI.strategic() && (!Simulation.clearFor(4,EastAI.factory) ||
        !Simulation.clearFor(11,EastAI.outpost) || !Simulation.clearFor(5,EastAI.rally)))
    {
        Error=TEXT("Obstructed strategic AI site or assembly point");
        return false;
    }
    for (const auto& Point:EastAI.posts)
        if (!Simulation.bounds().contains(Point) || !Simulation.definition(5) || !Simulation.definition(5)->spatial.allows(Point) ||
            !Simulation.clearFor(5,Point))
        {
            Error=TEXT("AI post outside the soldier navigation area");
            return false;
        }
    TArray<FactionSeat> Seats;
    for (const FString& Name:{West,East})
    {
        const auto* Data=Library.Catalog.find(TCHAR_TO_UTF8(*Name));
        if (!Data) { Error=TEXT("Unknown faction ")+Name; return false; }
        Seats.Add(FactionSeat{*Data,Library.Colors.FindChecked(UTF8_TO_TCHAR(Data->id.c_str()))});
    }
    FactionSeats=MoveTemp(Seats);
    return true;
}

bool ARTSMatch::OpenReferenceSeat(int32 Index,int32 Player,ARTSCommander* PC)
{
    if (FactionSeats.IsEmpty()) return Simulation.economy().open(Player);
    const auto& Seat=FactionSeats[Index];
    if (!Seat.Data.assign(Simulation,Player))
    {
        UE_LOG(LogTemp,Error,TEXT("Faction assignment failed player=%d"),Player);
        return false;
    }
    const FString Side=Index==0 ? TEXT("West") : TEXT("East");
    const FString Id=UTF8_TO_TCHAR(Seat.Data.id.c_str());
    UE_LOG(LogTemp,Display,TEXT("Faction assigned seat=%s id=%s player=%d starters=%s | %s"),
        *Side,*Id,Player,*Keys(Seat.Data.starters),*BalanceFor(Player));
    if (PC) PC->ClientFaction(Side,Id,Seat.Accent);
    return true;
}

void ARTSCommander::ClientFaction_Implementation(const FString& Seat,const FString& Id,FLinearColor Accent)
{
    LocalSeat=Seat;
    LocalFaction=Id;
    FactionAccent=Accent;
    RTSFactionStatus();
#if WITH_DEV_AUTOMATION_TESTS
    if (GetNetMode()==NM_Client && FParse::Param(FCommandLine::Get(),TEXT("RTSUpgradeSmoke")))
    {
        RTSEnableUpgrade(TEXT("SteelKit"));
        RTSResearch(TEXT("Tempering"));
    }
    if (GetNetMode()==NM_Client && FParse::Param(FCommandLine::Get(),TEXT("RTSResearchSmoke")))
    {
        RTSTechTree();
        RTSResearch(TEXT("Armaments"));
        RTSResearch(TEXT("Metallurgy"));
    }
#endif
}
void ARTSCommander::RTSTechTree() { ServerResearch(0,FString()); }
void ARTSCommander::RTSResearch(const FString& Id) { ServerResearch(1,Id); }
void ARTSCommander::RTSCancelResearch() { ServerResearch(2,FString()); }
void ARTSCommander::ClientTechTree_Implementation(const FString& Line) { SpatialMessage(Line); }

void ARTSCommander::RTSEnableUpgrade(const FString& Id) { ServerResearch(3,Id); }
void ARTSCommander::RTSDisableUpgrade(const FString& Id) { ServerResearch(4,Id); }
void ARTSCommander::RTSAttributes(int32 UnitKey) { ServerAttributes(UnitKey); }
void ARTSCommander::ServerAttributes_Implementation(int32 UnitKey)
{
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS) return;
    const auto* Data=Match->Simulation.effectiveDefinition(PS->GetPlayerId(),UnitKey);
    if (!Data || Data->spatial.stationary) return ClientTechTree(TEXT("Unknown mobile unit type"));
    const auto& A=Data->attributes;
    ClientTechTree(FString::Printf(TEXT("Attributes K%d MaxHealth=%d Damage=%d Speed=%.0f GatherRate=%d BuildRate=%d"),
        UnitKey,A.maxHealth,A.damage,Data->speed,A.gatherRate,A.buildRate));
}

void ARTSCommander::ServerResearch_Implementation(uint8 Mode,const FString& Id)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS || Mode>4 || Id.Len()>64) return;
    auto& Model=Match->Simulation;
    const int32 OwnerId=PS->GetPlayerId();
    const auto* State=Model.research(OwnerId);
    if (!State || State->tree.empty()) return ClientTechTree(TEXT("No technology tree assigned"));
    if (Mode==3 || Mode==4)
    {
        if (!Model.requestUpgrade(OwnerId,TCHAR_TO_UTF8(*Id),Mode==3))
            ClientTechTree(TEXT("Upgrade request rejected"));
        return;
    }
    if (Mode)
    {
        if (!Model.requestResearch(OwnerId,TCHAR_TO_UTF8(*Id),Mode==2))
            ClientTechTree(TEXT("Research request rejected"));
        return;
    }
    for (const auto& Pair:State->tree)
    {
        const auto& Tech=Pair.second;
        TArray<FString> Deps;
        for (const auto& Dep:Tech.prerequisites) Deps.Add(UTF8_TO_TCHAR(Dep.c_str()));
        const bool Active=State->active==Pair.first;
        const bool Done=State->completed.count(Pair.first)!=0;
        if (const auto Study=Model.ruleBook().studies.find(Pair.first); Study!=Model.ruleBook().studies.end())
        {
            const auto& Spec=Study->second;
            ClientTechTree(FString::Printf(TEXT("Tech %s %s %d/%d resource=%d cost=%d rule=%s"),
                UTF8_TO_TCHAR(Tech.id.c_str()),Done?TEXT("Complete"):Active?TEXT("Active"):
                Model.studyAllowed(OwnerId,Pair.first)?TEXT("Available"):TEXT("Locked"),
                Done?Tech.ticks:Active?State->progress:0,Tech.ticks,Spec.resource,Spec.cost,UTF8_TO_TCHAR(Spec.rule.c_str())));
            continue;
        }
        const auto Cost=[&](int Key){return Tech.costs.count(Key)?Tech.costs.at(Key):0;};
        ClientTechTree(FString::Printf(TEXT("Tech %s %s %d/%d Metal=%d Energy=%d requires=[%s] unlocks=[%s]"),
            UTF8_TO_TCHAR(Tech.id.c_str()),Done?TEXT("Complete"):Active?TEXT("Active"):
            State->eligible(Tech)?TEXT("Available"):TEXT("Locked"),
            Done?Tech.ticks:Active?State->progress:0,Tech.ticks,Cost(1),Cost(2),
            *FString::Join(Deps,TEXT(",")),*Keys(Tech.unlocks)));
        for (const auto& Upgrade:Tech.upgrades)
            ClientTechTree(FString::Printf(TEXT("Upgrade %s K%d %s via %s"),UTF8_TO_TCHAR(Upgrade.id.c_str()),
                Upgrade.unit,!Done?TEXT("Locked"):Model.upgradeActive(OwnerId,Upgrade.id)?TEXT("Active"):TEXT("Disabled"),
                UTF8_TO_TCHAR(Tech.id.c_str())));
    }
}

void ARTSCommander::RTSFactionStatus()
{
    SpatialMessage(LocalFaction.IsEmpty()?FString(TEXT("No faction assigned")):
        TEXT("Faction seat=")+LocalSeat+TEXT(" id=")+LocalFaction);
}
void ARTSCommander::RTSFactions()
{
    FactionLibrary Library;
    const auto Error=LoadNativeLibrary(Library);
    if (!Error.IsEmpty()) return SpatialMessage(Error);
    for (const auto& Pair:Library.Catalog.entries)
        SpatialMessage(FString(TEXT("Faction available: "))+UTF8_TO_TCHAR(Pair.second.id.c_str()));
}
void ARTSCommander::RTSFactionInfo(const FString& Id) { SpatialMessage(InspectFaction(Id,TEXT("Info"))); }
void ARTSCommander::RTSFactionValidate(const FString& Id) { SpatialMessage(InspectFaction(Id,TEXT("Validate"))); }
void ARTSCommander::RTSFactionUnits(const FString& Id) { SpatialMessage(InspectFaction(Id,TEXT("Units"))); }
void ARTSCommander::RTSFactionBuildings(const FString& Id) { SpatialMessage(InspectFaction(Id,TEXT("Buildings"))); }

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
namespace
{
template<class T,class Setup>
bool SaveFactionAsset(const FString& Path,Setup Configure)
{
    if (FPackageName::DoesPackageExist(Path)) return true;
    auto* Package=CreatePackage(*Path);
    auto* Asset=NewObject<T>(Package,*FPackageName::GetShortName(Path),RF_Public|RF_Standalone);
    Configure(*Asset);
    FAssetRegistryModule::AssetCreated(Asset);
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Asset,*File,Save);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSStrategyIntegrationTest,"RTS.Foundation.StrategyIntegration",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSStrategyIntegrationTest::RunTest(const FString&)
{
    TArray<FString> Lines;
    rts::BalanceReport Report;
    for (bool Hill:{false,true})
    {
        const FString Name=Hill ? TEXT("SummitRush") : TEXT("SummitSiege");
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateIntegrationStrategies")))
            TestTrue(TEXT("Save integrated strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.WestFaction=A.EastFaction=TEXT("Academy");
                A.EastAIProfile=TEXT("Marshal");
                A.Visibility.bEnabled=true;
                A.GameModeId=Hill ? TEXT("KingOfTheHill") : TEXT("Stronghold");
                auto& Ridge=A.Territories.AddDefaulted_GetRef();
                Ridge.TerritoryId=TEXT("Ridge");
                Ridge.Lower=FVector(-900,-600,-100);
                Ridge.Upper=FVector(900,600,100);
            }));
        if (!TestEqual(*Name,ReviewStrategy(Name,nullptr,Lines,&Report),FString())) return false;
        TestTrue(TEXT("Equal Academy opening"),Lines[1].Contains(TEXT("Academy")) &&
            Lines[1].Mid(4)==Lines[2].Mid(4));
        TestTrue(TEXT("Paid assault and complete match"),Report.ended && Report.winner==2 &&
            Report.capture==97 && Report.research==101 && Report.assault==301 &&
            Report.trained==2 && !Report.rejected && Report.peak==20 &&
            Report.hold==(Hill ? 100 : 0) && Report.ticks==(Hill ? 341u : 704u));
    }
    TestFalse(TEXT("Reject passive match"),ReviewStrategy(TEXT("ArmsRace"),nullptr,Lines,&Report).IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSStrategyBrowserTest,"RTS.Foundation.StrategyBrowser",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSStrategyBrowserTest::RunTest(const FString&)
{
    for (bool Hill:{false,true})
    {
        const FString Id=Hill ? TEXT("CrownCrossing") : TEXT("BastionWatch");
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateStrategyExamples")))
            TestTrue(TEXT("Save strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Id,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Id;
                A.WestFaction=TEXT("Alchemists");
                A.EastFaction=Hill ? TEXT("Infernal") : TEXT("Alchemists");
                A.Visibility.bEnabled=true;
                A.GameModeId=Hill ? TEXT("KingOfTheHill") : TEXT("Stronghold");
                if (Hill) A.Territories.AddDefaulted_GetRef().TerritoryId=TEXT("Ridge");
                else A.EastAIProfile=TEXT("Sentinel");
            }));
        TArray<FString> Lines;
        if (!TestEqual(TEXT("Playable strategy"),ReviewStrategy(Id,nullptr,Lines),FString()) ||
            !TestTrue(TEXT("Preview"),Lines.Num()==6 && Lines[1].Contains(TEXT("2 workers, 1 soldier")) &&
                Lines[3].Contains(Hill ? TEXT("human") : TEXT("Sentinel")))) return false;
    }
    const auto Ids=URTSStrategyDefinition::StrategyIds();
    TestTrue(TEXT("Example discovery"),Ids.Contains(TEXT("BastionWatch")) && Ids.Contains(TEXT("CrownCrossing")));
    TArray<FString> Lines;
    TestFalse(TEXT("Reject missing definition"),ReviewStrategy(TEXT("UnknownStrategy614"),nullptr,Lines).IsEmpty());
    for (const auto& Id:Ids)
        TestEqual(*Id,ReviewStrategy(Id,nullptr,Lines),FString());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSGameModesTest,"RTS.Foundation.GameModes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSGameModesTest::RunTest(const FString&)
{
    for (const auto Kind:{ERTSVictoryMode::Headquarters,ERTSVictoryMode::Elimination,ERTSVictoryMode::Hill})
    {
        const bool Hill=Kind==ERTSVictoryMode::Hill;
        const bool All=Kind==ERTSVictoryMode::Elimination;
        const FString Name=Hill ? TEXT("RidgeCrown") : All ? TEXT("LastForce") : TEXT("FortressDuel");
        const FString Id=Hill ? TEXT("KingOfTheHill") : All ? TEXT("Elimination") : TEXT("Stronghold");
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateGameModeExamples")))
        {
            TestTrue(TEXT("Save victory rules"),SaveFactionAsset<URTSGameModeDefinition>(
                FString(TEXT("/Game/GameModes/"))+Id,[&](URTSGameModeDefinition& A)
            {
                A.ModeId=Id;
                A.Victory=Kind;
                if (Hill) { A.HillTerritory=TEXT("Ridge"); A.HoldTicks=100; }
            }));
            TestTrue(TEXT("Save game mode strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.GameModeId=Id;
                A.WestFaction=A.EastFaction=TEXT("Alchemists");
                A.Visibility.bEnabled=true;
                A.Territories.AddDefaulted_GetRef().TerritoryId=TEXT("Ridge");
            }));
        }
        FactionLibrary Library;
        if (!LoadNativeLibrary(Library).IsEmpty()) return false;
        const auto* Side=Library.Catalog.find("Alchemists");
        FString West,East;
        rts::SightRules Sight;
        rts::GameModeRules Mode;
        std::vector<rts::TerritorySpec> Zones;
        rts::Model Model;
        if (!Side || !Library.Strategy(Name,West,East,nullptr,&Sight,nullptr,&Zones,nullptr,nullptr,nullptr,&Mode).IsEmpty() ||
            Mode.id!=TCHAR_TO_UTF8(*Id) || West!=TEXT("Alchemists") || East!=West ||
            !Model.configure(20,rts::referenceTypes(),{},rts::referenceObstacles(),160,2,rts::headquarters) ||
            !rts::configureNativeEconomy(Model.economy()) || !Side->assign(Model,7) || !Side->assign(Model,2) ||
            !Model.bindSight(Sight,7,2) || !Model.bindTerritories(Zones,7,2) || !Model.bindGameMode(Mode) ||
            !rts::deployBases(Model,7,2,Side->starters,Side->starters)) return false;
        Model.setPaused(true);
        Model.step();
        if (Hill)
        {
            Model.submit({rts::Action::Teleport,7,0,4,{}});
            for (int I=0;I<138;++I) Model.step();
            FRTSNetSnapshot Late;
            Late.ProjectFor(Model,99,{}, {},true);
            if (!Late.Header() || Late.Header()->HoldProgress!=99 || Late.Header()->ModeName!=Id ||
                Late.Items.Num()!=1 || Model.outcome().ended) return false;
        }
        else
        {
            Model.damage(9,150);
            if (All)
            {
                Model.step();
                if (Model.outcome().ended) return false;
                for (int I=10;I<=13;++I) Model.damage(I,1000);
            }
        }
        Model.step();
        FRTSNetSnapshot Final;
        Final.ProjectFor(Model,2,{}, {},true);
        TestTrue(TEXT("Mode and defeat replicated"),Model.outcome().winner==7 && !Model.step() &&
            Final.OutcomeText(2).StartsWith(TEXT("Defeat")) && Final.OutcomeText(2).Contains(Id));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSStrategicAITest,"RTS.Foundation.StrategicAI",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSStrategicAITest::RunTest(const FString&)
{
    for (bool Pair:{false,true})
    {
        const FString Name=Pair ? TEXT("TwinSpear") : TEXT("FirstStrike");
        const FString ProfileId=Pair ? TEXT("Marshal") : TEXT("Raider");
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateStrategicAIExamples")))
        {
            TestTrue(TEXT("Save strategic profile"),SaveFactionAsset<URTSAIProfileDefinition>(
                FString(TEXT("/Game/AI/"))+ProfileId,[&](URTSAIProfileDefinition& A)
            {
                A.ProfileId=ProfileId;
                A.AttackWaveSize=Pair ? 2 : 1;
                A.OrdersPerDecision=3;
                A.EngagementCm=1400;
                A.FactorySite=FVector(-700,1300,0);
                A.OutpostSite=FVector(-850,250,0);
                A.AssemblyPoint=FVector(0,550,0);
                A.Posts={FVector(400,-2050,0)};
                A.ResearchOrder={TEXT("Metallurgy"),TEXT("Armaments")};
            }));
            TestTrue(TEXT("Save strategic match"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.EastAIProfile=ProfileId;
                A.WestFaction=A.EastFaction=TEXT("Academy");
                A.Visibility.bEnabled=true;
            }));
        }
        FactionLibrary Library;
        if (!LoadNativeLibrary(Library).IsEmpty()) return false;
        const auto* Side=Library.Catalog.find("Academy");
        FString West,East;
        rts::SightRules Sight;
        rts::AIProfile Profile;
        rts::Model Model;
        if (!Side || !Library.Strategy(Name,West,East,nullptr,&Sight,nullptr,nullptr,nullptr,nullptr,&Profile).IsEmpty() ||
            East!=TEXT("Academy") || West!=East || Profile.id!=TCHAR_TO_UTF8(*ProfileId) ||
            Profile.wave!=(Pair ? 2 : 1) ||
            !Model.configure(20,rts::referenceTypes(),{},rts::referenceObstacles(),160,2,rts::headquarters) ||
            !rts::configureNativeEconomy(Model.economy()) || !Side->assign(Model,7) || !Side->assign(Model,2) ||
            !Model.bindSight(Sight,7,2) || !Model.bindAI(Profile,2) ||
            !rts::deployBases(Model,7,2,Side->starters,Side->starters)) return false;
        Model.setPaused(true);
        for (int I=0;I<1400 && !Model.outcome().ended;++I) Model.step();
        const auto& Stats=Model.computerStats();
        TestTrue(TEXT("Paid opening and successful attack"),Stats.studies==2 && Stats.builds==2 &&
            Stats.gathers>=2 && Stats.training==(Pair ? 2u : 1u) && Stats.attacks && !Stats.rejected &&
            Model.outcome().winner==2 && !Model.step());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSAIFrameworkTest,"RTS.Foundation.AIFramework",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSAIFrameworkTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateAIFrameworkExamples")))
    {
        for (bool Patrol:{false,true})
        {
            const FString Name=Patrol ? TEXT("RiverPatrol") : TEXT("GuardPost");
            const FString ProfileId=Patrol ? TEXT("Outrider") : TEXT("Sentinel");
            TestTrue(TEXT("Save AI profile"),SaveFactionAsset<URTSAIProfileDefinition>(
                FString(TEXT("/Game/AI/"))+ProfileId,[&](URTSAIProfileDefinition& A)
            {
                A.ProfileId=ProfileId;
                if (Patrol) A.Posts={FVector(-600,650,0),FVector(600,650,0)};
                else A.Posts={FVector(0,900,0)};
            }));
            TestTrue(TEXT("Save AI strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.EastAIProfile=ProfileId;
                A.WestFaction=A.EastFaction=TEXT("Alchemists");
                A.Visibility.bEnabled=true;
            }));
        }
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("AI catalog"),LoadNativeLibrary(Library),FString())) return false;
    const auto* Side=Library.Catalog.find("Alchemists");
    for (bool Patrol:{false,true})
    {
        FString West,East;
        rts::SightRules Sight;
        rts::AIProfile Profile;
        if (!Side || !Library.Strategy(Patrol ? TEXT("RiverPatrol") : TEXT("GuardPost"),
            West,East,nullptr,&Sight,nullptr,nullptr,nullptr,nullptr,&Profile).IsEmpty() ||
            Profile.posts.size()!=(Patrol ? 2u : 1u)) return false;
        rts::Model Model;
        if (!Model.configure(20,rts::referenceTypes(),{},{},160,2,rts::headquarters) ||
            !rts::configureNativeEconomy(Model.economy()) || !Side->assign(Model,7) || !Side->assign(Model,2) ||
            !Model.bindSight(Sight,7,2) || !Model.bindAI(Profile,2) ||
            !rts::deployBases(Model,7,2,Side->starters,Side->starters)) return false;
        Model.setPaused(true);
        for (int I=0;I<130;++I) Model.step();
        const auto& Stats=Model.computerStats();
        TestTrue(TEXT("Timed orders and no blind attacks"),Stats.decisions==13 && Stats.attacks==0 &&
            !Stats.rejected && (Patrol ? Stats.moves>=2 : Stats.moves==1));
        FRTSNetSnapshot Late;
        Late.ProjectFor(Model,99,{}, {},true);
        TestTrue(TEXT("Observer has public identity only"),Late.Items.Num()==1 &&
            Late.Header()->Sight.IsEmpty() && Late.Header()->ComputerName==UTF8_TO_TCHAR(Profile.id.c_str()));
        if (!Patrol)
        {
            Model.submit({rts::Action::Teleport,7,0,4,{{0,450,0},{}}});
            Model.step();
            TestTrue(TEXT("Queued before attack"),Stats.attacks==0 && Model.queued()==1);
            Model.step();
            TestTrue(TEXT("Normal weapon and health rules"),Stats.attacks==1 && Model.state().at(4).health==135);
            Model.submit({rts::Action::Teleport,7,0,4,{{0,-2050,0},{}}});
            Model.step();
            TestTrue(TEXT("Loss of contact ends attack"),!Model.state().at(12).attackTarget);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSFormationsTest,"RTS.Foundation.Formations",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSFormationsTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateFormationsExamples")))
    {
        for (bool Wedge:{false,true})
        {
            const FString Name=Wedge ? TEXT("WedgePass") : TEXT("LinePass");
            TestTrue(TEXT("Save formation strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.WestFaction=A.EastFaction=TEXT("Reference");
                A.Formation.bEnabled=true;
                A.Formation.Pattern=Wedge ? TEXT("Wedge") : TEXT("Line");
                A.Navigation.bEnabled=true;
                auto& Left=A.Navigation.Ground.AddDefaulted_GetRef();
                Left.Lower={-3500,-120};
                Left.Upper={-220,120};
                auto& Right=A.Navigation.Ground.AddDefaulted_GetRef();
                Right.Lower={220,-120};
                Right.Upper={3500,120};
            }));
        }
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Formation catalog"),LoadNativeLibrary(Library),FString())) return false;
    const auto* Side=Library.Catalog.find("Reference");
    for (bool Wedge:{false,true})
    {
        FString West,East;
        rts::NavigationRules Nav;
        rts::FormationRules Rules;
        if (!Side || !Library.Strategy(Wedge ? TEXT("WedgePass") : TEXT("LinePass"),
            West,East,nullptr,nullptr,nullptr,nullptr,&Nav,&Rules).IsEmpty() ||
            Rules.spacing!=300 || Rules.shape!=(Wedge ? rts::Shape::Wedge : rts::Shape::Line)) return false;
        rts::Model Model;
        if (!Model.configure(20,rts::referenceTypes(),{},{},160,2,rts::headquarters) ||
            !rts::configureNativeEconomy(Model.economy()) || !Model.bindNavigation(Nav) ||
            !Model.bindFormation(Rules) || !Side->assign(Model,7) || !Side->assign(Model,2) ||
            !rts::deployBases(Model,7,2,Side->starters,Side->starters)) return false;
        Model.setPaused(true);
        Model.step();
        if (!Model.submitFormation({7,{2,3,4},{0,900,0},rts::Shape::Default,false,1})) return false;
        std::set<rts::Id> Crossed;
        for (int I=0;I<200;++I)
        {
            Model.step();
            for (int Id:{2,3,4})
            {
                const auto P=Model.state().at(Id).transform.position;
                if (std::abs(P.y)<=280 && std::abs(P.x)<60) Crossed.insert(Id);
            }
        }
        TestTrue(TEXT("All workers traverse and reform"),Crossed.size()==3 &&
            Model.state().at(2).transform.position.y==(Wedge ? 1100 : 900) &&
            Model.state().at(3).transform.position.x==-300 && Model.state().at(4).transform.position.x==300);
        FRTSNetSnapshot Late;
        Late.Seed(Model);
        TestTrue(TEXT("Late snapshot contains strategy defaults"),Late.Header()->SlotSpacing==300 &&
            Late.Header()->FormationName==(Wedge ? TEXT("Wedge") : TEXT("Line")));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSLaneTest,"RTS.Foundation.Navigation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSLaneTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateNavigationExamples")))
    {
        for (bool Storm:{false,true})
        {
            const FString Name=Storm ? TEXT("StormFront") : TEXT("SkyPass");
            TestTrue(TEXT("Save navigation strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.WestFaction=A.EastFaction=TEXT("Alchemists");
                auto& Nav=A.Navigation;
                Nav.bEnabled=true;
                (Storm ? Nav.Air : Nav.Ground).AddDefaulted();
                auto& EastBox=(Storm ? Nav.Ground : Nav.Air).AddDefaulted_GetRef();
                EastBox.Lower={650,-120};
                EastBox.Upper={1100,120};
            }));
        }
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Navigation catalog"),LoadNativeLibrary(Library),FString())) return false;
    const auto* Side=Library.Catalog.find("Alchemists");
    for (bool Storm:{false,true})
    {
        FString West,East;
        rts::NavigationRules Nav;
        if (!Side || !Library.Strategy(Storm ? TEXT("StormFront") : TEXT("SkyPass"),
            West,East,nullptr,nullptr,nullptr,nullptr,&Nav).IsEmpty() ||
            Nav.airType!=5 || Nav.ground.size()!=1 || Nav.air.size()!=1) return false;
        rts::Model Model;
        if (!Model.configure(20,rts::referenceTypes(),{},{},160,2,rts::headquarters) ||
            !rts::configureNativeEconomy(Model.economy()) || !Model.bindNavigation(Nav) ||
            !rts::validDeployment(Model,-1,Side->starters) ||
            !Side->assign(Model,7) || !Side->assign(Model,2) ||
            !rts::deployBases(Model,7,2,Side->starters,Side->starters)) return false;
        Model.setPaused(true);
        Model.step();
        if (!Model.state().count(4) || Model.state().at(4).transform.position.z!=600) return false;
        for (int Id:{2,4}) Model.submit({rts::Action::Move,7,0,rts::Id(Id),{{0,700,0},{}}});
        Model.step();
        if (!Model.route(2) || !Model.route(4)) return false;
        TestTrue(TEXT("Only blocked layer detours"),(Model.route(2)->size()>1)==!Storm &&
            (Model.route(4)->size()>1)==Storm);
        for (int I=0;I<150;++I) Model.step();
        TestTrue(TEXT("Both arrive on assigned planes"),!Model.route(2) && !Model.route(4) &&
            Model.state().at(2).transform.position.y==700 && Model.state().at(4).transform.position.y==700 &&
            Model.state().at(4).transform.position.z==600);
        FRTSNetSnapshot Late;
        Late.Seed(Model);
        TestTrue(TEXT("Late view gets both layers"),Late.Header()->Lanes.Num()==2 &&
            Late.Header()->AirType==5 && Late.Header()->FlightHeight==600);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSTerritoryTest,"RTS.Foundation.Territory",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSTerritoryTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateTerritoryExamples")))
    {
        for (bool Twin:{false,true})
        {
            const FString Name=Twin ? TEXT("TwinWells") : TEXT("RidgeControl");
            TestTrue(TEXT("Save territory strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.WestFaction=A.EastFaction=TEXT("Alchemists");
                A.Visibility.bEnabled=!Twin;
                auto& Ridge=A.Territories.AddDefaulted_GetRef();
                Ridge.TerritoryId=TEXT("Ridge");
                if (Twin)
                {
                    auto& Well=A.Territories.AddDefaulted_GetRef();
                    Well.TerritoryId=TEXT("Spring");
                    Well.Lower={-200,1850,-100};
                    Well.Upper={200,2250,100};
                    Well.ResourceKey=2;
                    Well.Amount=10;
                }
            }));
        }
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Territory catalog"),LoadNativeLibrary(Library),FString())) return false;
    FString West,East;
    rts::SightRules Rules;
    std::vector<rts::TerritorySpec> Zones;
    if (!Library.Strategy(TEXT("TwinWells"),West,East,nullptr,&Rules,nullptr,&Zones).IsEmpty() ||
        Zones.size()!=2 || Zones[1].resource!=2 || Rules.mobile) return false;
    if (!Library.Strategy(TEXT("RidgeControl"),West,East,nullptr,&Rules,nullptr,&Zones).IsEmpty() ||
        Zones.size()!=1 || !Rules.mobile || Zones[0].id!="Ridge") return false;
    const auto* Side=Library.Catalog.find("Alchemists");
    rts::Model Model;
    if (!Side || !Model.configure(20,rts::referenceTypes(),{},{},0,2,rts::headquarters) ||
        !rts::configureNativeEconomy(Model.economy()) || !Side->assign(Model,7) || !Side->assign(Model,2) ||
        !Model.bindTerritories(Zones,7,2) || !Model.bindSight(Rules,7,2) ||
        !rts::deployBases(Model,7,2,Side->starters,Side->starters)) return false;
    Model.setPaused(true);
    Model.step();
    Model.drain();
    FRTSNetSnapshot View,Late;
    View.ProjectFor(Model,7,{}, {},true);
    if (!View.Header() || View.Header()->Territories.Num()!=1) return false;
    TestEqual(TEXT("Neutral initially"),View.Header()->Territories[0].Holder,-1);
    Model.submit({rts::Action::Teleport,7,0,4,{{0,0,0},{}}});
    Model.step();
    View.ProjectFor(Model,7,{},Model.drain(),true);
    const auto Before=View.Digest();
    for (int I=1;I<40;++I) Model.step();
    View.ProjectFor(Model,7,{},Model.drain(),true);
    TestTrue(TEXT("Idle capture changes digest"),View.Digest()!=Before && View.Header()->Territories[0].Holder==7);
    Late.ProjectFor(Model,99,{}, {},true);
    TestTrue(TEXT("Public late join without unit data"),Late.Items.Num()==1 &&
        Late.Header()->Territories.Num()==1 && Late.Header()->Territories[0].Holder==7);
    for (int I=0;I<40;++I) Model.step();
    TestEqual(TEXT("First territory payment"),Model.economy().find(7)->available.at(1),525);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSIntelligenceTest,"RTS.Foundation.Intelligence",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSIntelligenceTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateIntelligenceExamples")))
    {
        for (bool Detailed:{false,true})
        {
            const FString Name=Detailed ? TEXT("FieldReports") : TEXT("SilentWatch");
            TestTrue(TEXT("Save intelligence strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.WestFaction=A.EastFaction=TEXT("Alchemists");
                A.Diplomacy.bEnabled=true;
                A.Diplomacy.West.TeamId=TEXT("Dawn");
                A.Diplomacy.East.TeamId=TEXT("Dusk");
                A.Visibility.bEnabled=true;
                A.Visibility.bShareAlliedSight=true;
                A.Intelligence.bReportForeignCargo=Detailed;
                A.Intelligence.bReportForeignStatuses=Detailed;
            }));
        }
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Intelligence catalog"),LoadNativeLibrary(Library),FString())) return false;
    FString West,East;
    rts::TeamRules Teams;
    rts::SightRules Rules;
    rts::Intelligence Policy;
    if (!Library.Strategy(TEXT("FieldReports"),West,East,&Teams,&Rules,&Policy).IsEmpty() ||
        !Policy.reportCargo || !Policy.reportStatuses || !Rules.share) return false;
    if (!Library.Strategy(TEXT("SilentWatch"),West,East,&Teams,&Rules,&Policy).IsEmpty() ||
        Policy.reportCargo || Policy.reportStatuses || !Rules.share) return false;
    const auto* Side=Library.Catalog.find("Alchemists");
    rts::Model Model;
    if (!Side || !Model.configure(20,rts::referenceTypes(),{},{},0,2,rts::headquarters) ||
        !rts::configureNativeEconomy(Model.economy()) || !Side->assign(Model,7) || !Side->assign(Model,2) ||
        !Model.bindTeams(Teams,7,2) || !Model.bindSight(Rules,7,2) ||
        !rts::deployBases(Model,7,2,Side->starters,Side->starters)) return false;
    Model.setPaused(true);
    Model.step();
    Model.drain();
    FRTSNetSnapshot View,Observer;
    View.ProjectFor(Model,7,Policy,{},true);
    Observer.ProjectFor(Model,99,Policy,{},true);
    TestTrue(TEXT("Observer receives public facts only"),Observer.Header()->StartedAt &&
        Observer.Header()->Sight.IsEmpty() && Observer.Items.Num()==1);
    auto Has=[&](uint64 Id){return View.Items.ContainsByPredicate([Id](const auto& Row){return Row.EntityId==Id;});};
    TestTrue(TEXT("Only own initial map and entities"),View.SightFor(7) && !View.SightFor(2) &&
        Has(4) && !Has(12) && View.Items.Num()==9);
    auto Step=[&](bool Public=false)
    {
        Model.step();
        View.ProjectFor(Model,7,Policy,Model.drain(),Public);
    };
    const auto Before=View.Digest();
    Model.damage(12,10);
    Step();
    TestTrue(TEXT("Unseen change excluded"),View.Digest()==Before && !Has(12));
    Model.submit({rts::Action::Teleport,7,0,4,{{0,850,0},{}}});
    Step();
    TestTrue(TEXT("Reveal current health"),View.Items.ContainsByPredicate([](const auto& Row)
        {return Row.EntityId==12 && Row.Health==140;}));
    Model.submit({rts::Action::Teleport,7,0,4,{{0,-2050,0},{}}});
    Step();
    TestTrue(TEXT("Remove live row but keep marker"),!Has(12) && !View.SightFor(7)->Memory.IsEmpty());
    FRTSNetSnapshot Late;
    Late.ProjectFor(Model,7,Policy,{},true);
    TestTrue(TEXT("Late join excludes lost target"),Late.Items.Num()==9 && !Late.SightFor(7)->Memory.IsEmpty());
    Model.requestTreaty(7,2);
    Model.requestTreaty(2,2);
    Step(true);
    TestTrue(TEXT("Allied vision"),Has(12) && !View.SightFor(2));
    Model.requestTreaty(2,0);
    Step(true);
    TestFalse(TEXT("Withdraw shared sight"),Has(12));
    for (int I=0;I<40;++I) Step();
    TestTrue(TEXT("Idle expiry"),View.SightFor(7)->Memory.IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSVisibilityTest,"RTS.Foundation.Visibility",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSVisibilityTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateVisibilityExamples")))
    {
        for (bool Shared:{false,true})
        {
            const FString Name=Shared ? TEXT("ScoutWatch") : TEXT("HighPass");
            TestTrue(TEXT("Save sight strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.WestFaction=A.EastFaction=TEXT("Alchemists");
                A.Diplomacy.bEnabled=true;
                A.Diplomacy.West.TeamId=TEXT("Dawn");
                A.Diplomacy.East.TeamId=TEXT("Dusk");
                auto& V=A.Visibility;
                V.bEnabled=true;
                V.bShareAlliedSight=Shared;
                if (!Shared)
                {
                    V.MobileRangeCm=3000;
                    V.MemoryTicks=0;
                    auto& Wall=V.Walls.AddDefaulted_GetRef();
                    Wall.Lower=FVector2D(-900,-100);
                    Wall.Upper=FVector2D(900,100);
                    Wall.TopCm=350;
                }
            }));
        }
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Visibility catalog"),LoadNativeLibrary(Library),FString())) return false;
    FString West,East;
    rts::TeamRules Teams;
    rts::SightRules Rules;
    if (!Library.Strategy(TEXT("HighPass"),West,East,&Teams,&Rules).IsEmpty() ||
        Rules.walls.size()!=1 || Rules.memory || Rules.share) return false;
    TestFalse(TEXT("Low crossing blocked"),Rules.reaches({0,-900,0},{0,900,0},Rules.mobile));
    TestTrue(TEXT("High crossing clear"),Rules.reaches({0,-900,300},{0,900,300},Rules.mobile));
    if (!Library.Strategy(TEXT("ScoutWatch"),West,East,&Teams,&Rules).IsEmpty() ||
        !Rules.share || Rules.memory!=40 || !Rules.walls.empty()) return false;
    const auto* Side=Library.Catalog.find("Alchemists");
    rts::Model Model;
    if (!Side || !Model.configure(20,rts::referenceTypes(),{},{},0,2,rts::headquarters) ||
        !rts::configureNativeEconomy(Model.economy()) || !Side->assign(Model,7) || !Side->assign(Model,2) ||
        !Model.bindTeams(Teams,7,2) || !Model.bindSight(Rules,7,2) ||
        !rts::deployBases(Model,7,2,Side->starters,Side->starters)) return false;
    Model.setPaused(true);
    Model.step();
    FRTSNetSnapshot View;
    View.Seed(Model);
    if (!View.SightFor(7) || !View.SightFor(2)) return false;
    TestTrue(TEXT("Independent initial sight"),View.SightFor(7)->Has(4) && !View.SightFor(7)->Has(12) &&
        View.SightFor(2)->Has(12) && !View.SightFor(2)->Has(4) && !View.SightFor(3));
    const auto Before=View.Digest();
    Model.submit({rts::Action::Teleport,7,0,4,{{0,850,0},{}}});
    Model.step();
    View.PublishSight(Model);
    TestTrue(TEXT("Reveal idle target"),View.SightFor(7)->Has(12) && View.Digest()!=Before);
    Model.submit({rts::Action::Teleport,7,0,4,{{0,-2050,0},{}}});
    Model.step();
    FRTSNetSnapshot Late;
    Late.Seed(Model);
    TestTrue(TEXT("Remembered contact"),!Late.SightFor(7)->Has(12) &&
        Late.SightFor(7)->Memory.ContainsByPredicate([](const auto& Item){return Item.Id==12 && Item.Seen==2;}));
    for (int I=0;I<40;++I) Model.step();
    Late.PublishSight(Model);
    TestTrue(TEXT("Expiry without entity movement"),Late.SightFor(7)->Memory.IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSDiplomacyTest,"RTS.Foundation.Diplomacy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSDiplomacyTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateDiplomacyExamples")))
    {
        for (bool Shared:{false,true})
        {
            const FString Name=Shared ? TEXT("TreatyTrials") : TEXT("BorderTruce");
            TestTrue(TEXT("Save diplomacy strategy"),SaveFactionAsset<URTSStrategyDefinition>(
                FString(TEXT("/Game/Strategies/"))+Name,[&](URTSStrategyDefinition& A)
            {
                A.StrategyId=Name;
                A.WestFaction=A.EastFaction=TEXT("Alchemists");
                auto& D=A.Diplomacy;
                D.bEnabled=true;
                D.West.TeamId=Shared ? TEXT("Dawn") : TEXT("River");
                D.East.TeamId=Shared ? TEXT("Dusk") : TEXT("Hill");
                D.Initial=Shared ? ERTSRelation::Hostile : ERTSRelation::Neutral;
                D.bSharedVictory=Shared;
            }));
        }
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Diplomacy catalog"),LoadNativeLibrary(Library),FString())) return false;
    FString West,East;
    rts::TeamRules Rules;
    if (!Library.Strategy(TEXT("BorderTruce"),West,East,&Rules).IsEmpty() ||
        Rules.initial!=1 || Rules.sharedVictory || Rules.west!="River" || Rules.east!="Hill") return false;
    if (!Library.Strategy(TEXT("TreatyTrials"),West,East,&Rules).IsEmpty() ||
        West!=TEXT("Alchemists") || East!=West || !Rules.sharedVictory || Rules.initial!=0) return false;
    const auto* Side=Library.Catalog.find("Alchemists");
    rts::Model Model;
    if (!Side || !Model.configure(20,rts::referenceTypes(),{},{},0,2,rts::headquarters) ||
        !rts::configureNativeEconomy(Model.economy()) || !Side->assign(Model,7) || !Side->assign(Model,2) ||
        !Model.bindTeams(Rules,7,2) || !rts::deployBases(Model,7,2,Side->starters,Side->starters)) return false;
    Model.setPaused(true);
    Model.step();
    FRTSNetSnapshot View;
    View.Seed(Model);
    const auto Before=View.Digest();
    TestTrue(TEXT("West proposes"),Model.requestTreaty(7,3));
    Model.step();
    View.PublishOutcome(Model);
    TestTrue(TEXT("Pending offer replicates"),Before!=View.Digest() &&
        View.Header()->DiplomacyText.Contains(TEXT("Hostile West=Dawn(P7):3 East=Dusk(P2):0")));
    TestTrue(TEXT("East accepts"),Model.requestTreaty(2,3));
    Model.step();
    FRTSNetSnapshot Late;
    Late.Seed(Model);
    TestTrue(TEXT("Both players win"),Late.OutcomeText(2).StartsWith(TEXT("Victory")) &&
        Late.OutcomeText(7).StartsWith(TEXT("Victory")) && Late.OutcomeText(5).StartsWith(TEXT("Observer")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSStatusEffectsTest,"RTS.Foundation.StatusEffects",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSStatusEffectsTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateStatusExamples")))
    {
        TestTrue(TEXT("Save Venom"),SaveFactionAsset<URTSStatusEffectDefinition>(TEXT("/Game/StatusEffects/Venom"),
            [](URTSStatusEffectDefinition& A)
            {
                A.StatusId=TEXT("Venom");
                A.bHarmful=true;
                A.DurationTicks=80;
                A.MaxStacks=2;
                A.PulseInterval=20;
                A.HealthPerPulse=-5;
            }));
        TestTrue(TEXT("Save Chill"),SaveFactionAsset<URTSStatusEffectDefinition>(TEXT("/Game/StatusEffects/Chill"),
            [](URTSStatusEffectDefinition& A)
            {
                A.StatusId=TEXT("Chill");
                A.bHarmful=true;
                A.DurationTicks=40;
                A.SpeedPercent=-50;
            }));
        TestTrue(TEXT("Save Sanctuary"),SaveFactionAsset<URTSStatusEffectDefinition>(TEXT("/Game/StatusEffects/Sanctuary"),
            [](URTSStatusEffectDefinition& A)
            {
                A.StatusId=TEXT("Sanctuary");
                A.DurationTicks=60;
                A.ProtectionPercent=50;
                A.PulseInterval=20;
                A.HealthPerPulse=10;
            }));
        auto SaveAbility=[this](FString Name,FString Status,int32 Unit)
        {
            TestTrue(TEXT("Save ability"),SaveFactionAsset<URTSAbilityDefinition>(TEXT("/Game/Abilities/")+Name,
                [&](URTSAbilityDefinition& A)
                {
                    A.AbilityId=Name;
                    A.UnitKey=Unit;
                    A.Effect=Status.IsEmpty()?ERTSAbilityEffect::Cleanse:ERTSAbilityEffect::ApplyStatus;
                    A.StatusId=Status;
                    A.Amount=0;
                    A.RangeCm=Unit==5?4200:1200;
                    A.CastTicks=1;
                    A.CooldownTicks=5;
                    A.Energy=10;
                }));
        };
        SaveAbility(TEXT("VenomDart"),TEXT("Venom"),5);
        SaveAbility(TEXT("FrostBolt"),TEXT("Chill"),5);
        SaveAbility(TEXT("Safeguard"),TEXT("Sanctuary"),3);
        SaveAbility(TEXT("Purify"),FString(),3);
        TestTrue(TEXT("Save Alchemists"),SaveFactionAsset<URTSFactionDefinition>(TEXT("/Game/Factions/Alchemists"),
            [](URTSFactionDefinition& A)
            {
                A.FactionId=TEXT("Alchemists");
                A.DisplayName=FText::FromString(A.FactionId);
                A.Description=FText::FromString(TEXT("Soldiers poison and slow. Workers protect and cleanse."));
                A.Loadout.StartingUnits={3,3,5};
                A.Abilities={TEXT("VenomDart"),TEXT("FrostBolt"),TEXT("Safeguard"),TEXT("Purify")};
                A.Technologies={TEXT("Tempering"),TEXT("Drill")};
            }));
        TestTrue(TEXT("Save StatusTrials"),SaveFactionAsset<URTSStrategyDefinition>(TEXT("/Game/Strategies/StatusTrials"),
            [](URTSStrategyDefinition& A)
            {
                A.StrategyId=TEXT("StatusTrials");
                A.WestFaction=TEXT("Alchemists");
                A.EastFaction=TEXT("Alchemists");
            }));
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Status catalog"),LoadNativeLibrary(Library),FString())) return false;
    FString West,East;
    if (!Library.Strategy(TEXT("StatusTrials"),West,East).IsEmpty() || West!=TEXT("Alchemists") || East!=West) return false;
    const auto* Side=Library.Catalog.find("Alchemists");
    rts::Model Model;
    if (!Side || !Model.configure(20,rts::referenceTypes()) || !rts::configureNativeEconomy(Model.economy()) ||
        !Side->assign(Model,1) || !Side->assign(Model,2) ||
        !rts::deployBases(Model,1,2,Side->starters,Side->starters)) return false;
    Model.setPaused(true);
    Model.step();
    Model.requestAbility(1,4,"VenomDart",12);
    Model.step();
    FRTSNetSnapshot View;
    View.Seed(Model);
    if (!TestEqual(TEXT("Initial status snapshot"),View.Items[12].Statuses.Num(),1)) return false;
    const auto Before=View.Digest();
    View.Items[12].Statuses[0].Stacks++;
    TestTrue(TEXT("Digest includes stacks"),Before!=View.Digest());
    for (int I=0;I<80;++I) Model.step();
    TestEqual(TEXT("Three poison pulses"),Model.state().at(12).health,135);
    View.Apply(Model.time(),12,&Model.state().at(12));
    TestTrue(TEXT("Removal delta"),View.Items[12].Statuses.IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSAbilitiesTest,"RTS.Foundation.Abilities",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSAbilitiesTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateAbilityExamples")))
    {
        TestTrue(TEXT("Save ArcShot"),SaveFactionAsset<URTSAbilityDefinition>(TEXT("/Game/Abilities/ArcShot"),
            [](URTSAbilityDefinition& A)
            {
                A.AbilityId=TEXT("ArcShot");
                A.Amount=90;
                A.RangeCm=4200;
                A.CastTicks=20;
                A.Energy=40;
            }));
        TestTrue(TEXT("Save Mend"),SaveFactionAsset<URTSAbilityDefinition>(TEXT("/Game/Abilities/Mend"),
            [](URTSAbilityDefinition& A)
            {
                A.AbilityId=TEXT("Mend");
                A.UnitKey=3;
                A.Effect=ERTSAbilityEffect::FriendlyHeal;
                A.Amount=30;
                A.RangeCm=1200;
                A.CastTicks=10;
                A.Energy=20;
                A.CooldownTicks=40;
            }));
        TestTrue(TEXT("Save SecondWind"),SaveFactionAsset<URTSAbilityDefinition>(TEXT("/Game/Abilities/SecondWind"),
            [](URTSAbilityDefinition& A)
            {
                A.AbilityId=TEXT("SecondWind");
                A.Effect=ERTSAbilityEffect::PassiveHeal;
                A.Amount=15;
                A.ThresholdPercent=50;
                A.CooldownTicks=100;
            }));
        TestTrue(TEXT("Save Wardens"),SaveFactionAsset<URTSFactionDefinition>(TEXT("/Game/Factions/Wardens"),
            [](URTSFactionDefinition& A)
            {
                A.FactionId=TEXT("Wardens");
                A.DisplayName=FText::FromString(A.FactionId);
                A.Description=FText::FromString(TEXT("Soldiers fire ArcShot and recover with SecondWind. Workers cast Mend."));
                A.Loadout.StartingUnits={3,3,5};
                A.Abilities={TEXT("ArcShot"),TEXT("Mend"),TEXT("SecondWind")};
            }));
        TestTrue(TEXT("Save AbilityTrials"),SaveFactionAsset<URTSStrategyDefinition>(TEXT("/Game/Strategies/AbilityTrials"),
            [](URTSStrategyDefinition& A)
            {
                A.StrategyId=TEXT("AbilityTrials");
                A.WestFaction=TEXT("Wardens");
                A.EastFaction=TEXT("Wardens");
            }));
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Ability catalog"),LoadNativeLibrary(Library),FString())) return false;
    FString West,East;
    if (!Library.Strategy(TEXT("AbilityTrials"),West,East).IsEmpty() || West!=TEXT("Wardens") || East!=West) return false;
    const auto* Side=Library.Catalog.find("Wardens");
    rts::Model Model;
    if (!Side || !Model.configure(20,rts::referenceTypes()) || !rts::configureNativeEconomy(Model.economy()) ||
        !Side->assign(Model,1) || !Side->assign(Model,2) ||
        !rts::deployBases(Model,1,2,Side->starters,Side->starters)) return false;
    Model.setPaused(true);
    Model.step();
    TestTrue(TEXT("Cast"),Model.requestAbility(1,4,"ArcShot",12));
    for (int I=0;I<20;++I) Model.step();
    TestEqual(TEXT("Damage and passive"),Model.state().at(12).health,75);
    TestEqual(TEXT("Energy"),Model.economy().find(1)->available.at(2),210);
    TestTrue(TEXT("Cooldown"),Model.cooldown(4,"ArcShot")==60);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSUpgradesTest,"RTS.Foundation.Upgrades",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSUpgradesTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateUpgradeExamples")))
    {
        using S=ERTSUpgradeStat;
        TestTrue(TEXT("Save SteelKit"),SaveFactionAsset<URTSUpgradeDefinition>(TEXT("/Game/Upgrades/SteelKit"),
            [](URTSUpgradeDefinition& A)
            {
                A.UpgradeId=TEXT("SteelKit");
                A.Modifiers={{S::MaxHealth,30,0},{S::Damage,5,0}};
            }));
        TestTrue(TEXT("Save FieldTraining"),SaveFactionAsset<URTSUpgradeDefinition>(TEXT("/Game/Upgrades/FieldTraining"),
            [](URTSUpgradeDefinition& A)
            {
                A.UpgradeId=TEXT("FieldTraining");
                A.Modifiers={{S::MaxHealth,0,20},{S::Damage,0,25},{S::Speed,0,10}};
            }));
        TestTrue(TEXT("Save Tempering"),SaveFactionAsset<URTSTechnologyDefinition>(TEXT("/Game/Technologies/Tempering"),
            [](URTSTechnologyDefinition& A)
            {
                A.TechnologyId=TEXT("Tempering");
                A.Metal=50;
                A.Energy=25;
                A.Upgrades={TEXT("SteelKit")};
            }));
        TestTrue(TEXT("Save Drill"),SaveFactionAsset<URTSTechnologyDefinition>(TEXT("/Game/Technologies/Drill"),
            [](URTSTechnologyDefinition& A)
            {
                A.TechnologyId=TEXT("Drill");
                A.Metal=100;
                A.Energy=50;
                A.Prerequisites={TEXT("Tempering")};
                A.Upgrades={TEXT("FieldTraining")};
            }));
        TestTrue(TEXT("Save Vanguard"),SaveFactionAsset<URTSFactionDefinition>(TEXT("/Game/Factions/Vanguard"),
            [](URTSFactionDefinition& A)
            {
                A.FactionId=TEXT("Vanguard");
                A.DisplayName=FText::FromString(A.FactionId);
                A.Description=FText::FromString(TEXT("Improve soldiers through Tempering and Drill."));
                A.Loadout.Metal=1100;
                A.Loadout.Energy=400;
                A.Loadout.StartingUnits={3,3,5};
                A.Technologies={TEXT("Tempering"),TEXT("Drill")};
            }));
        TestTrue(TEXT("Save FieldTrials"),SaveFactionAsset<URTSStrategyDefinition>(TEXT("/Game/Strategies/FieldTrials"),
            [](URTSStrategyDefinition& A)
            {
                A.StrategyId=TEXT("FieldTrials");
                A.WestFaction=TEXT("Vanguard");
                A.EastFaction=TEXT("Vanguard");
            }));
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Upgrade catalog"),LoadNativeLibrary(Library),FString())) return false;
    FString West,East;
    if (!Library.Strategy(TEXT("FieldTrials"),West,East).IsEmpty() || West!=TEXT("Vanguard") || West!=East) return false;
    const auto* Side=Library.Catalog.find("Vanguard");
    rts::Model Model;
    if (!Side || !Model.configure(20,rts::referenceTypes()) || !rts::configureNativeEconomy(Model.economy()) ||
        !Side->assign(Model,1)) return false;
    Model.setPaused(true);
    for (const auto* Id:{"Tempering","Drill"})
    {
        TestTrue(TEXT("Research upgrade"),Model.requestResearch(1,Id));
        for (int I=0;I<40;++I) Model.step();
    }
    TestEqual(TEXT("Stacked health"),Model.effectiveDefinition(1,5)->attributes.maxHealth,216);
    TestEqual(TEXT("Stacked damage"),Model.effectiveDefinition(1,5)->attributes.damage,25);
    TestTrue(TEXT("Disable"),Model.requestUpgrade(1,"SteelKit",false) && Model.step());
    TestEqual(TEXT("Remaining damage"),Model.effectiveDefinition(1,5)->attributes.damage,18);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSResearchTest,"RTS.Foundation.Research",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSResearchTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateResearchExamples")))
    {
        TestTrue(TEXT("Save Metallurgy"),SaveFactionAsset<URTSTechnologyDefinition>(TEXT("/Game/Technologies/Metallurgy"),
            [](URTSTechnologyDefinition& A)
            {
                A.TechnologyId=TEXT("Metallurgy");
                A.Metal=50;
                A.Energy=25;
                A.ResearchTicks=40;
            }));
        TestTrue(TEXT("Save Armaments"),SaveFactionAsset<URTSTechnologyDefinition>(TEXT("/Game/Technologies/Armaments"),
            [](URTSTechnologyDefinition& A)
            {
                A.TechnologyId=TEXT("Armaments");
                A.Prerequisites={TEXT("Metallurgy")};
                A.Metal=100;
                A.Energy=50;
                A.ResearchTicks=60;
                A.UnlockUnits={5};
            }));
        TestTrue(TEXT("Save Academy"),SaveFactionAsset<URTSFactionDefinition>(TEXT("/Game/Factions/Academy"),
            [](URTSFactionDefinition& A)
            {
                A.FactionId=TEXT("Academy");
                A.DisplayName=FText::FromString(A.FactionId);
                A.Description=FText::FromString(TEXT("Research Metallurgy and Armaments to train soldiers."));
                A.Loadout.Metal=1100;
                A.Loadout.Energy=400;
                A.Technologies={TEXT("Metallurgy"),TEXT("Armaments")};
            }));
        TestTrue(TEXT("Save ArmsRace"),SaveFactionAsset<URTSStrategyDefinition>(TEXT("/Game/Strategies/ArmsRace"),
            [](URTSStrategyDefinition& A)
            {
                A.StrategyId=TEXT("ArmsRace");
                A.WestFaction=TEXT("Academy");
                A.EastFaction=TEXT("Academy");
            }));
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Technology assets"),LoadNativeLibrary(Library),FString())) return false;
    FString West,East;
    TestEqual(TEXT("Research strategy"),Library.Strategy(TEXT("ArmsRace"),West,East),FString());
    const auto* Academy=Library.Catalog.find("Academy");
    if (!Academy || West!=TEXT("Academy") || East!=West) return false;
    rts::Model Model;
    if (!Model.configure(20,rts::referenceTypes()) || !rts::configureNativeEconomy(Model.economy()) ||
        !Academy->assign(Model,1)) return false;
    Model.setPaused(true);
    TestTrue(TEXT("Soldier initially locked"),Model.research(1)->locked(5));
    for (const auto* Name:{"Metallurgy","Armaments"})
    {
        TestTrue(TEXT("Request research"),Model.requestResearch(1,Name));
        for (int I=0;I<Academy->tree.at(rts::missionKey(Name)).ticks;++I) Model.step();
    }
    TestFalse(TEXT("Soldier unlocked"),Model.research(1)->locked(5));
    TestEqual(TEXT("Metal spent"),Model.economy().find(1)->available.at(1),950);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSFactionTest,"RTS.Foundation.Factions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSFactionTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateFactionExamples")))
    {
        for (const FString& Id:{FString(TEXT("Reference")),FString(TEXT("Fey")),FString(TEXT("Infernal"))})
            TestTrue(TEXT("Save faction"),SaveFactionAsset<URTSFactionDefinition>(TEXT("/Game/Factions/")+Id,
                [&](URTSFactionDefinition& A)
                {
                    A.FactionId=Id;
                    A.DisplayName=FText::FromString(Id);
                    A.Description=FText::FromString(TEXT("Three workers and the standard headquarters economy."));
                    if (Id==TEXT("Fey"))
                    {
                        A.Accent=FLinearColor(.38f,1.f,.65f);
                        A.Loadout.Metal=650;
                        A.Loadout.Energy=350;
                        A.Loadout.StartingUnits={3,3,1};
                        A.Buildings={4,8,12};
                        A.Construction={4};
                        A.Description=FText::FromString(TEXT("Two workers and a mobile scout. No outposts."));
                    }
                    if (Id==TEXT("Infernal"))
                    {
                        A.Accent=FLinearColor(1.f,.44f,.2f);
                        A.Loadout.Metal=700;
                        A.Loadout.Energy=250;
                        A.Loadout.StartingUnits={3,3,5};
                        A.Units={3,5};
                        A.Description=FText::FromString(TEXT("Two workers and a soldier. Can build outposts."));
                    }
                }));
        TestTrue(TEXT("Save strategy"),SaveFactionAsset<URTSStrategyDefinition>(TEXT("/Game/Strategies/BorderClash"),
            [](URTSStrategyDefinition& A)
            {
                A.StrategyId=TEXT("BorderClash");
                A.WestFaction=TEXT("Fey");
                A.EastFaction=TEXT("Infernal");
            }));
    }
    FactionLibrary Library;
    if (!TestEqual(TEXT("Faction assets"),LoadNativeLibrary(Library),FString())) return false;
    FString West,East;
    TestEqual(TEXT("Matchup"),Library.Strategy(TEXT("BorderClash"),West,East),FString());
    TestEqual(TEXT("West"),West,FString(TEXT("Fey")));
    TestEqual(TEXT("East"),East,FString(TEXT("Infernal")));
    TestTrue(TEXT("Default seat"),Library.Catalog.find("reference")!=nullptr);
    TestFalse(TEXT("Reject missing strategy"),Library.Strategy(TEXT("MissingStrategy"),West,East).IsEmpty());
    TestTrue(TEXT("Fey build rights"),InspectFaction(TEXT("fEy"),TEXT("Buildings")).EndsWith(TEXT("construction=4")));
    TestTrue(TEXT("Infernal loadout"),InspectFaction(TEXT("Infernal"),TEXT("Info")).Contains(TEXT("starters=3,3,5")));
    return true;
}
#endif
