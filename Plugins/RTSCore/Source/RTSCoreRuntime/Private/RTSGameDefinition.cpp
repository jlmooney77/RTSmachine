#include "RTSGameDefinition.h"
#include "RTSMultiplayerDefinition.h"
#include "RTSFrontEndDefinition.h"
#include "RTSEntityCatalog.h"
#include "RTSWorldDefinition.h"
#include "RTSCampaignDefinition.h"
#include "RTSFactionDefinition.h"
#include "RTSMissionDefinition.h"
#include "RTSMatch.h"
#include "Engine/World.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#endif

namespace RTSGameCatalog
{
bool ValidId(const FString& Id)
{
    return rts::missionName(TCHAR_TO_UTF8(*Id));
}

template<class T>
TArray<FAssetData> Assets(const TCHAR* Path)
{
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
#if WITH_EDITOR
    Registry.ScanPathsSynchronous({FString(Path)});
#endif
    TArray<FAssetData> Rows;
    Registry.GetAssetsByPath(FName(Path),Rows,true);
    Rows.RemoveAll([](const FAssetData& Row){return Row.AssetClassPath!=T::StaticClass()->GetClassPathName();});
    Rows.Sort([](const FAssetData& A,const FAssetData& B){return A.PackageName.LexicalLess(B.PackageName);});
    return Rows;
}

template<class T>
FString Find(const TCHAR* Path,FString T::*Key,const FString& Id,const T*& Found)
{
    Found=nullptr;
    for (const auto& Row:Assets<T>(Path))
    {
        const auto* Asset=Cast<T>(Row.GetAsset());
        if (!Asset) return TEXT("Cannot read ")+Row.PackageName.ToString();
        if (!(Asset->*Key).Equals(Id,ESearchCase::IgnoreCase)) continue;
        if (Found) return TEXT("Duplicate ID ")+Id;
        Found=Asset;
    }
    return Found ? FString() : TEXT("Unknown ID ")+Id;
}

FString CheckTarget(const FRTSGameEntry& Entry)
{
    if (Entry.Target==ERTSGameTarget::Catalog)
    {
        const URTSEntityCatalog* Catalog=nullptr;
        const FString Error=URTSEntityCatalog::Resolve(Entry.TargetId,Catalog);
        if (!Error.IsEmpty()) return Error;
        if (Catalog->MatchPlayers>1 && Entry.Access!=ERTSGameAccess::Host)
            return TEXT("Multiplayer catalogs require Host access");
        const FString CatalogError=Catalog->ValidateCatalog();
        if (!CatalogError.IsEmpty() || Entry.MapId.IsEmpty()) return CatalogError;
        const URTSMapDefinition* Layout=nullptr;
        const FString MapError=URTSMapDefinition::Resolve(Entry.MapId,Layout);
        return MapError.IsEmpty() ? Layout->ValidateMap(Catalog) : MapError;
    }
    if (!Entry.MapId.IsEmpty()) return TEXT("Map layouts require a catalog entry");
    int32 Humans=0;
    if (Entry.Target==ERTSGameTarget::Strategy)
    {
        const URTSStrategyDefinition* Strategy=nullptr;
        const FString Error=Find(TEXT("/Game/Strategies"),&URTSStrategyDefinition::StrategyId,Entry.TargetId,Strategy);
        if (!Error.IsEmpty()) return Error;
        TArray<FString> Summary;
        return Strategy->ValidateStrategy(Summary);
    }
    if (Entry.Target==ERTSGameTarget::Campaign)
    {
        const URTSCampaignDefinition* Campaign=nullptr;
        FString Error=Find(TEXT("/Game/Campaigns"),&URTSCampaignDefinition::CampaignId,Entry.TargetId,Campaign);
        if (!Error.IsEmpty()) return Error;
        rts::CampaignRuntime Run;
        Error=Campaign->BuildRuntime(Run);
        if (!Error.IsEmpty()) return Error;
        Humans=static_cast<int32>(Run.definition().seats.size());
    }
    else
    {
        const URTSMissionDefinition* Mission=nullptr;
        const FString Error=Find(TEXT("/Game/Missions"),&URTSMissionDefinition::MissionId,Entry.TargetId,Mission);
        if (!Error.IsEmpty()) return Error;
        if (Mission->Level.ToSoftObjectPath().GetLongPackageName()!=TEXT("/Engine/Maps/Entry"))
            return TEXT("Game missions require the Entry map");
        for (const auto& Slot:Mission->PlayerSlots) if (!Slot.bPassive) ++Humans;
    }
    if (Humans>1 && Entry.Access!=ERTSGameAccess::Host) return TEXT("Multiple human slots require Host access");
    return {};
}

FString Select(const URTSGameDefinition& Game,const FString& Requested,bool Host,FString& Options,const URTSMapDefinition** SelectedMap=nullptr)
{
    const FString& Id=Requested.IsEmpty() ? Game.DefaultEntry : Requested;
    for (const auto& Entry:Game.Entries)
    {
        if (!Entry.EntryId.Equals(Id,ESearchCase::IgnoreCase)) continue;
        if (Host && Entry.Access==ERTSGameAccess::Standalone) return TEXT("Standalone entry cannot be hosted");
        if (!Host && Entry.Access==ERTSGameAccess::Host) return TEXT("Entry requires a host");
        if (SelectedMap && !Entry.MapId.IsEmpty())
        {
            const FString Problem=URTSMapDefinition::Resolve(Entry.MapId,*SelectedMap);
            if (!Problem.IsEmpty()) return Problem;
        }
        if (Entry.Target==ERTSGameTarget::Strategy) Options+=Host ? TEXT("?RTSReference") : TEXT("?RTSPractice");
        Options+=TEXT("?RTS")+Entry.Kind()+TEXT("=")+Entry.TargetId;
        return {};
    }
    return TEXT("Unknown game entry ")+Id;
}
}

