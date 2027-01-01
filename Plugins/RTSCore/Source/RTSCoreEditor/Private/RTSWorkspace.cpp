#include "RTSWorkspace.h"
#include "RTSPreview.h"
#include "RTSPreviewDefinition.h"
#include "Widgets/Layout/SBox.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/FileManager.h"
#include "RTSCampaignDefinition.h"
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSEntityCatalog.h"
#include "RTSWorldDefinition.h"
#include "RTSTerrainDefinition.h"
#include "RTSAnimation.h"
#include "RTSEffectDefinition.h"
#include "RTSAudioDefinition.h"
#include "RTSFrontEndDefinition.h"
#include "RTSHUDDefinition.h"
#include "RTSTacticalMapDefinition.h"
#include "RTSSettingsDefinition.h"
#include "RTSMultiplayerDefinition.h"
#include "RTSFactionDefinition.h"
#include "RTSMissionDefinition.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "FileHelpers.h"
#include "Framework/Docking/TabManager.h"
#include "IDetailsView.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "PropertyEditorModule.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace RTSWorkspace
{
// The runtime uses authored IDs, which can differ from package names.
struct FEntry
{
    FString Key;
    TStrongObjectPtr<UObject> Asset;
    TArray<FString> Links;

    bool Matches(const FString& Query) const
    {
        return Key.Contains(Query) || Asset->GetPathName().Contains(Query);
    }
};

TArray<FString> References(UObject* Object)
{
    TArray<FString> Links;
    auto Add=[&](const TCHAR* Kind,const FString& Id)
    {
        if (!Id.IsEmpty()) Links.AddUnique(FString(Kind)+TEXT(" / ")+Id);
    };
    if (auto* Setup=Cast<URTSPreviewDefinition>(Object))
    {
        if (Setup->Game) Add(TEXT("Game"),Setup->Game->GameId);
        if (Setup->Settings) Add(TEXT("Settings"),Setup->Settings->SettingsId);
    }
    if (auto* Menu=Cast<URTSFrontEndDefinition>(Object))
    {
        TArray<FRTSMenuGame> Games;
        Menu->Collect(Games);
        for (const auto& Item:Games) Add(TEXT("Game"),Item.Id);
    }
    if (auto* Manifest=Cast<URTSGameManifest>(Object))
    {
        for (const auto& Id:Manifest->GameIds) Add(TEXT("Game"),Id);
        for (const auto& Link:Manifest->Dependencies) Add(TEXT("Manifest"),Link.ManifestId);
    }
    if (auto* Game=Cast<URTSGameDefinition>(Object))
    {
        Add(TEXT("Theme"),Game->ThemeId);
        if (Game->Presentation.CommandHUD) Add(TEXT("HUD"),Game->Presentation.CommandHUD->HudId);
        if (Game->Presentation.TacticalMap) Add(TEXT("TacticalMap"),Game->Presentation.TacticalMap->TacticalId);
        for (const auto& Sound:Game->Presentation.Audio)
            if (Sound) Add(TEXT("Audio"),Sound->AudioId);
        for (const auto& Effect:Game->Presentation.Effects)
            if (Effect) Add(TEXT("Effect"),Effect->EffectId);
        for (const auto& Entry:Game->Entries)
        {
            Add(*Entry.Kind(),Entry.TargetId);
            Add(TEXT("Map"),Entry.MapId);
            Add(TEXT("Catalog"),Entry.ScenarioCatalog);
            Add(TEXT("AI"),Entry.ScenarioAI);
            for (const auto& Pair:Entry.TypeBindings) Add(TEXT("Entity"),Pair.Value);
        }
    }
    if (auto* Layout=Cast<URTSMapDefinition>(Object); Layout && Layout->Environment)
        Add(TEXT("World"),Layout->Environment->WorldId);
    if (auto* Layout=Cast<URTSMapDefinition>(Object); Layout && Layout->Terrain)
        Add(TEXT("Terrain"),Layout->Terrain->TerrainId);
    if (auto* Entity=Cast<URTSCatalogEntity>(Object))
    {
        for (const auto& Part:Entity->Capabilities)
            if (Part) Add(TEXT("Capability"),Part->CapabilityId);
        if (Entity->Product) Add(TEXT("Entity"),Entity->Product->EntityId);
    }
    if (auto* Type=Cast<URTSCatalogEntity>(Object); Type && Type->Animation)
        Add(TEXT("Animation"),Type->Animation->AnimationId);
    if (auto* Catalog=Cast<URTSEntityCatalog>(Object))
        for (const auto& Type:Catalog->Types)
            if (auto* Named=Cast<URTSCatalogEntity>(Type)) Add(TEXT("Entity"),Named->EntityId);
    if (auto* Theme=Cast<URTSThemeDefinition>(Object)) Add(TEXT("Library"),Theme->LibraryId);
    if (auto* Campaign=Cast<URTSCampaignDefinition>(Object))
    {
        Add(TEXT("Mission"),Campaign->StartingMission);
        for (const auto& Id:Campaign->Missions) Add(TEXT("Mission"),Id);
    }
    if (auto* Strategy=Cast<URTSStrategyDefinition>(Object))
    {
        Add(TEXT("Faction"),Strategy->WestFaction);
        Add(TEXT("Faction"),Strategy->EastFaction);
        Add(TEXT("AI"),Strategy->EastAIProfile);
        Add(TEXT("Mode"),Strategy->GameModeId);
    }
    if (auto* AI=Cast<URTSAIProfileDefinition>(Object))
        for (const auto& Id:AI->ResearchOrder) Add(TEXT("Technology"),Id);
    if (auto* Faction=Cast<URTSFactionDefinition>(Object))
    {
        for (const auto& Id:Faction->Technologies) Add(TEXT("Technology"),Id);
        for (const auto& Id:Faction->Abilities) Add(TEXT("Ability"),Id);
    }
    if (auto* Technology=Cast<URTSTechnologyDefinition>(Object))
    {
        for (const auto& Id:Technology->Prerequisites) Add(TEXT("Technology"),Id);
        for (const auto& Id:Technology->Upgrades) Add(TEXT("Upgrade"),Id);
    }
    if (auto* Ability=Cast<URTSAbilityDefinition>(Object)) Add(TEXT("Status"),Ability->StatusId);
    return Links;
}

using FCatalog=TArray<FEntry>;

bool CoveredByCookPath(const TArray<FString>& Paths,const FString& Folder)
{
    for (const auto& Item:Paths)
    {
        FString Path;
        if (!FParse::Value(*Item,TEXT("Path="),Path)) continue;
        Path.RemoveFromEnd(TEXT("/"));
        if (!Path.IsEmpty() && (Folder.Equals(Path) || Folder.StartsWith(Path+TEXT("/")))) return true;
    }
    return false;
}

FCatalog Scan(FContentReport* Report=nullptr)
{
    FCatalog Rows;
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    TArray<FString> CookPaths;
    if (Report)
    {
        // A commandlet starts before the editor has indexed the built-in Entry world.
        Registry.ScanPathsSynchronous({TEXT("/Game"),TEXT("/Engine/Maps")});
        GConfig->GetArray(TEXT("/Script/UnrealEd.ProjectPackagingSettings"),TEXT("DirectoriesToAlwaysCook"),CookPaths,GGameIni);
    }
    auto Read=[&]<typename T>(const TCHAR* Folder,const TCHAR* Kind,FString T::*Id)
    {
        const FString Path=FString(TEXT("/Game/"))+Folder;
        Registry.ScanPathsSynchronous({Path});
        TArray<FAssetData> Assets;
        if (Report)
        {
            Registry.GetAssetsByClass(T::StaticClass()->GetClassPathName(),Assets);
            if (T::StaticClass()==URTSPreviewDefinition::StaticClass())
            {
                TArray<FString> Excluded;
                GConfig->GetArray(TEXT("/Script/UnrealEd.ProjectPackagingSettings"),TEXT("DirectoriesToNeverCook"),Excluded,GGameIni);
                if (!CoveredByCookPath(Excluded,Path)) Report->Errors.Add(Path+TEXT(" must be excluded from cooking"));
            }
            else if (!CoveredByCookPath(CookPaths,Path))
                Report->Errors.Add(Path+TEXT(" missing from DirectoriesToAlwaysCook"));
            TArray<FString> Files;
            IFileManager::Get().FindFilesRecursive(Files,*(FPaths::ProjectContentDir()/Folder),TEXT("*.uasset"),true,false);
            for (const auto& File:Files)
            {
                FString Package;
                if (!FPackageName::TryConvertFilenameToLongPackageName(File,Package) ||
                    !Registry.GetAssetByObjectPath(FSoftObjectPath(Package+TEXT(".")+FPaths::GetBaseFilename(File))).IsValid())
                    Report->Errors.Add(TEXT("Unregistered asset file ")+File);
            }
        }
        else Registry.GetAssetsByPath(FName(*Path),Assets,true);
        for (const auto& Data:Assets)
        {
            if (Data.AssetClassPath!=T::StaticClass()->GetClassPathName()) continue;
            const FString Name=Data.PackageName.ToString();
            if (!Name.StartsWith(TEXT("/Game/"))) continue;
            if (Report && !Name.StartsWith(Path+TEXT("/")))
                Report->Errors.Add(Name+TEXT(" belongs under ")+Path);
            if (auto* Asset=Cast<T>(Data.GetAsset()))
                Rows.Add(FEntry{FString(Kind)+TEXT(" / ")+(Asset->*Id),TStrongObjectPtr<UObject>(Asset),References(Asset)});
            else if (Report) Report->Errors.Add(TEXT("Cannot load ")+Name);
        }
    };
    if (Report && !CoveredByCookPath(CookPaths,TEXT("/Game/Levels")))
        Report->Errors.Add(TEXT("/Game/Levels missing from DirectoriesToAlwaysCook"));
    Read(TEXT("Editor/Previews"),TEXT("Preview"),&URTSPreviewDefinition::PreviewId);
    Read(TEXT("Terrains"),TEXT("Terrain"),&URTSTerrainDefinition::TerrainId);
    Read(TEXT("Worlds"),TEXT("World"),&URTSWorldDefinition::WorldId);
    Read(TEXT("MapDefinitions"),TEXT("Map"),&URTSMapDefinition::MapId);
    Read(TEXT("AudioDefinitions"),TEXT("Audio"),&URTSAudioDefinition::AudioId);
    Read(TEXT("Effects"),TEXT("Effect"),&URTSEffectDefinition::EffectId);
    Read(TEXT("Animations"),TEXT("Animation"),&URTSAnimationProfile::AnimationId);
    Read(TEXT("Capabilities"),TEXT("Capability"),&URTSCapabilityDefinition::CapabilityId);
    Read(TEXT("Entities"),TEXT("Entity"),&URTSCatalogEntity::EntityId);
    Read(TEXT("EntityCatalogs"),TEXT("Catalog"),&URTSEntityCatalog::CatalogId);
    Read(TEXT("Themes"),TEXT("Theme"),&URTSThemeDefinition::ThemeId);
    Read(TEXT("AssetLibraries"),TEXT("Library"),&URTSAssetLibrary::LibraryId);
    Read(TEXT("HUDs"),TEXT("HUD"),&URTSHUDDefinition::HudId);
    Read(TEXT("Multiplayer"),TEXT("Multiplayer"),&URTSMultiplayerDefinition::RoomId);
    Read(TEXT("Settings"),TEXT("Settings"),&URTSSettingsDefinition::SettingsId);
    Read(TEXT("TacticalMaps"),TEXT("TacticalMap"),&URTSTacticalMapDefinition::TacticalId);
    Read(TEXT("FrontEnds"),TEXT("Front end"),&URTSFrontEndDefinition::MenuId);
    Read(TEXT("Manifests"),TEXT("Manifest"),&URTSGameManifest::ManifestId);
    Read(TEXT("Games"),TEXT("Game"),&URTSGameDefinition::GameId);
    Read(TEXT("Missions"),TEXT("Mission"),&URTSMissionDefinition::MissionId);
    Read(TEXT("Campaigns"),TEXT("Campaign"),&URTSCampaignDefinition::CampaignId);
    Read(TEXT("Strategies"),TEXT("Strategy"),&URTSStrategyDefinition::StrategyId);
    Read(TEXT("Factions"),TEXT("Faction"),&URTSFactionDefinition::FactionId);
    Read(TEXT("AI"),TEXT("AI"),&URTSAIProfileDefinition::ProfileId);
    Read(TEXT("GameModes"),TEXT("Mode"),&URTSGameModeDefinition::ModeId);
    Read(TEXT("Technologies"),TEXT("Technology"),&URTSTechnologyDefinition::TechnologyId);
    Read(TEXT("Upgrades"),TEXT("Upgrade"),&URTSUpgradeDefinition::UpgradeId);
    Read(TEXT("Abilities"),TEXT("Ability"),&URTSAbilityDefinition::AbilityId);
    Read(TEXT("StatusEffects"),TEXT("Status"),&URTSStatusEffectDefinition::StatusId);
    Rows.Sort([](const FEntry& A,const FEntry& B){return A.Key<B.Key;});
    return Rows;
}

const FEntry* Resolve(const FCatalog& Rows,const FString& Key,FString& Error)
{
    const FEntry* Found=nullptr;
    for (const auto& Row:Rows)
    {
        if (!Row.Key.Equals(Key,ESearchCase::IgnoreCase)) continue;
        if (Found)
        {
            Error=TEXT("Ambiguous ")+Key;
            return nullptr;
        }
        Found=&Row;
    }
    if (!Found) Error=TEXT("Missing ")+Key;
    return Found;
}

FString FContentReport::Summary() const
{
    return FString::Printf(TEXT("RTS validation %s | %d definitions | %d errors | %d warnings"),
        Errors.IsEmpty() ? TEXT("passed") : TEXT("failed"),Count,Errors.Num(),Warnings.Num());
}

void CheckCatalog(const FCatalog& Rows,FContentReport& Report)
{
    Report.Count=Rows.Num();
    if (Rows.IsEmpty()) Report.Errors.Add(TEXT("No RTS definitions found"));
    for (const auto& Row:Rows)
    {
        UObject* Asset=Row.Asset.Get();
        const FString Prefix=Asset->GetOutermost()->GetName()+TEXT(" [")+Row.Key+TEXT("] ");
        FString Error;
        if (!Resolve(Rows,Row.Key,Error)) Report.Errors.Add(Prefix+Error);
        for (const auto& Link:Row.Links)
            if (!Resolve(Rows,Link,Error)) Report.Errors.Add(Prefix+Error);
        if (Asset->GetOutermost()->IsDirty())
            Report.Warnings.Add(Prefix+TEXT("Unsaved edits are excluded from packaging"));
        if (auto* Campaign=Cast<URTSCampaignDefinition>(Asset))
        {
            for (const auto& Camera:Campaign->OpeningCameras)
                if (!Camera.LevelSequenceId.IsEmpty() &&
                    !FPackageName::DoesPackageExist(TEXT("/Game/Cinematics/")+Camera.LevelSequenceId))
                    Report.Warnings.Add(Prefix+TEXT("Missing optional sequence ")+Camera.LevelSequenceId);
        }
        TArray<FString> Optional;
        const auto* Library=Cast<URTSAssetLibrary>(Asset);
        const FString Problem=Library ? Library->ValidateLibrary(&Optional) : ValidateDefinition(Asset);
        for (const auto& Warning:Optional) Report.Warnings.Add(Prefix+Warning);
        if (!Problem.IsEmpty()) Report.Errors.Add(Prefix+Problem);
    }
}

FContentReport ValidateContent()
{
    FContentReport Report;
    const auto Rows=Scan(&Report);
    CheckCatalog(Rows,Report);
    const FString Problem=URTSStrategyDefinition::ValidateLibrary();
    if (!Problem.IsEmpty()) Report.Errors.Add(TEXT("Faction library: ")+Problem);
    Report.Errors.Sort();
    Report.Warnings.Sort();
    return Report;
}

FString CheckLinks(const FCatalog& Rows,TArray<FString> Pending)
{
    TSet<UObject*> Seen;
    while (!Pending.IsEmpty())
    {
        FString Error;
        const FEntry* Row=Resolve(Rows,Pending.Pop(),Error);
        if (!Row) return Error;
        UObject* Object=Row->Asset.Get();
        if (Seen.Contains(Object)) continue;
        Seen.Add(Object);
        auto* Package=Object->GetOutermost();
        if (Package->IsDirty() || !FPackageName::DoesPackageExist(Package->GetName()))
            return TEXT("Save before testing: ")+Row->Key;
        Pending.Append(Row->Links);
    }
    return {};
}

FString CheckSavedDependencies(UObject* Root)
{
    return CheckLinks(Scan(),References(Root));
}

// Validate the selected graph only. Preview can use unsaved values while a
// separate game process must see exactly the same saved objects.
FString CheckSelection(UObject* Object,bool RequireSaved)
{
    if (!IsValid(Object)) return TEXT("Select an asset first");
    const auto Rows=Scan();
    const auto* Root=Rows.FindByPredicate([Object](const FEntry& Row){ return Row.Asset.Get()==Object; });
    if (!Root) return TEXT("Select an indexed definition under its authoring folder");
    TArray<FString> Pending={Root->Key};
    TSet<UObject*> Seen;
    while (!Pending.IsEmpty())
    {
        FString Error;
        const auto* Row=Resolve(Rows,Pending.Pop(),Error);
        if (!Row) return Error;
        auto* Current=Row->Asset.Get();
        if (Seen.Contains(Current)) continue;
        Seen.Add(Current);
        if (RequireSaved && (Current->GetOutermost()->IsDirty() ||
            !FPackageName::DoesPackageExist(Current->GetOutermost()->GetName())))
            return TEXT("Save before testing: ")+Row->Key;
        Error=ValidateDefinition(Current);
        if (!Error.IsEmpty()) return Row->Key+TEXT(" / ")+Error;
        Pending.Append(Row->Links);
    }
    return {};
}

class SWorkspace : public SCompoundWidget
{
    friend class FRTSWorkspaceTest;
    TArray<TSharedPtr<SPanel>> Panels;
    TSharedPtr<SWidgetSwitcher> Pages;
    TSharedPtr<SScrollBox> List;
    TSharedPtr<IDetailsView> Details;
    TSharedPtr<SBox> PreviewArea;
    TStrongObjectPtr<UObject> Support;
    TSharedPtr<STextBlock> Message;
    FCatalog Rows;
    FString Filter;
    bool Related=false;

    UObject* Selection() const
    {
        const int32 Index=Pages->GetActiveWidgetIndex();
        return Panels.IsValidIndex(Index) ? Panels[Index]->Current() : Support.Get();
    }

    void Open(UObject* Object)
    {
        if (!IsValid(Object)) return;
        int32 Index=3;
        if (Object->IsA<URTSMissionDefinition>()) Index=0;
        if (Object->IsA<URTSCampaignDefinition>()) Index=1;
        if (Object->IsA<URTSStrategyDefinition>()) Index=2;
        if (Index<3) Panels[Index]->Open(Object);
        else
        {
            ClearPreview();
            Support.Reset(Object);
            Details->SetObject(Object);
            Message->SetText(FText::FromString(Object->GetPathName()));
        }
        Pages->SetActiveWidgetIndex(Index);
        if (Related) Refresh(true);
    }

    void Show(const FString& Label,UObject* Object=nullptr)
    {
        if (!Object)
        {
            List->AddSlot().Padding(3)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(Label))];
            return;
        }
        List->AddSlot().Padding(1)[SNew(SButton)
            .ToolTipText(FText::FromString(Object->GetPathName()))
            .OnClicked_Lambda([this,Weak=TWeakObjectPtr<UObject>(Object)]{Open(Weak.Get());return FReply::Handled();})
            [SNew(STextBlock).AutoWrapText(true).Text_Lambda([Weak=TWeakObjectPtr<UObject>(Object),Label]{
                return FText::FromString(Weak.IsValid() && Weak->GetOutermost()->IsDirty() ? TEXT("* ")+Label : Label);
            })]];
    }

    void Populate()
    {
        List->ClearChildren();
        List->ScrollToStart();
        if (!Related)
        {
            int32 Count=0;
            for (const auto& Row:Rows)
                if (IsValid(Row.Asset.Get()) && Row.Matches(Filter)) { Show(Row.Key,Row.Asset.Get()); ++Count; }
            if (!Count) Show(TEXT("No matches. Clear the search or refresh the catalog."));
            return;
        }
        UObject* Object=Selection();
        const FEntry* Active=Rows.FindByPredicate([Object](const FEntry& Row){return Row.Asset.Get()==Object;});
        if (!Active) { Show(TEXT("Select a catalog asset first.")); return; }
        Show(Active->Key);
        Show(TEXT("Uses"));
        if (!Active->Links.Num()) Show(TEXT("None"));
        for (const auto& Key:Active->Links)
        {
            FString Error;
            if (const auto* Target=Resolve(Rows,Key,Error)) Show(Key,Target->Asset.Get());
            else Show(Error);
        }
        Show(TEXT("Used by"));
        bool Found=false;
        for (const auto& Row:Rows)
        {
            if (!Row.Links.Contains(Active->Key)) continue;
            Show(Row.Key,Row.Asset.Get());
            Found=true;
        }
        if (!Found) Show(TEXT("None"));
    }

    FReply Refresh(bool Links)
    {
        Rows=Scan();
        Related=Links;
        Populate();
        return FReply::Handled();
    }

    FReply ValidateAll()
    {
        const auto Report=ValidateContent();
        List->ClearChildren();
        List->ScrollToStart();
        Show(Report.Summary());
        for (const auto& Error:Report.Errors) Show(TEXT("ERROR ")+Error);
        for (const auto& Warning:Report.Warnings) Show(TEXT("WARNING ")+Warning);
        Show(TEXT("Use Refresh list to return to the catalog."));
        return FReply::Handled();
    }

    void ClearPreview()
    {
        PreviewArea->SetContent(SNullWidget::NullWidget);
        PreviewArea->SetVisibility(EVisibility::Collapsed);
    }

    FReply Preview()
    {
        const FString Issue=CheckSelection(Support.Get(),false);
        if (!Issue.IsEmpty())
        {
            ClearPreview();
            Message->SetText(FText::FromString(Issue));
            return FReply::Handled();
        }
        PreviewArea->SetContent(PreviewWidget(Support.Get()));
        PreviewArea->SetVisibility(EVisibility::Visible);
        Message->SetText(FText::FromString(TEXT("Validated draft snapshot. Click Preview again after edits.")));
        return FReply::Handled();
    }

    FReply TestSaved()
    {
        FString Args;
        const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("PreviewRuns")/FGuid::NewGuid().ToString());
        FString Error=PreviewArguments(Support.Get(),Folder,Args);
        if (Error.IsEmpty())
        {
            auto Handle=LaunchPreview(Args);
            if (Handle.IsValid()) FPlatformProcess::CloseProc(Handle);
            else Error=TEXT("Could not launch the test game");
        }
        Message->SetText(FText::FromString(Error.IsEmpty()?TEXT("Launched test with isolated user directory ")+Folder:Error));
        return FReply::Handled();
    }

    FReply SaveSupport()
    {
        if (!Support.IsValid()) return FReply::Handled();
        auto* Package=Support->GetOutermost();
        const bool Saved=UEditorLoadingAndSavingUtils::SavePackages({Package},true) && !Package->IsDirty();
        Message->SetText(FText::FromString((Saved ? TEXT("Saved ") : TEXT("Save failed or cancelled for "))+Package->GetName()));
        return Refresh(Related);
    }

