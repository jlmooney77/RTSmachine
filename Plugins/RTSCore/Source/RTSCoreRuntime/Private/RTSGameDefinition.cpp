#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "Misc/SecureHash.h"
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
    if (Entry.HasScenario())
    {
        rts::MissionDefinition Mission;
        uint64 Signature=0;
        return Entry.ComposeScenario(Mission,Signature);
    }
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

FString Select(const URTSGameDefinition& Game,const FString& Requested,bool Host,FString& Options,const URTSMapDefinition** SelectedMap,FRTSGameEntry* SelectedEntry)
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
        if (SelectedEntry) *SelectedEntry=Entry;
        if (Entry.HasScenario()) Options+=TEXT("?RTSCatalog=")+Entry.ScenarioCatalog;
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

FString FRTSGameEntry::BindScenarioAI(rts::Model& Model,rts::SightRules& Vision) const
{
    if (ScenarioAI.IsEmpty()) return {};
    const URTSAIProfileDefinition* Profile=nullptr;
    const FString Error=RTSGameCatalog::Find(TEXT("/Game/AI"),&URTSAIProfileDefinition::ProfileId,ScenarioAI,Profile);
    if (!Error.IsEmpty()) return Error;
    const int32 Radius=Model.ground().enabled() ? Model.ground().vision : VisionCm;
    const rts::SightRules Rules{Radius,Radius,0,false};
    if (Profile->SchemaVersion!=1 || !Model.bindCatalogAI(Profile->ToProfile(),Rules))
        return TEXT("Check scenario AI capabilities, vision, posts, studies and system policy for ")+ScenarioAI;
    Vision=Rules;
    return {};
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

namespace RTSManifest
{
    constexpr int32 MaxAdvertisedRoots=20;
struct FScope
{
    TSet<FString> Visiting,Done;
    TMap<FString,const URTSGameDefinition*> Games;

    TMap<FString,FString> Qualified;
    TArray<FString> Records;

    // Sort logical records, independent of package paths and discovery order.
    FString Fingerprint(const FString& Root)
    {
        Records.Add(TEXT("registry1|")+Root);
        for (auto& Row:Records) Row.ToLowerInline();
        Records.Sort();
        const FString Canonical=FString::Join(Records,TEXT("\n"));
        const FTCHARToUTF8 Data(*Canonical);
        return FMD5::HashBytes(reinterpret_cast<const uint8*>(Data.Get()),Data.Length());
    }

    FString Visit(const URTSGameManifest& Asset)
    {
        const FString Key=Asset.ManifestId.ToLower();
        if (Visiting.Contains(Key)) return TEXT("Manifest cycle at ")+Asset.ManifestId;
        if (Done.Contains(Key)) return {};
        if (Visiting.Num()+Done.Num()>=64) return TEXT("Maximum 64 manifests per launch");
        if (!RTSGameCatalog::ValidId(Asset.ManifestId) || Asset.Title.IsEmptyOrWhitespace() ||
            Asset.SchemaVersion!=1 || Asset.Revision<1) return TEXT("Invalid manifest identity, schema or revision");
        const rts::RuntimeVersion Required{Asset.SimulationVersion,Asset.ProtocolVersion,Asset.ContentVersion};
        if (const char* Part=rts::runtimeVersion.mismatch(Required))
            return FString(TEXT("Incompatible runtime "))+UTF8_TO_TCHAR(Part);
        if (Asset.GameIds.Num()>64 || Asset.Dependencies.Num()>64)
            return TEXT("Maximum 64 games or dependencies per manifest");
        const auto Policy=Asset.SystemSettings();
        if (!Policy.valid()) return TEXT("Abilities and AI require combat in ")+Asset.ManifestId;
        if (!Policy.standard()) Records.Add(FString::Printf(TEXT("systems|%s|%u"),*Key,Policy.mask()));
        if (Asset.Bindings.Num()>64) return TEXT("Maximum 64 bindings per manifest");
        Records.Add(FString::Printf(TEXT("manifest|%s|%d|%d|%d|%d|%d|%s|%s"),*Key,Asset.SchemaVersion,
            Asset.Revision,Asset.SimulationVersion,Asset.ProtocolVersion,Asset.ContentVersion,
            *Asset.DefaultGame,*Asset.DefaultEntry));
        Visiting.Add(Key);
        TSet<FString> Imports;
        for (const auto& Link:Asset.Dependencies)
        {
            const FString Id=Link.ManifestId.ToLower();
            if (!RTSGameCatalog::ValidId(Id) || Imports.Contains(Id) || Link.MinimumRevision<1)
                return TEXT("Invalid or duplicate manifest dependency ")+Link.ManifestId;
            Imports.Add(Id);
            Records.Add(FString::Printf(TEXT("import|%s|%s|%d"),*Key,*Id,Link.MinimumRevision));
            if (Visiting.Contains(Id)) return TEXT("Manifest cycle at ")+Link.ManifestId;
            const URTSGameManifest* Parent=nullptr;
            FString Error=RTSGameCatalog::Find(TEXT("/Game/Manifests"),&URTSGameManifest::ManifestId,Link.ManifestId,Parent);
            if (!Error.IsEmpty()) return TEXT("Manifest dependency ")+Error;
            if (Parent->Revision<Link.MinimumRevision)
                return FString::Printf(TEXT("%s requires revision %d of %s"),*Asset.ManifestId,Link.MinimumRevision,*Link.ManifestId);
            Error=Visit(*Parent);
            if (!Error.IsEmpty()) return Link.ManifestId+TEXT(" / ")+Error;
        }
        const URTSGameDefinition* Default=nullptr;
        for (const FString& Id:Asset.GameIds)
        {
            if (!RTSGameCatalog::ValidId(Id) || Games.Contains(Id.ToLower()))
                return TEXT("Invalid or multiply owned game ")+Id;
            if (Games.Num()>=64) return TEXT("Maximum 64 games per launch");
            const URTSGameDefinition* Game=nullptr;
            FString Error=RTSGameCatalog::Find(TEXT("/Game/Games"),&URTSGameDefinition::GameId,Id,Game);
            if (Error.IsEmpty()) Error=Game->ValidateGame();
            if (!Error.IsEmpty()) return Id+TEXT(" / ")+Error;
            Games.Add(Id.ToLower(),Game);
            Qualified.Add(Key+TEXT(".")+Id.ToLower(),Id.ToLower());
            Records.Add(FString::Printf(TEXT("game|%s|%s|%d|%s|%s"),*Key,*Id,Game->SchemaVersion,
                *Game->DefaultEntry,*Game->ThemeId));
            for (const auto& Entry:Game->Entries)
            {
                if (!Policy.ai && !Entry.ScenarioAI.IsEmpty()) return TEXT("Scenario AI disabled by manifest ")+Asset.ManifestId;
                if (Entry.HasScenario())
                {
                    rts::MissionDefinition Bound;
                    uint64 Signature=0;
                    Error=Entry.ComposeScenario(Bound,Signature);
                    if (!Error.IsEmpty()) return Error;
                    Records.Add(FString::Printf(TEXT("scenario|%s|%s|%s|%016llX"),
                        *Id,*Entry.EntryId,*Entry.ScenarioCatalog,Signature));
                }
                if (Entry.Target==ERTSGameTarget::Campaign)
                {
                    const URTSCampaignDefinition* Campaign=nullptr;
                    Error=RTSGameCatalog::Find(TEXT("/Game/Campaigns"),&URTSCampaignDefinition::CampaignId,Entry.TargetId,Campaign);
                    if (!Error.IsEmpty()) return Error;
                    for (const auto& Row:Campaign->AdditionalResources)
                        Records.Add(FString::Printf(TEXT("carry|%s|%d|%s|%d|%d|%d"),*Entry.TargetId,Row.Key,
                            *Row.Label,Row.Initial,Row.Limit,Row.CarryLimit));
                }
                if (Entry.Target==ERTSGameTarget::Catalog || Entry.HasScenario())
                {
                    const URTSEntityCatalog* Catalog=nullptr;
                    Error=URTSEntityCatalog::Resolve(Entry.HasScenario() ? Entry.ScenarioCatalog : Entry.TargetId,Catalog);
                    if (!Error.IsEmpty()) return Error;
                    rts::RuleBook Book;
                    Error=Catalog->CompileRules(Book);
                    if (!Error.IsEmpty()) return Error;
                    if (!Book.empty())
                        Records.Add(FString::Printf(TEXT("rules|%s|%016llX"),*Entry.TargetId,uint64(Book.digest())));
                    for (const auto& Row:Catalog->Orders)
                        Records.Add(FString::Printf(TEXT("order|%s|%s|%s|%d"),*Entry.TargetId,*Row.OrderId,
                            *Row.Verb,Row.Building ? Row.Building->Key : 0));
                    bool Composed=false;
                    for (const auto& Item:Catalog->Types)
                    {
                        const auto* Entity=CastChecked<URTSCatalogEntity>(Item);
                        if (Entity->Capabilities.IsEmpty()) continue;
                        Composed=true;
                        const auto D=Entity->ToDefinition();
                        const auto& A=D.attributes;
                        const FString Prefix=Entry.TargetId+TEXT("|")+Entity->EntityId+TEXT("|");
                        for (const auto& Part:Entity->Capabilities)
                            Records.Add(FString::Printf(TEXT("part|%s%s|%d"),*Prefix,*Part->CapabilityId,int32(Part->Kind)));
                        Records.Add(FString::Printf(TEXT("type|%s%d|%d|%.17g|%d|%d|%d|%d|%d|%d|%d|%.17g|%d|%d|%d|%d|%.17g|%d"),
                            *Prefix,D.key,D.lifetime,D.speed,A.maxHealth,A.cargoCapacity,A.gatherRate,A.buildRate,
                            A.productKey,A.damage,A.cooldownTicks,A.rangeCm,D.depositKey,D.stock,int32(D.storage),
                            D.buildWork,D.halfWidth,D.productionTicks));
                    }
                    if (Composed || !Book.empty() || !Catalog->Resources.IsEmpty() || !Catalog->PriceOverrides.IsEmpty() || !Catalog->Extensions.IsEmpty())
                    {
                        rts::Model Model;
                        TMap<int32,FString> Labels;
                        if (!RTSConfigureEconomy(Catalog,Model,Labels)) return TEXT("Invalid economy ")+Entry.TargetId;
                        const auto& Bank=Model.economy();
                        for (const auto& Row:Bank.rates())
                        {
                            const auto& R=Row.second;
                            Records.Add(FString::Printf(TEXT("conversion|%s|%d|%s|%d|%d|%d|%d|%d"),*Entry.TargetId,
                                Row.first,UTF8_TO_TCHAR(R.provider.c_str()),R.revision,R.input,R.units,R.output,R.yield));
                        }
                        for (const auto& Row:Bank.caps())
                            Records.Add(FString::Printf(TEXT("resource|%s|%d|%s|%d|%d"),*Entry.TargetId,Row.first,
                                *Labels.FindChecked(Row.first),Bank.opening().at(Row.first),Row.second));
                        for (const auto& Type:Catalog->Types)
                            if (const auto* Cost=Bank.price(Type->Key))
                                for (const auto& Row:*Cost)
                                    Records.Add(FString::Printf(TEXT("cost|%s|%d|%d|%d"),*Entry.TargetId,
                                        Type->Key,Row.first,Row.second));
                    }
                }
                Records.Add(FString::Printf(TEXT("entry|%s|%s|%s|%s|%s|%d"),*Id,*Entry.EntryId,
                    *Entry.Kind(),*Entry.TargetId,*Entry.MapId,static_cast<int32>(Entry.Access)));
            }
            if (Id.Equals(Asset.DefaultGame,ESearchCase::IgnoreCase)) Default=Game;
        }
        for (const auto& Binding:Asset.Bindings)
        {
            const FString Name=Key+TEXT(".")+Binding.LocalId.ToLower();
            if (!RTSGameCatalog::ValidId(Binding.LocalId) || Qualified.Contains(Name))
                return TEXT("Invalid or duplicate scoped game ")+Name;
            if (!Asset.GameIds.ContainsByPredicate([&](const FString& Game){
                return Game.Equals(Binding.GameId,ESearchCase::IgnoreCase); }))
                return TEXT("Binding must target an owned game ")+Name;
            Qualified.Add(Name,Binding.GameId.ToLower());
            Records.Add(TEXT("binding|")+Name+TEXT("|")+Binding.GameId);
        }
        if (!Default) return TEXT("Default game must be owned by this manifest");
        if (!Asset.DefaultEntry.IsEmpty() && !Default->Entries.ContainsByPredicate([&](const auto& Entry){
            return Entry.EntryId.Equals(Asset.DefaultEntry,ESearchCase::IgnoreCase); }))
            return TEXT("Unknown default entry ")+Asset.DefaultEntry;
        Visiting.Remove(Key);
        Done.Add(Key);
        return {};
    }
};
}

FString URTSGameManifest::ValidateManifest() const
{
    RTSManifest::FScope Scope;
    return Scope.Visit(*this);
}

FString URTSGameManifest::RegistryId() const
{
    RTSManifest::FScope Scope;
    if (!Scope.Visit(*this).IsEmpty()) return {};
    return Scope.Fingerprint(ManifestId);
}

rts::SystemPolicy URTSGameManifest::SystemSettings() const
{
    return {bEnableCombat,bEnableAbilities,bEnableAI};
}

FString URTSGameManifest::RequiredRegistry(const FString& Id,rts::SystemPolicy* Policy)
{
    const URTSGameManifest* Root=nullptr;
    if (!RTSGameCatalog::Find(TEXT("/Game/Manifests"),&URTSGameManifest::ManifestId,Id,Root).IsEmpty()) return {};
    const FString Registry=Root->RegistryId();
    if (Policy && !Registry.IsEmpty()) *Policy=Root->SystemSettings();
    return Registry;
}

FString URTSGameManifest::Advertise(const FString& Only)
{
    if (!Only.IsEmpty()) return RequiredRegistry(Only);
    TMap<FString,const URTSGameManifest*> Roots;
    for (const auto& Row:RTSGameCatalog::Assets<URTSGameManifest>(TEXT("/Game/Manifests")))
    {
        const auto* Asset=Cast<URTSGameManifest>(Row.GetAsset());
        if (!Asset) return {};
        const FString Key=Asset->ManifestId.ToLower();
        // Never advertise an ambiguous ID, even if the first copy validates.
        Roots.Add(Key,Roots.Contains(Key) ? nullptr : Asset);
    }
    // Standalone-only installs must not consume the bounded multiplayer offer.
    TArray<FString> Ids;
    for (const auto& Root:Roots)
    {
        const auto* Asset=Root.Value;
        if (!Asset) continue;
        RTSManifest::FScope Scope;
        if (!Scope.Visit(*Asset).IsEmpty()) continue;
        // Imported games can also be selected by a host.
        for (const auto& Game:Scope.Games)
        {
            if (!Game.Value->Entries.ContainsByPredicate([](const FRTSGameEntry& Entry){
                return Entry.Access!=ERTSGameAccess::Standalone;
            })) continue;
            if (Ids.Num()>=RTSManifest::MaxAdvertisedRoots) return {};
            Ids.Add(Scope.Fingerprint(Asset->ManifestId));
            break;
        }
    }
    Ids.Sort();
    return FString::Join(Ids,TEXT("_"));
}

bool URTSGameManifest::Compatible(const FString& Required,const FString& Offered)
{
    if (Required.Len()!=32 || Offered.IsEmpty() || Offered.Len()>RTSManifest::MaxAdvertisedRoots*33-1) return false;
    TArray<FString> Tokens;
    Offered.ParseIntoArray(Tokens,TEXT("_"),false);
    bool Found=false;
    for (const FString& Token:Tokens)
    {
        if (Token.Len()!=32) return false;
        for (TCHAR C:Token) if (!FChar::IsHexDigit(C)) return false;
        Found|=Token.Equals(Required,ESearchCase::IgnoreCase);
    }
    return Found;
}

FString URTSGameManifest::SelectGame(FString& GameId,FString& EntryId) const
{
    RTSManifest::FScope Scope;
    const FString Error=Scope.Visit(*this);
    if (!Error.IsEmpty()) return Error;
    const FString Name=(GameId.IsEmpty()?DefaultGame:GameId).ToLower();
    const auto* Game=Scope.Games.FindRef(Name.Contains(TEXT(".")) ? Scope.Qualified.FindRef(Name) : Name);
    if (!Game) return TEXT("Game outside manifest ")+ManifestId+TEXT(": ")+GameId;
    const bool Override=Game->GameId.Equals(DefaultGame,ESearchCase::IgnoreCase) && !DefaultEntry.IsEmpty();
    const FString& Requested=EntryId.IsEmpty() ? (Override?DefaultEntry:Game->DefaultEntry) : EntryId;
    const auto* Selected=Game->Entries.FindByPredicate([&](const auto& Entry){
        return Entry.EntryId.Equals(Requested,ESearchCase::IgnoreCase); });
    if (!Selected) return TEXT("Unknown game entry ")+Requested;
    GameId=Game->GameId;
    EntryId=Selected->EntryId;
    return {};
}

FString URTSGameDefinition::ResolveLaunch(const FString& Options,const TCHAR* Arguments,bool Host,FString& Effective,const URTSMapDefinition** SelectedMap,FRTSGameEntry* SelectedEntry)
{
    if (SelectedEntry) *SelectedEntry=FRTSGameEntry{};
    if (SelectedMap) *SelectedMap=nullptr;
    Effective=Options;
    TArray<FString> Parts;
    Options.ParseIntoArray(Parts,TEXT("?"),true);
    FString GameId,EntryId,ManifestId;
    int32 Games=0,EntriesRequested=0,Manifests=0;
    bool Menu=false;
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
        else if (Name==TEXT("rtsmanifest")) { ++Manifests; ManifestId=Part.Mid(12); }
        else if (Name==TEXT("rtsmenu") || Name==TEXT("rtsroom")) Menu=true;
        else if (Modes.Contains(Name)) Conflict=true;
    }
    if (!Games && !EntriesRequested && !Manifests) return {};
    FString Token;
    while (FParse::Token(Arguments,Token,false))
        if (Token.StartsWith(TEXT("-")) && Modes.Contains(Key(Token.Mid(1)))) Conflict=true;
    if (Manifests)
    {
        if (Manifests!=1 || Menu || Conflict || !RTSGameCatalog::ValidId(ManifestId) || Games>1 ||
            EntriesRequested>1 || (Games && (GameId.IsEmpty() || GameId.Len()>129)) ||
            (EntriesRequested && !RTSGameCatalog::ValidId(EntryId)))
            return TEXT("Specify one manifest with optional game and entry and no other startup mode");
        const URTSGameManifest* Manifest=nullptr;
        FString Problem=RTSGameCatalog::Find(TEXT("/Game/Manifests"),&URTSGameManifest::ManifestId,ManifestId,Manifest);
        if (!Problem.IsEmpty()) return TEXT("Manifest ")+Problem;
        Problem=Manifest->SelectGame(GameId,EntryId);
        if (!Problem.IsEmpty()) return ManifestId+TEXT(" / ")+Problem;
        if (Games)
        {
            for (auto& Part:Parts)
                if (Key(Part)==TEXT("rtsgame")) Part=TEXT("RTSGame=")+GameId;
            Effective=(Options.StartsWith(TEXT("?"))?FString(TEXT("?")):FString())+FString::Join(Parts,TEXT("?"));
        }
        else Effective+=TEXT("?RTSGame=")+GameId;
        if (!EntriesRequested) Effective+=TEXT("?RTSEntry=")+EntryId;
        Games=1;
    }
    if (Conflict || Games!=1 || EntriesRequested>1 || !RTSGameCatalog::ValidId(GameId) ||
        (EntriesRequested && !RTSGameCatalog::ValidId(EntryId)))
        return TEXT("Specify one valid game and optional entry without other startup modes");
    const URTSGameDefinition* Game=nullptr;
    FString Error=RTSGameCatalog::Find(TEXT("/Game/Games"),&URTSGameDefinition::GameId,GameId,Game);
    if (!Error.IsEmpty()) return Error;
    Error=Game->ValidateGame();
    if (!Error.IsEmpty()) return Error;
    return RTSGameCatalog::Select(*Game,EntryId,Host,Effective,SelectedMap,SelectedEntry);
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
