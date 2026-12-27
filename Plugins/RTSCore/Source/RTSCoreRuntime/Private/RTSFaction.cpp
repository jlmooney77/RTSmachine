#include "RTSFaction.h"
#include "RTSFactionDefinition.h"
#include "RTSMatch.h"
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

struct FactionLibrary
{
    rts::FactionCatalog Catalog;
    TMap<FString,FLinearColor> Colors;
    TMap<FString,FString> Descriptions;
    FString Load(const rts::Model& Model)
    {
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
            const auto Problem=Data.resolve(Techs);
            if (!Problem.empty()) return Asset->FactionId+TEXT(": ")+UTF8_TO_TCHAR(Problem.c_str());
            const auto Error=Catalog.add(Model,Data);
            if (!Error.empty()) return UTF8_TO_TCHAR(Error.c_str());
            Colors.Add(Asset->FactionId,Asset->Accent);
            Descriptions.Add(Asset->FactionId,Asset->Description.ToString());
        }
        return {};
    }
    FString Strategy(const FString& Id,FString& West,FString& East) const
    {
        const URTSStrategyDefinition* Match=nullptr;
        for (const auto& Row:FactionAssets(TEXT("/Game/Strategies"),URTSStrategyDefinition::StaticClass()))
        {
            const auto* Asset=Cast<URTSStrategyDefinition>(Row.GetAsset());
            if (!Asset) return TEXT("Unreadable strategy ")+Row.PackageName.ToString();
            if (!Asset->StrategyId.Equals(Id,ESearchCase::IgnoreCase)) continue;
            if (Match) return TEXT("Duplicate strategy ID ")+Id;
            Match=Asset;
        }
        if (!Match || Match->SchemaVersion!=1 || !rts::missionName(TCHAR_TO_UTF8(*Id)))
            return TEXT("Unknown or invalid strategy ")+Id;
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

bool ARTSMatch::ConfigureFactions(FString& Error)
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
        Error=Library.Strategy(*Id,West,East);
        if (!Error.IsEmpty()) return false;
    }
    else
    {
        if (const auto* Value=Args.Find(TEXT("-RTSWestFaction"))) West=*Value;
        if (const auto* Value=Args.Find(TEXT("-RTSEastFaction"))) East=*Value;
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

void ARTSCommander::ServerResearch_Implementation(uint8 Mode,const FString& Id)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS || Mode>2 || Id.Len()>64) return;
    auto& Model=Match->Simulation;
    const int32 OwnerId=PS->GetPlayerId();
    const auto* State=Model.research(OwnerId);
    if (!State || State->tree.empty()) return ClientTechTree(TEXT("No technology tree assigned"));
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
        const auto Cost=[&](int Key){return Tech.costs.count(Key)?Tech.costs.at(Key):0;};
        ClientTechTree(FString::Printf(TEXT("Tech %s %s %d/%d Metal=%d Energy=%d requires=[%s] unlocks=[%s]"),
            UTF8_TO_TCHAR(Tech.id.c_str()),Done?TEXT("Complete"):Active?TEXT("Active"):
            State->eligible(Tech)?TEXT("Available"):TEXT("Locked"),
            Done?Tech.ticks:Active?State->progress:0,Tech.ticks,Cost(1),Cost(2),
            *FString::Join(Deps,TEXT(",")),*Keys(Tech.unlocks)));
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