public:
    SLATE_BEGIN_ARGS(SWorkspace) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<SPanel> Missions,TSharedRef<SPanel> Campaigns,TSharedRef<SPanel> Strategies)
    {
        Panels={Missions,Campaigns,Strategies};
        auto& Properties=FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
        Details=Properties.CreateDetailView(FDetailsViewArgs());
        auto Tools=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4,4));
        int32 Index=0;
        for (const TCHAR* Name:{TEXT("Mission"),TEXT("Campaign"),TEXT("Strategy")})
        {
            Tools->AddSlot()[SNew(SButton).Text(FText::FromString(Name)).OnClicked_Lambda([this,Index]{
                Pages->SetActiveWidgetIndex(Index);
                if (Related) Refresh(true);
                return FReply::Handled();
            })];
            ++Index;
        }
        Tools->AddSlot()[SNew(SButton).Text(FText::FromString(TEXT("Validate all"))).OnClicked(this,&SWorkspace::ValidateAll)];
        ChildSlot.Padding(6)
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(0.3f).Padding(4)
            [
                SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[SNew(SSearchBox).HintText(FText::FromString(TEXT("Type, ID or path")))
                    .OnTextChanged_Lambda([this](const FText& Text){
                        Filter=Text.ToString().TrimStartAndEnd();
                        Related=false;
                        Populate();
                    })]
                +SVerticalBox::Slot().AutoHeight().Padding(0,5)
                [
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("Refresh list"))).OnClicked(this,&SWorkspace::Refresh,false)]
                    +SHorizontalBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("Related"))).OnClicked(this,&SWorkspace::Refresh,true)]
                ]
                +SVerticalBox::Slot()[SAssignNew(List,SScrollBox)]
            ]
            +SHorizontalBox::Slot().FillWidth(0.7f)
            [
                SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[Tools]
                +SVerticalBox::Slot()
                [
                    SAssignNew(Pages,SWidgetSwitcher)
                    +SWidgetSwitcher::Slot()[Missions]
                    +SWidgetSwitcher::Slot()[Campaigns]
                    +SWidgetSwitcher::Slot()[Strategies]
                    +SWidgetSwitcher::Slot()
                    [
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight().Padding(0,6)[SAssignNew(Message,STextBlock).AutoWrapText(true)]
                        +SVerticalBox::Slot().AutoHeight()
                        [SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,4))
                            +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("Save supporting asset"))).OnClicked(this,&SWorkspace::SaveSupport)]
                            +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("Preview"))).OnClicked(this,&SWorkspace::Preview)]
                            +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("Hide preview"))).OnClicked_Lambda([this]{
                                ClearPreview();
                                Message->SetText(FText::FromString(Support->GetPathName()));
                                return FReply::Handled();
                            })]
                            +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("Test saved"))).OnClicked(this,&SWorkspace::TestSaved)
                                .IsEnabled_Lambda([this]{ return Support.IsValid() && (Support->IsA<URTSPreviewDefinition>() || Support->IsA<URTSGameDefinition>() || Support->IsA<URTSGameManifest>()); })]]
                        +SVerticalBox::Slot().FillHeight(1.3f)[SAssignNew(PreviewArea,SBox).Visibility(EVisibility::Collapsed)]
                        +SVerticalBox::Slot()[Details.ToSharedRef()]
                    ]
                ]
            ]
        ];
        Refresh(false);
    }
};