FString FRTSGameEntry::Kind() const
{
    switch (Target)
    {
        case ERTSGameTarget::Mission: return TEXT("Mission");
        case ERTSGameTarget::Campaign: return TEXT("Campaign");
        case ERTSGameTarget::Catalog: return TEXT("Catalog");
        case ERTSGameTarget::Strategy: return TEXT("Strategy");
        default: return {};
    }
}

FString URTSMapDefinition::Resolve(const FString& Id,const URTSMapDefinition*& Found)
{
    return RTSGameCatalog::Find(TEXT("/Game/MapDefinitions"),&URTSMapDefinition::MapId,Id,Found);
}

FString URTSEntityCatalog::Resolve(const FString& Id,const URTSEntityCatalog*& Found)
{
    return RTSGameCatalog::Find(TEXT("/Game/EntityCatalogs"),&URTSEntityCatalog::CatalogId,Id,Found);
}

FString URTSThemeDefinition::ResolveLibrary(const URTSAssetLibrary*& Library) const
{
    FString Error=RTSGameCatalog::Find(TEXT("/Game/AssetLibraries"),&URTSAssetLibrary::LibraryId,LibraryId,Library);
    if (Error.IsEmpty()) Error=ValidateTheme(Library);
    return Error;
}

FString URTSThemeDefinition::Resolve(const FString& Id,const URTSThemeDefinition*& Theme,const URTSAssetLibrary*& Library)
{
    Library=nullptr;
    const FString Error=RTSGameCatalog::Find(TEXT("/Game/Themes"),&URTSThemeDefinition::ThemeId,Id,Theme);
    return Error.IsEmpty() ? Theme->ResolveLibrary(Library) : Error;
}

void URTSPresentationSubsystem::ApplyGame(const FString& GameId)
{
    if (GetWorld()->GetNetMode()==NM_DedicatedServer) return;
    const URTSGameDefinition* Game=nullptr;
    if (!GameId.IsEmpty() && RTSGameCatalog::ValidId(GameId) &&
        RTSGameCatalog::Find(TEXT("/Game/Games"),&URTSGameDefinition::GameId,GameId,Game).IsEmpty())
    {
        UE_LOG(LogTemp,Display,TEXT("RTS presentation game=%s overrides=%d"),*Game->GameId,Game->Presentation.Overrides.Num());
        const URTSThemeDefinition* Theme=nullptr;
        const URTSAssetLibrary* Library=nullptr;
        if (!Game->ThemeId.IsEmpty())
        {
            const FString Problem=URTSThemeDefinition::Resolve(Game->ThemeId,Theme,Library);
            if (!Problem.IsEmpty())
            {
                UE_LOG(LogTemp,Warning,TEXT("RTS theme fallback: %s"),*Problem);
                Theme=nullptr;
                Library=nullptr;
            }
        }
        ApplyProfile(Game->Presentation,Theme,Library);
        return;
    }
    ApplyProfile({});
}

