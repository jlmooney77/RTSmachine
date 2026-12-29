#include "RTSWorkspace.h"
#include "RTSCampaignDefinition.h"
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

FCatalog Scan()
{
    FCatalog Rows;
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    auto Read=[&]<typename T>(const TCHAR* Folder,const TCHAR* Kind,FString T::*Id)
    {
        const FString Path=FString(TEXT("/Game/"))+Folder;
        Registry.ScanPathsSynchronous({Path});
        TArray<FAssetData> Assets;
        Registry.GetAssetsByPath(FName(*Path),Assets,true);
        for (const auto& Data:Assets)
        {
            if (Data.AssetClassPath!=T::StaticClass()->GetClassPathName()) continue;
            if (auto* Asset=Cast<T>(Data.GetAsset()))
                Rows.Add(FEntry{FString(Kind)+TEXT(" / ")+(Asset->*Id),TStrongObjectPtr<UObject>(Asset),References(Asset)});
        }
    };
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

class SWorkspace : public SCompoundWidget
{
    friend class FRTSWorkspaceTest;
    TArray<TSharedPtr<SPanel>> Panels;
    TSharedPtr<SWidgetSwitcher> Pages;
    TSharedPtr<SScrollBox> List;
    TSharedPtr<IDetailsView> Details;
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
                        +SVerticalBox::Slot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Save supporting asset")))
                            .OnClicked(this,&SWorkspace::SaveSupport)]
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
        for (const TCHAR* Key:{TEXT("Campaign / ConvoyRoad"),TEXT("Mission / FinalStand"),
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
    if (!Campaign || !Strategy) { AddError(Error); return false; }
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