TSharedRef<SWidget> Create(TSharedRef<SPanel> Missions,TSharedRef<SPanel> Campaigns,TSharedRef<SPanel> Strategies)
{
    return SNew(SWorkspace,Missions,Campaigns,Strategies);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSContentValidationTest,"RTS.Foundation.ContentValidation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSContentValidationTest::RunTest(const FString&)
{
    TestTrue(TEXT("Parent cook directory"),CoveredByCookPath({TEXT("(Path=\"/Game\")")},TEXT("/Game/AI")));
    TestFalse(TEXT("Similar folder"),CoveredByCookPath({TEXT("(Path=\"/Game/A\")")},TEXT("/Game/AI")));
    const auto Live=ValidateContent();
    for (const auto& Error:Live.Errors) AddError(Error);
    TestTrue(TEXT("Installed definitions"),Live.Count>0);
    FContentReport Empty;
    CheckCatalog({},Empty);
    TestFalse(TEXT("Empty catalog rejected"),Empty.Errors.IsEmpty());
    auto* AI=NewObject<URTSAIProfileDefinition>();
    AI->ProfileId=TEXT("Test");
    AI->ResearchOrder.Add(TEXT("MissingTech"));
    auto* Mode=NewObject<URTSGameModeDefinition>();
    Mode->ModeId=TEXT("Test");
    Mode->HoldTicks=1;
    FCatalog Rows;
    Rows.Add(FEntry{TEXT("AI / Test"),TStrongObjectPtr<UObject>(AI),References(AI)});
    Rows.Add(FEntry{TEXT("Mode / Test"),TStrongObjectPtr<UObject>(Mode),{}});
    FContentReport Invalid;
    CheckCatalog(Rows,Invalid);
    TestEqual(TEXT("Invalid AI, research and mode, independent namespaces"),Invalid.Errors.Num(),3);
    TestTrue(TEXT("Missing technology identified"),FString::Join(Invalid.Errors,TEXT(" ")).Contains(TEXT("MissingTech")));
    Rows.Add(FEntry{TEXT("AI / test"),TStrongObjectPtr<UObject>(AI),{}});
    FContentReport Duplicate;
    CheckCatalog(Rows,Duplicate);
    TestTrue(TEXT("Case-insensitive duplicate"),FString::Join(Duplicate.Errors,TEXT(" ")).Contains(TEXT("Ambiguous")));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSWorkspaceTest,"RTS.Foundation.EditorTools",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSWorkspaceTest::RunTest(const FString&)
{
    auto Tabs=FGlobalTabmanager::Get();
    const FTabId Id(FName(TEXT("RTSWorkspace")));
    if (!IsRunningCommandlet() && FApp::IsUnattended() && !Tabs->FindExistingLiveTab(Id))
    {
        auto Tab=Tabs->TryInvokeTab(Id);
        if (!TestTrue(TEXT("Workspace opens"),Tab.IsValid())) return false;
        auto Workspace=StaticCastSharedRef<SWorkspace>(Tab->GetContent());
        Workspace->Refresh(true);
        FString PreviewIssue;
        const auto* Example=Resolve(Workspace->Rows,TEXT("Preview / PatrolWide"),PreviewIssue);
        if (Example)
        {
            Workspace->Open(Example->Asset.Get());
            Workspace->Preview();
            TestTrue(TEXT("Preview shown"),Workspace->PreviewArea->GetVisibility()==EVisibility::Visible);
            Workspace->ClearPreview();
            TestTrue(TEXT("Preview closed"),Workspace->PreviewArea->GetVisibility()==EVisibility::Collapsed);
        }
        else AddError(PreviewIssue);
        for (const TCHAR* Key:{TEXT("Game / NorthernExpedition"),TEXT("Campaign / ConvoyRoad"),TEXT("Mission / FinalStand"),
            TEXT("Strategy / BastionWatch"),TEXT("Faction / Alchemists")})
        {
            FString Problem;
            const FEntry* Entry=Resolve(Workspace->Rows,Key,Problem);
            if (!Entry) { AddError(Problem); break; }
            // Opening a related entry rebuilds the catalog, invalidating the row.
            UObject* Object=Entry->Asset.Get();
            Workspace->Open(Object);
            TestTrue(Key,Workspace->Selection()==Object);
        }
        for (int32 Index=0;Index<3;++Index)
        {
            Workspace->Pages->SetActiveWidgetIndex(Index);
            TestNotNull(TEXT("Selection retained when switching panels"),Workspace->Selection());
        }
        Tab->RequestCloseTab();
    }
    auto Rows=Scan();
    FString Error;
    const auto* Campaign=Resolve(Rows,TEXT("Campaign / convoyroad"),Error);
    const auto* Strategy=Resolve(Rows,TEXT("Strategy / BastionWatch"),Error);
    const auto* Game=Resolve(Rows,TEXT("Game / NorthernExpedition"),Error);
    if (!Campaign || !Strategy || !Game) { AddError(Error); return false; }
    const auto* Pair=Resolve(Rows,TEXT("Manifest / ReferencePair"),Error);
    TestTrue(TEXT("Manifest links"),Pair && Pair->Links.Contains(TEXT("Game / CinderField")) &&
        Pair->Links.Contains(TEXT("Manifest / ReferenceCore")) && CheckLinks(Rows,Pair->Links).IsEmpty());
    const auto* CommandLab=Resolve(Rows,TEXT("Game / CommandLab"),Error);
    TestTrue(TEXT("Game links to HUD"),CommandLab && CommandLab->Links.Contains(TEXT("HUD / FieldOrders")) &&
        CheckLinks(Rows,CommandLab->Links).IsEmpty());
    const auto* Menu=Resolve(Rows,TEXT("Front end / Showcase"),Error);
    TestTrue(TEXT("Front end links to three games"),Menu && Menu->Links.Num()==3 &&
        Menu->Links.Contains(TEXT("Game / NorthernExpedition")) && CheckLinks(Rows,Menu->Links).IsEmpty());
    TestTrue(TEXT("Game links to campaign and mission"),Game->Links.Contains(TEXT("Campaign / NorthernFront")) &&
        Game->Links.Contains(TEXT("Mission / IndustrialExpansion")));
    const auto* Demo=Resolve(Rows,TEXT("Game / EmberDemo"),Error);
    const auto* Theme=Resolve(Rows,TEXT("Theme / Ember"),Error);
    TestTrue(TEXT("Game to theme to library"),Demo && Theme && Demo->Links.Contains(TEXT("Theme / Ember")) &&
        Theme->Links.Contains(TEXT("Library / BasicForms")) && CheckLinks(Rows,Theme->Links).IsEmpty());
    const auto* Atlas=Resolve(Rows,TEXT("Game / AtlasLab"),Error);
    const auto* Map=Resolve(Rows,TEXT("Map / CrossDeck"),Error);
    TestTrue(TEXT("Game layouts and shared world"),Atlas && Map && Atlas->Links.Contains(TEXT("Map / CrossDeck")) &&
        Atlas->Links.Contains(TEXT("Map / LongDeck")) && Map->Links.Contains(TEXT("World / RelayWorld")) &&
        CheckLinks(Rows,Atlas->Links).IsEmpty());
    TestTrue(TEXT("Game dependencies saved"),CheckLinks(Rows,Game->Links).IsEmpty());
    TestTrue(TEXT("Search by path"),Campaign->Matches(TEXT("/game/campaigns/")));
    TestFalse(TEXT("Filter unrelated assets"),Strategy->Matches(TEXT("convoyroad")));
    TestTrue(TEXT("Campaign uses entry"),Campaign->Links.Contains(TEXT("Mission / FinalStand")));
    TestTrue(TEXT("Shared faction listed once"),Strategy->Links.FilterByPredicate([](const FString& Key){
        return Key.StartsWith(TEXT("Faction / "));}).Num()==1);
    TestTrue(TEXT("Campaign dependencies saved"),CheckLinks(Rows,Campaign->Links).IsEmpty());
    TestTrue(TEXT("Strategy dependencies saved"),CheckLinks(Rows,Strategy->Links).IsEmpty());
    auto* Draft=NewObject<URTSFactionDefinition>(GetTransientPackage());
    Draft->Technologies.Add(TEXT("Unknown711"));
    TestTrue(TEXT("Missing technology"),CheckLinks(Rows,References(Draft)).StartsWith(TEXT("Missing ")));
    Rows.Add(FEntry{TEXT("Technology / Unknown711"),TStrongObjectPtr<UObject>(Draft),{}});
    TestTrue(TEXT("Unsaved dependency"),CheckLinks(Rows,References(Draft)).StartsWith(TEXT("Save before testing")));
    Rows.Add(FEntry{TEXT("Technology / UNKNOWN711"),TStrongObjectPtr<UObject>(Draft),{}});
    TestTrue(TEXT("Ambiguous dependency"),CheckLinks(Rows,References(Draft)).StartsWith(TEXT("Ambiguous ")));
    return true;
}
#endif
}