FString URTSGameDefinition::ValidateGame() const
{
    if (SchemaVersion!=1 || !RTSGameCatalog::ValidId(GameId) || DisplayName.IsEmptyOrWhitespace())
        return TEXT("Expected schema 1, a valid game ID and a title");
    if (!ThemeId.IsEmpty())
    {
        const URTSThemeDefinition* Theme=nullptr;
        const URTSAssetLibrary* Library=nullptr;
        const FString Error=URTSThemeDefinition::Resolve(ThemeId,Theme,Library);
        if (!Error.IsEmpty()) return TEXT("Theme ")+ThemeId+TEXT(": ")+Error;
    }
    for (const auto& Row:Presentation.Overrides)
    {
        const FString Package=Row.Mesh.ToSoftObjectPath().GetLongPackageName();
        if (Package.StartsWith(TEXT("/Game/Themes/")) &&
            (ThemeId.IsEmpty() || !Package.StartsWith(TEXT("/Game/Themes/")+ThemeId+TEXT("/"))))
            return TEXT("Foreign theme mesh in game override");
    }
    const FString ProfileError=Presentation.Validate();
    if (!ProfileError.IsEmpty()) return ProfileError;
    if (Entries.IsEmpty() || Entries.Num()>64) return TEXT("Expected 1 to 64 game entries");
    TSet<FString> Seen;
    for (const auto& Entry:Entries)
    {
        const FString Key=Entry.EntryId.ToLower();
        if (!RTSGameCatalog::ValidId(Entry.EntryId) || Seen.Contains(Key))
            return TEXT("Invalid or duplicate entry ")+Entry.EntryId;
        Seen.Add(Key);
        if (Entry.Kind().IsEmpty() || Entry.Access>ERTSGameAccess::Either || !RTSGameCatalog::ValidId(Entry.TargetId))
            return TEXT("Invalid target or access for ")+Entry.EntryId;
    }
    if (!Seen.Contains(DefaultEntry.ToLower())) return TEXT("Missing default entry ")+DefaultEntry;
    for (const auto& Entry:Entries)
    {
        const FString Problem=RTSGameCatalog::CheckTarget(Entry);
        if (!Problem.IsEmpty()) return Entry.EntryId+TEXT(" / ")+Entry.Kind()+TEXT(" / ")+Entry.TargetId+TEXT(": ")+Problem;
    }
    return {};
}

FString URTSGameDefinition::ResolveLaunch(const FString& Options,const TCHAR* Arguments,bool Host,FString& Effective,const URTSMapDefinition** SelectedMap)
{
    if (SelectedMap) *SelectedMap=nullptr;
    Effective=Options;
    TArray<FString> Parts;
    Options.ParseIntoArray(Parts,TEXT("?"),true);
    FString GameId,EntryId;
    int32 Games=0,EntriesRequested=0;
    const TSet<FString> Modes={TEXT("rtsmap"),TEXT("rtsworld"),TEXT("rtscatalog"),TEXT("rtsstrategy"),TEXT("rtsmission"),TEXT("rtscampaign"),TEXT("rtspractice"),
        TEXT("rtsreference"),TEXT("rtslobby"),TEXT("rtswestfaction"),TEXT("rtseastfaction"),TEXT("rtsworkers"),
        TEXT("rtsdepots"),TEXT("rtsmatchplayers"),TEXT("rtsobjective")};
    auto Key=[](const FString& Part){
        int32 I=0;
        return (Part.FindChar(TEXT('='),I) ? Part.Left(I) : Part).ToLower();
    };
    bool Conflict=false;
    for (const auto& Part:Parts)
    {
        const FString Name=Key(Part);
        if (Name==TEXT("rtsgame")) { ++Games; GameId=Part.Mid(8); }
        else if (Name==TEXT("rtsentry")) { ++EntriesRequested; EntryId=Part.Mid(9); }
        else if (Modes.Contains(Name)) Conflict=true;
    }
    if (!Games && !EntriesRequested) return {};
    FString Token;
    while (FParse::Token(Arguments,Token,false))
        if (Token.StartsWith(TEXT("-")) && Modes.Contains(Key(Token.Mid(1)))) Conflict=true;
    if (Conflict || Games!=1 || EntriesRequested>1 || !RTSGameCatalog::ValidId(GameId) ||
        (EntriesRequested && !RTSGameCatalog::ValidId(EntryId)))
        return TEXT("Specify one valid game and optional entry without other startup modes");
    const URTSGameDefinition* Game=nullptr;
    FString Error=RTSGameCatalog::Find(TEXT("/Game/Games"),&URTSGameDefinition::GameId,GameId,Game);
    if (!Error.IsEmpty()) return Error;
    Error=Game->ValidateGame();
    if (!Error.IsEmpty()) return Error;
    return RTSGameCatalog::Select(*Game,EntryId,Host,Effective,SelectedMap);
}

FString URTSFrontEndDefinition::Resolve(const FString& Id,const URTSFrontEndDefinition*& Menu)
{
    return RTSGameCatalog::Find(TEXT("/Game/FrontEnds"),&URTSFrontEndDefinition::MenuId,Id,Menu);
}

FString URTSFrontEndDefinition::Collect(TArray<FRTSMenuGame>& Games) const
{
    Games.Reset();
    if (!RTSGameCatalog::ValidId(MenuId) || Title.IsEmptyOrWhitespace() || Title.ToString().Len()>48)
        return TEXT("Expected a front end ID and a title of 1 to 48 characters");
    if (!FMath::IsFinite(Accent.GetLuminance()) || Accent.A!=1.f || Accent.GetMin()<0 || Accent.GetMax()>1 || Accent.GetLuminance()<.25f)
        return TEXT("Use an opaque light accent in the 0 to 1 range");
    TArray<FString> Ids=GameIds;
    const bool Discover=Ids.IsEmpty();
    if (Discover)
    {
        for (const auto& Row:RTSGameCatalog::Assets<URTSGameDefinition>(TEXT("/Game/Games")))
        {
            const auto* Game=Cast<URTSGameDefinition>(Row.GetAsset());
            if (!Game) return TEXT("Unreadable game ")+Row.PackageName.ToString();
            Ids.Add(Game->GameId);
        }
        Ids.Sort([](const FString& A,const FString& B){return A.Compare(B,ESearchCase::IgnoreCase)<0;});
    }
    TSet<FString> Seen;
    TArray<FRTSMenuGame> Ready;
    for (const auto& Id:Ids)
    {
        if (!RTSGameCatalog::ValidId(Id) || Seen.Contains(Id.ToLower()))
            return TEXT("Invalid or duplicate game ID ")+Id;
        Seen.Add(Id.ToLower());
        const URTSGameDefinition* Game=nullptr;
        FString Error=RTSGameCatalog::Find(TEXT("/Game/Games"),&URTSGameDefinition::GameId,Id,Game);
        if (Error.IsEmpty()) Error=Game->ValidateGame();
        if (!Error.IsEmpty()) return Id+TEXT(" / ")+Error;
        FRTSMenuGame Item;
        Item.Id=Game->GameId;
        Item.Title=Game->DisplayName.ToString();
        for (const auto& Entry:Game->Entries)
        {
            if (Entry.Access==ERTSGameAccess::Host) continue;
            if (Entry.EntryId.Equals(Game->DefaultEntry,ESearchCase::IgnoreCase)) Item.Default=Item.Entries.Num();
            Item.Entries.Add(Entry);
        }
        if (!Item.Entries.IsEmpty()) Ready.Add(MoveTemp(Item));
        else if (!Discover) return Id+TEXT(" has no standalone entries");
    }
    if (Ready.IsEmpty()) return TEXT("No standalone games installed");
    if (!DefaultGame.IsEmpty() && !Ready.ContainsByPredicate([&](const auto& Game){
        return Game.Id.Equals(DefaultGame,ESearchCase::IgnoreCase); }))
        return TEXT("Default game is unavailable: ")+DefaultGame;
    Games=MoveTemp(Ready);
    return {};
}

void ARTSCommander::RTSGames()
{
    for (const auto& Row:RTSGameCatalog::Assets<URTSGameDefinition>(TEXT("/Game/Games")))
    {
        const auto* Game=Cast<URTSGameDefinition>(Row.GetAsset());
        if (!Game) continue;
        SpatialMessage(TEXT("Game ")+Game->GameId+TEXT(" / ")+Game->DisplayName.ToString()+TEXT(" default=")+Game->DefaultEntry);
        for (const auto& Entry:Game->Entries)
            SpatialMessage(Entry.EntryId+TEXT(" / ")+Entry.Kind()+TEXT(" / ")+Entry.TargetId+TEXT(" / ")+
                StaticEnum<ERTSGameAccess>()->GetNameStringByValue(static_cast<int64>(Entry.Access))+
                (Entry.MapId.IsEmpty() ? FString() : TEXT(" map=")+Entry.MapId));
    }
}

void ARTSCommander::RTSPlayGame(const FString& GameId,const FString& EntryId)
{
    if (!CanBrowseStrategies()) return SpatialMessage(TEXT("Launch games from the standalone sandbox"));
    if (!RTSGameCatalog::ValidId(GameId) || (!EntryId.IsEmpty() && !RTSGameCatalog::ValidId(EntryId)))
        return SpatialMessage(TEXT("Invalid game or entry ID"));
    FString Options=TEXT("RTSGame=")+GameId;
    if (!EntryId.IsEmpty()) Options+=TEXT("?RTSEntry=")+EntryId;
    FString Effective;
    const URTSMapDefinition* Layout=nullptr;
    const FString Error=URTSGameDefinition::ResolveLaunch(Options,FCommandLine::Get(),false,Effective,&Layout);
    if (!Error.IsEmpty()) return SpatialMessage(Error);
    const FString Package=Layout ? Layout->Environment->Level.ToSoftObjectPath().GetLongPackageName() : TEXT("/Engine/Maps/Entry");
    UGameplayStatics::OpenLevel(this,FName(*Package),true,Options);
}

#if WITH_DEV_AUTOMATION_TESTS
#if WITH_EDITOR
namespace RTSGameCatalog
{
bool SaveExample(const FString& Id,bool Strategy)
{
    const FString Path=TEXT("/Game/Games/")+Id;
    if (FPackageName::DoesPackageExist(Path)) return true;
    auto* Package=CreatePackage(*Path);
    auto* Game=NewObject<URTSGameDefinition>(Package,*Id,RF_Public|RF_Standalone);
    Game->GameId=Id;
    Game->DisplayName=FText::FromString(Strategy ? TEXT("Iron Front") : TEXT("Northern Expedition"));
    auto Add=[&](const TCHAR* Name,ERTSGameTarget Kind,const TCHAR* Target,ERTSGameAccess Access)
    {
        auto& Entry=Game->Entries.AddDefaulted_GetRef();
        Entry.EntryId=Name;
        Entry.Target=Kind;
        Entry.TargetId=Target;
        Entry.Access=Access;
    };
    if (Strategy)
    {
        Add(TEXT("Defense"),ERTSGameTarget::Strategy,TEXT("BastionWatch"),ERTSGameAccess::Either);
        Add(TEXT("Duel"),ERTSGameTarget::Strategy,TEXT("CrownCrossing"),ERTSGameAccess::Host);
    }
    else
    {
        Add(TEXT("Story"),ERTSGameTarget::Campaign,TEXT("NorthernFront"),ERTSGameAccess::Standalone);
        Add(TEXT("Training"),ERTSGameTarget::Mission,TEXT("IndustrialExpansion"),ERTSGameAccess::Standalone);
    }
    Game->DefaultEntry=Game->Entries[0].EntryId;
    if (!Game->ValidateGame().IsEmpty()) return false;
    FAssetRegistryModule::AssetCreated(Game);
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Game,*File,Args);
}
}
#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSGameDefinitionTest,"RTS.Foundation.GameDefinitions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSGameDefinitionTest::RunTest(const FString&)
{
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateGameExamples")) &&
        (!RTSGameCatalog::SaveExample(TEXT("IronFront"),true) ||
         !RTSGameCatalog::SaveExample(TEXT("NorthernExpedition"),false)))
    {
        AddError(TEXT("Cannot save example game definitions"));
        return false;
    }
#endif
    FString Options;
    auto Resolve=[&](const TCHAR* Input,bool Host=false,const TCHAR* Arguments=TEXT(""))
    {
        return URTSGameDefinition::ResolveLaunch(Input,Arguments,Host,Options).IsEmpty();
    };
    TestTrue(TEXT("Legacy options"),Resolve(TEXT("?RTSMission=LastScout")));
    TestEqual(TEXT("Preserve legacy launch"),Options,FString(TEXT("?RTSMission=LastScout")));
    TestTrue(TEXT("Strategy default"),Resolve(TEXT("?RTSGame=ironfront")));
    TestTrue(TEXT("Practice"),Options.EndsWith(TEXT("?RTSPractice?RTSStrategy=BastionWatch")));
    TestTrue(TEXT("Host"),Resolve(TEXT("?listen?RTSGame=IronFront?RTSEntry=Duel"),true));
    TestTrue(TEXT("Multiplayer"),Options.EndsWith(TEXT("?RTSReference?RTSStrategy=CrownCrossing")));
    TestTrue(TEXT("Story"),Resolve(TEXT("?RTSGame=NorthernExpedition")));
    TestTrue(TEXT("Campaign target"),Options.EndsWith(TEXT("?RTSCampaign=NorthernFront")));
    TestTrue(TEXT("Training"),Resolve(TEXT("?RTSGame=NorthernExpedition?RTSEntry=training")));
    TestTrue(TEXT("Mission target"),Options.EndsWith(TEXT("?RTSMission=IndustrialExpansion")));
    TestFalse(TEXT("No story host"),Resolve(TEXT("?RTSGame=NorthernExpedition"),true));
    TestFalse(TEXT("No mode override"),Resolve(TEXT("?RTSGame=IronFront"),false,TEXT("-RTSPractice")));
    for (const TCHAR* Bad:{TEXT("?RTSGame=IronFront?RTSEntry=Duel"),TEXT("?RTSGame=Unknown713"),
        TEXT("?RTSGame=IronFront?RTSEntry=Story"),TEXT("?RTSGame=IronFront?RTSEntry="),
        TEXT("?RTSEntry=Story"),TEXT("?RTSGame=../IronFront"),TEXT("?RTSGame=IronFront?RTSGame=IronFront"),
        TEXT("?RTSGame=IronFront?RTSMission=LastScout"),TEXT("?RTSGame=IronFront?RTSEntry=Duel?RTSEntry=Defense")})
        TestFalse(Bad,Resolve(Bad));
    auto* Source=LoadObject<URTSGameDefinition>(nullptr,TEXT("/Game/Games/IronFront.IronFront"));
    if (!TestNotNull(TEXT("Example"),Source)) return false;
    auto* Draft=DuplicateObject<URTSGameDefinition>(Source,GetTransientPackage());
    if (!TestEqual(TEXT("Example count"),Draft->Entries.Num(),2)) return false;
    Draft->Entries[1].TargetId=TEXT("Missing713");
    TestFalse(TEXT("Broken alternate"),Draft->ValidateGame().IsEmpty());
    Draft->Entries[1].EntryId=TEXT("defense");
    TestTrue(TEXT("Duplicate entry"),Draft->ValidateGame().Contains(TEXT("duplicate")));
    Draft->Entries.SetNum(1);
    Draft->DefaultEntry=TEXT("Missing");
    TestTrue(TEXT("Missing default"),Draft->ValidateGame().Contains(TEXT("default")));
    Draft->SchemaVersion=2;
    TestTrue(TEXT("Unknown schema"),Draft->ValidateGame().Contains(TEXT("schema")));
    return !HasAnyErrors();
}
#endif

FString URTSMultiplayerDefinition::ValidateRoom() const
{
    if (!RTSGameCatalog::ValidId(RoomId) || Title.IsEmptyOrWhitespace() || Title.ToString().Len()>36)
        return TEXT("Use a valid multiplayer ID and a title of 1-36 characters");
    return {};
}

const URTSMultiplayerDefinition* URTSMultiplayerDefinition::Resolve(const FString& Id)
{
    const URTSMultiplayerDefinition* Room=nullptr;
    const auto Error=RTSGameCatalog::Find(TEXT("/Game/Multiplayer"),&URTSMultiplayerDefinition::RoomId,Id,Room);
    return Error.IsEmpty() && Room->ValidateRoom().IsEmpty()?Room:nullptr;
}

TArray<FString> URTSMultiplayerDefinition::Rooms()
{
    TArray<FString> Result;
    for (const auto& Row:RTSGameCatalog::Assets<URTSMultiplayerDefinition>(TEXT("/Game/Multiplayer")))
        if (const auto* Room=Cast<URTSMultiplayerDefinition>(Row.GetAsset()))
            if (Room->ValidateRoom().IsEmpty()) Result.Add(Room->RoomId);
    Result.Sort();
    return Result;
}
