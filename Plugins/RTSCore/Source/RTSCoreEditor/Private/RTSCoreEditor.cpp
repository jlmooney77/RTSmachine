#include "CoreMinimal.h"
#include "RTSWorkspace.h"
#include "RTSPreview.h"
#include "RTSPreviewDefinition.h"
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
#include "Widgets/Layout/SScrollBox.h"
#include "RTSMissionDefinition.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "Misc/CoreDelegates.h"
#include "Selection.h"
#include "GameFramework/Actor.h"
#include "Widgets/SBoxPanel.h"
#include "UObject/SavePackage.h"
#include "Engine/World.h"
#include "FileHelpers.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/Application/SlateApplication.h"
#include "IDetailsView.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Misc/FileHelper.h"
#include "PropertyCustomizationHelpers.h"
#include "PropertyEditorModule.h"
#include "ScopedTransaction.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Text/STextBlock.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"

namespace
{
const FName WorkspaceTab(TEXT("RTSWorkspace"));
const FName AuthorTab(TEXT("RTSMissionAuthoring"));
const FString MissionRoot(TEXT("/Game/Missions/"));

FString CheckId(const FString& Id,const URTSMissionDefinition* Current)
{
    if (!rts::missionName(TCHAR_TO_UTF8(*Id))) return TEXT("Use 1–64 ASCII letters, digits or underscores, starting with a letter.");
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    Registry.ScanPathsSynchronous({TEXT("/Game/Missions")});
    TArray<FAssetData> Entries;
    Registry.GetAssetsByPath(TEXT("/Game/Missions"),Entries,true);
    for (const auto& Entry:Entries)
    {
        if (Entry.AssetClassPath!=URTSMissionDefinition::StaticClass()->GetClassPathName()) continue;
        const auto* Other=Cast<URTSMissionDefinition>(Entry.GetAsset());
        if (!Other) return TEXT("Cannot read ")+Entry.PackageName.ToString();
        if (Other!=Current && Other->MissionId.Equals(Id,ESearchCase::IgnoreCase))
            return TEXT("Mission ID already used by ")+Entry.PackageName.ToString();
    }
    return {};
}

FString ValidateDraft(const URTSMissionDefinition& Asset)
{
    if (!Asset.GetOutermost()->GetName().StartsWith(MissionRoot)) return TEXT("Save under /Game/Missions.");
    const FString Error=CheckId(Asset.MissionId,&Asset);
    if (!Error.IsEmpty()) return Error;
    const auto& Level=Asset.Level.ToSoftObjectPath();
    const auto WorldData=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().GetAssetByObjectPath(Level);
    if (!WorldData.IsValid() || WorldData.AssetClassPath!=UWorld::StaticClass()->GetClassPathName() ||
        !FPackageName::DoesPackageExist(Level.GetLongPackageName())) return TEXT("Select a saved world in Level.");
    rts::Model Model;
    if (!Model.configure(20,Asset.bHeadquartersMatch ? rts::referenceTypes() : rts::prototypeTypes(),{},{},160) ||
        !Model.economy().configure({{1,500,2000},{2,250,1000}},{})) return TEXT("Could not configure the default catalog.");
    const auto Problem=rts::validateMission(Asset.ToMission(),Model,TCHAR_TO_UTF8(*Level.GetLongPackageName()));
    return UTF8_TO_TCHAR(Problem.c_str());
}

URTSMissionDefinition* CreateDraft(const FString& Id,const URTSMissionDefinition* Source,FString& Error)
{
    Error=CheckId(Id,nullptr);
    if (!Error.IsEmpty()) return nullptr;
    const FString Path=MissionRoot+Id;
    if (!FPackageName::IsValidLongPackageName(Path) || FPackageName::DoesPackageExist(Path) || FindPackage(nullptr,*Path))
    {
        Error=TEXT("Package unavailable. Choose a new ID.");
        return nullptr;
    }
    UPackage* Package=CreatePackage(*Path);
    auto* Asset=Source ? DuplicateObject<URTSMissionDefinition>(Source,Package,*Id) :
        NewObject<URTSMissionDefinition>(Package,*Id,RF_Public|RF_Standalone|RF_Transactional);
    Asset->SetFlags(RF_Public|RF_Standalone|RF_Transactional);
    Asset->MissionId=Id;
    Asset->DisplayName=FText::FromString(Id);
    if (!Source)
    {
        Asset->SchemaVersion=2;
        Asset->Level=TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Engine/Maps/Entry.Entry")));
        auto& Slot=Asset->PlayerSlots.AddDefaulted_GetRef();
        Slot.SlotId=TEXT("West");
        Slot.StarterId=TEXT("Builder");
        Slot.TypeKey=3;
        Slot.StartingResources.Add(1,800);
        Slot.StartingResources.Add(2,300);
    }
    FAssetRegistryModule::AssetCreated(Asset);
    Asset->MarkPackageDirty();
    return Asset;
}

enum class EEdit { Goal, Notice, Starter, Camera, Marker, Region };

template<typename T>
FString NextId(const TArray<T>& Rows,const FString& Prefix)
{
    for (int32 I=1;;++I)
    {
        const FString Candidate=Prefix+FString::FromInt(I);
        if (!Rows.ContainsByPredicate([&](const T& Row){return Row.Id.Equals(Candidate,ESearchCase::IgnoreCase);}))
            return Candidate;
    }
}

// Row numbers in the tab start at one. Array indices here start at zero.
FString EditDraft(URTSMissionDefinition& Asset,EEdit Edit,int32 Index,FVector Point)
{
    if (Asset.SchemaVersion!=2) return TEXT("These shortcuts require schema 2.");
    if ((Edit==EEdit::Goal || Edit==EEdit::Starter || Edit==EEdit::Camera) && !Asset.PlayerSlots.IsValidIndex(Index))
        return TEXT("Select an existing player slot row.");
    if ((Edit==EEdit::Notice || Edit==EEdit::Marker) && !Asset.Objectives.IsValidIndex(Index))
        return TEXT("Select an existing objective row.");
    if (Edit==EEdit::Goal && Asset.Objectives.Num()>=64) return TEXT("A mission supports at most 64 objectives.");
    if (Edit==EEdit::Region && !Asset.Regions.IsValidIndex(Index)) return TEXT("Add a region first and select its row.");
    const FScopedTransaction Transaction(NSLOCTEXT("RTS","EditMission","Edit RTS mission"),
        Asset.GetOutermost()!=GetTransientPackage());
    Asset.Modify();
    switch (Edit)
    {
        case EEdit::Goal:
        {
            const FString Id=NextId(Asset.Objectives,TEXT("Factory"));
            auto& Goal=Asset.Objectives.AddDefaulted_GetRef();
            Goal.Id=Id;
            Goal.SlotId=Asset.PlayerSlots[Index].SlotId;
            Goal.Title=FText::FromString(TEXT("Build a factory"));
            Goal.Kind=ERTSObjectiveKind::Construct;
            Goal.TargetKey=4;
            break;
        }
        case EEdit::Notice:
        {
            const auto& Goal=Asset.Objectives[Index];
            const FString Id=NextId(Asset.Triggers,TEXT("Report"));
            auto& Rule=Asset.Triggers.AddDefaulted_GetRef();
            Rule.Id=Id;
            Rule.Event=ERTSTriggerEvent::Completed;
            Rule.SourceId=Goal.Id;
            auto& Action=Rule.Actions.AddDefaulted_GetRef();
            Action.Operation=ERTSTriggerOp::Notify;
            Action.Target=Goal.SlotId;
            Action.Value=TEXT("Objective complete.");
            break;
        }
        case EEdit::Starter: Asset.PlayerSlots[Index].Position=Point; break;
        case EEdit::Camera: Asset.PlayerSlots[Index].CameraHome=Point; break;
        case EEdit::Marker:
            Asset.Objectives[Index].bShowMarker=true;
            Asset.Objectives[Index].MarkerPosition=Point;
            break;
        case EEdit::Region:
        {
            auto& Box=Asset.Regions[Index];
            const FVector Half=(Box.Upper-Box.Lower)*.5;
            Box.Lower=Point-Half;
            Box.Upper=Point+Half;
            break;
        }
    }
    Asset.PostEditChange();
    Asset.MarkPackageDirty();
    return {};
}

FString TestArguments(const URTSMissionDefinition& Asset)
{
    int32 Humans=0;
    for (const auto& Slot:Asset.PlayerSlots) if (!Slot.bPassive) ++Humans;
    return FString::Printf(TEXT("\"%s\" \"%s%s\" -game -windowed -ResX=1600 -ResY=900 -RTSMission=%s"),
        *FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()),*Asset.Level.ToSoftObjectPath().GetLongPackageName(),
        Humans>1 ? TEXT("?listen") : TEXT(""),*Asset.MissionId);
}

FProcHandle LaunchGame(const FString& Args)
{
    UE::HAL::FProcessStartInfo Info;
    Info.Uri=FPlatformProcess::ExecutablePath();
    Info.Arguments=*Args;
    Info.bDetached=true;
    return FPlatformProcess::CreateProc(Info).Get<0>();
}

class SMissionAuthor : public RTSWorkspace::SPanel
{
    TStrongObjectPtr<URTSMissionDefinition> Draft;
    TSharedPtr<IDetailsView> Details;
    TSharedPtr<SEditableTextBox> NewId;
    TSharedPtr<STextBlock> Feedback;
    int32 Row=1;

    FReply Report(const FString& Text)
    {
        Feedback->SetText(FText::FromString(Text));
        return FReply::Handled();
    }

    void Select(URTSMissionDefinition* Asset)
    {
        Draft.Reset(Asset);
        Details->SetObject(Asset);
        Report(Asset ? TEXT("Editing ")+Asset->GetPathName() : TEXT("Select a mission or enter a new ID."));
    }

    FReply Create(bool Copy)
    {
        if (Copy && !Draft.IsValid()) return Report(TEXT("Select a mission to copy."));
        FString Error;
        auto* Asset=CreateDraft(NewId->GetText().ToString().TrimStartAndEnd(),Copy ? Draft.Get() : nullptr,Error);
        if (!Asset) return Report(Error);
        Select(Asset);
        NewId->SetText(FText::GetEmpty());
        return Report(TEXT("New unsaved mission: ")+Asset->MissionId);
    }

    FReply Edit(EEdit Operation)
    {
        if (!Draft.IsValid()) return Report(TEXT("Select a mission first."));
        FVector Point=FVector::ZeroVector;
        if (Operation!=EEdit::Goal && Operation!=EEdit::Notice)
        {
            USelection* Selection=GEditor->GetSelectedActors();
            auto* Actor=Selection->Num()==1 ? Cast<AActor>(Selection->GetSelectedObject(0)) : nullptr;
            if (!Actor || Actor->GetWorld()!=GEditor->GetEditorWorldContext().World())
                return Report(TEXT("Select exactly one actor in the level editor."));
            if (Actor->GetWorld()->GetOutermost()->GetName()!=Draft->Level.ToSoftObjectPath().GetLongPackageName())
                return Report(TEXT("Open the mission's Level before copying a position."));
            Point=Actor->GetActorLocation();
        }
        const FString Error=EditDraft(*Draft.Get(),Operation,Row-1,Point);
        if (!Error.IsEmpty()) return Report(Error);
        Details->ForceRefresh();
        return Report(Operation==EEdit::Goal ? TEXT("Objective added. Expand Objectives to edit it.") :
            Operation==EEdit::Notice ? TEXT("Completion notice added. Expand Triggers to edit it.") :
            TEXT("Copied actor location: ")+Point.ToString());
    }

    FReply Check(bool Save,bool Launch)
    {
        if (!Draft.IsValid()) return Report(TEXT("Select a mission first."));
        const FString Error=ValidateDraft(*Draft.Get());
        if (!Error.IsEmpty()) return Report(Error);
        if (!Save) return Report(TEXT("Valid with the default RTS catalog. Changes have not been saved by this check."));
        UPackage* Package=Draft->GetOutermost();
        if (!UEditorLoadingAndSavingUtils::SavePackages({Package},true) || Package->IsDirty())
            return Report(TEXT("Mission save cancelled or failed."));
        if (!Launch) return Report(TEXT("Saved ")+Draft->MissionId);
        const FString Args=TestArguments(*Draft.Get());
        auto Handle=LaunchGame(Args);
        if (!Handle.IsValid()) return Report(TEXT("Saved, but the test game could not start."));
        FPlatformProcess::CloseProc(Handle);
        return Report(TEXT("Started test game for ")+Draft->MissionId);
    }

public:
    UObject* Current() const override { return Draft.Get(); }
    void Open(UObject* Asset) override { Select(Cast<URTSMissionDefinition>(Asset)); }

    SLATE_BEGIN_ARGS(SMissionAuthor) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&)
    {
        auto& Properties=FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
        FDetailsViewArgs Args;
        Args.NameAreaSettings=FDetailsViewArgs::HideNameArea;
        Details=Properties.CreateDetailView(Args);
        auto Tools=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,5));
        auto Button=[&](const TCHAR* Text,TFunction<FReply()> Click)
        {
            Tools->AddSlot()[SNew(SButton).Text(FText::FromString(Text)).OnClicked_Lambda(MoveTemp(Click))];
        };
        Button(TEXT("Validate"),[this]{return Check(false,false);});
        Button(TEXT("Save"),[this]{return Check(true,false);});
        Button(TEXT("Save & Test"),[this]{return Check(true,true);});
        Tools->AddSlot()[SNew(STextBlock).Text(FText::FromString(TEXT("Row")))];
        Tools->AddSlot()[SNew(SSpinBox<int32>).MinValue(1).MaxValue(64).Value(1)
            .OnValueChanged_Lambda([this](int32 Value){Row=Value;})];
        Button(TEXT("+ Factory goal for slot"),[this]{return Edit(EEdit::Goal);});
        Button(TEXT("+ Notice for goal"),[this]{return Edit(EEdit::Notice);});
        auto Positions=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,5));
        Positions->AddSlot()[SNew(STextBlock).Text(FText::FromString(TEXT("Use selected actor for")))];
        auto Place=[&](const TCHAR* Name,EEdit Operation)
        {
            Positions->AddSlot()[SNew(SButton).Text(FText::FromString(Name))
                .OnClicked_Lambda([this,Operation]{return Edit(Operation);})];
        };
        Place(TEXT("Starter"),EEdit::Starter);
        Place(TEXT("Camera home"),EEdit::Camera);
        Place(TEXT("Goal marker"),EEdit::Marker);
        Place(TEXT("Region center"),EEdit::Region);
        ChildSlot.Padding(10)
        [
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,3)
            [
                SNew(SObjectPropertyEntryBox).AllowedClass(URTSMissionDefinition::StaticClass())
                .ObjectPath_Lambda([this](){return Draft.IsValid() ? Draft->GetPathName() : FString();})
                .OnObjectChanged_Lambda([this](const FAssetData& Data){Select(Cast<URTSMissionDefinition>(Data.GetAsset()));})
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,3)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot()[SAssignNew(NewId,SEditableTextBox).HintText(FText::FromString(TEXT("New mission ID")))]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("New"))).OnClicked(this,&SMissionAuthor::Create,false)]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Duplicate"))).OnClicked(this,&SMissionAuthor::Create,true)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5)[Tools]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5)[Positions]
            +SVerticalBox::Slot().AutoHeight().Padding(0,6)
            [SAssignNew(Feedback,STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Choose a mission above or enter a new ID. Row numbers start at 1.")))]
            +SVerticalBox::Slot().FillHeight(1)[Details.ToSharedRef()]
        ];
    }
};

#if WITH_DEV_AUTOMATION_TESTS
bool SaveExample(const FString& Id,const URTSMissionDefinition* Source)
{
    const FString Path=MissionRoot+Id;
    if (FPackageName::DoesPackageExist(Path)) return true;
    FString Error;
    if (Source && (Source->Objectives.Num()!=1 || Source->PlayerSlots.Num()!=1)) return false;
    auto* Asset=CreateDraft(Id,Source,Error);
    if (!Asset) return false;
    if (!Source)
    {
        if (!EditDraft(*Asset,EEdit::Goal,0,{}).IsEmpty() ||
            !EditDraft(*Asset,EEdit::Marker,0,FVector(500,0,0)).IsEmpty() ||
            !EditDraft(*Asset,EEdit::Notice,0,{}).IsEmpty()) return false;
        Asset->DisplayName=FText::FromString(TEXT("Foundry Lesson"));
        Asset->Description=FText::FromString(TEXT("Build a factory at the marker to test the completion notice."));
    }
    else
    {
        Asset->DisplayName=FText::FromString(TEXT("Foundry Rush"));
        Asset->Description=FText::FromString(TEXT("Complete a factory within 600 simulation ticks."));
        Asset->Objectives[0].TimeLimitTicks=600;
        for (bool Win:{true,false})
        {
            auto& Rule=Asset->Outcomes.AddDefaulted_GetRef();
            Rule.Id=Win ? TEXT("FactoryOnline") : TEXT("DeadlineMissed");
            Rule.When=Win ? ERTSOutcomeWhen::ObjectiveCompleted : ERTSOutcomeWhen::ObjectiveFailed;
            Rule.SourceId=Asset->Objectives[0].Id;
            Rule.Result=Win ? ERTSMissionResult::Victory : ERTSMissionResult::Defeat;
            if (Win) Rule.WinnerSlot=Asset->PlayerSlots[0].SlotId;
        }
    }
    Error=ValidateDraft(*Asset);
    if (!Error.IsEmpty())
    {
        UE_LOG(LogTemp,Error,TEXT("Authoring example: %s"),*Error);
        return false;
    }
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Asset->GetOutermost(),Asset,*File,Args);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSAuthoringTest,"RTS.Foundation.MissionAuthoring",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSAuthoringTest::RunTest(const FString& Parameters)
{
    if (GIsEditor && !IsRunningCommandlet())
    {
        auto Tabs=FGlobalTabmanager::Get();
        TestTrue(TEXT("Mission authoring registered"),Tabs->HasTabSpawner(AuthorTab));
        if (FApp::IsUnattended() && !Tabs->FindExistingLiveTab(FTabId(AuthorTab)))
        {
            auto Tab=Tabs->TryInvokeTab(FTabId(AuthorTab));
            if (!TestTrue(TEXT("Construct authoring tab and property forms"),Tab.IsValid())) return false;
            Tab->RequestCloseTab();
        }
    }
    const bool Generate=FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMissionExamples"));
    const URTSMissionDefinition* Lesson=nullptr;
    for (const FString& Id:{FString(TEXT("FoundryLesson")),FString(TEXT("FoundryRush"))})
    {
        if (Generate && !TestTrue(TEXT("Save authoring example"),SaveExample(Id,Lesson))) return false;
        const auto* Asset=LoadObject<URTSMissionDefinition>(nullptr,*(MissionRoot+Id+TEXT(".")+Id));
        if (!TestNotNull(TEXT("Saved authoring example"),Asset)) return false;
        TestEqual(TEXT("Mission ID"),Asset->MissionId,Id);
        TestEqual(TEXT("Draft validation"),ValidateDraft(*Asset),FString());
        if (!TestTrue(TEXT("Authored rows"),Asset->Objectives.Num()==1 && Asset->Triggers.Num()==1 &&
            Asset->PlayerSlots.Num()==1 && Asset->Objectives[0].bShowMarker)) return false;
        TestEqual(TEXT("Trigger source"),Asset->Triggers[0].SourceId,Asset->Objectives[0].Id);
        TestEqual(TEXT("Outcome count"),Asset->Outcomes.Num(),Lesson ? 2 : 0);
        TestTrue(TEXT("Launch mission"),TestArguments(*Asset).EndsWith(TEXT("-RTSMission=")+Id));
        if (!Lesson) Lesson=Asset;
    }
    if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("RTSAuthorLaunchSmoke")))
    {
        const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AuthorLaunch"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        const FString Log=Folder/TEXT("game.log");
        auto Handle=LaunchGame(TestArguments(*Lesson)+FString::Printf(
            TEXT(" -NullRHI -NoSound -NoSplash -NoP4 -Unattended -NoAutoConnect -seconds=8 -ExecCmds=RTSMissionValidate \"-UserDir=%s\" \"-abslog=%s\""),
            *Folder,*Log));
        if (!TestTrue(TEXT("Launch test process"),Handle.IsValid())) return false;
        const bool Exited=FPlatformProcess::WaitForProcWithTimeout(Handle,90.,.1);
        int32 Code=-1;
        if (Exited) FPlatformProcess::GetProcReturnCode(Handle,&Code);
        FPlatformProcess::CloseProc(Handle);
        FString Output;
        TestTrue(TEXT("Test game loads selected asset"),Exited && Code==0 &&
            FFileHelper::LoadFileToString(Output,*Log) && Output.Contains(TEXT("RTS mission initialized id=FoundryLesson")) &&
            Output.Contains(TEXT("Mission validation passed")));
    }
    TestFalse(TEXT("Duplicate ID"),CheckId(TEXT("foundrylesson"),nullptr).IsEmpty());
    TestFalse(TEXT("Reject paths"),CheckId(TEXT("../Bad"),nullptr).IsEmpty());
    auto* Copy=DuplicateObject<URTSMissionDefinition>(Lesson,GetTransientPackage());
    Copy->SetFlags(RF_Transactional);
    TestFalse(TEXT("Reject missing row"),EditDraft(*Copy,EEdit::Marker,3,{}).IsEmpty());
    TestTrue(TEXT("Second goal"),EditDraft(*Copy,EEdit::Goal,0,{}).IsEmpty());
    TestTrue(TEXT("Second notice"),EditDraft(*Copy,EEdit::Notice,1,{}).IsEmpty());
    TestTrue(TEXT("Independent IDs"),Copy->Objectives[1].Id!=Copy->Objectives[0].Id &&
        Copy->Triggers[1].SourceId==Copy->Objectives[1].Id && Lesson->Objectives.Num()==1);
    const FVector Position(350,200,0);
    Copy->Regions.AddDefaulted();
    for (auto Op:{EEdit::Camera,EEdit::Starter,EEdit::Marker,EEdit::Region})
        TestTrue(TEXT("Apply anchor"),EditDraft(*Copy,Op,0,Position).IsEmpty());
    TestTrue(TEXT("Anchor positions"),Copy->PlayerSlots[0].Position==Position &&
        Copy->PlayerSlots[0].CameraHome==Position && Copy->Objectives[0].MarkerPosition==Position &&
        Copy->Regions[0].Lower==Position-FVector(100) && Copy->Regions[0].Upper==Position+FVector(100));
    Copy->PlayerSlots.AddDefaulted();
    TestTrue(TEXT("Multiplayer launch"),TestArguments(*Copy).Contains(TEXT("?listen")));
    return !HasAnyErrors();
}
#endif
}

namespace CampaignAuthor
{
const FName CampaignTab(TEXT("RTSCampaignAuthoring"));
const FString CampaignRoot(TEXT("/Game/Campaigns/"));

FString CheckId(const FString& Id,const URTSCampaignDefinition* Current)
{
    if (!rts::missionName(TCHAR_TO_UTF8(*Id))) return TEXT("Use 1–64 ASCII letters, digits or underscores, starting with a letter.");
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    Registry.ScanPathsSynchronous({TEXT("/Game/Campaigns")});
    TArray<FAssetData> Entries;
    Registry.GetAssetsByPath(TEXT("/Game/Campaigns"),Entries,true);
    for (const auto& Entry:Entries)
    {
        if (Entry.AssetClassPath!=URTSCampaignDefinition::StaticClass()->GetClassPathName()) continue;
        const auto* Other=Cast<URTSCampaignDefinition>(Entry.GetAsset());
        if (!Other) return TEXT("Cannot read ")+Entry.PackageName.ToString();
        if (Other!=Current && Other->CampaignId.Equals(Id,ESearchCase::IgnoreCase))
            return TEXT("Campaign ID already used by ")+Entry.PackageName.ToString();
    }
    return {};
}

URTSCampaignDefinition* CreateDraft(const FString& Id,const URTSCampaignDefinition* Source,FString& Error)
{
    Error=CheckId(Id,nullptr);
    if (!Error.IsEmpty()) return nullptr;
    const FString Path=CampaignRoot+Id;
    if (!FPackageName::IsValidLongPackageName(Path) || FPackageName::DoesPackageExist(Path) || FindPackage(nullptr,*Path))
    {
        Error=TEXT("Package unavailable. Choose a new ID.");
        return nullptr;
    }
    UPackage* Package=CreatePackage(*Path);
    auto* Asset=Source ? DuplicateObject<URTSCampaignDefinition>(Source,Package,*Id) :
        NewObject<URTSCampaignDefinition>(Package,*Id,RF_Public|RF_Standalone|RF_Transactional);
    Asset->SetFlags(RF_Public|RF_Standalone|RF_Transactional);
    Asset->CampaignId=Id;
    Asset->DisplayName=FText::FromString(Id);
    if (!Source)
    {
        Asset->SchemaVersion=2;
        Asset->StartingMission=TEXT("FinalStand");
        Asset->Missions.Add(Asset->StartingMission);
    }
    FAssetRegistryModule::AssetCreated(Asset);
    Asset->MarkPackageDirty();
    return Asset;
}

FString CheckCampaign(const URTSCampaignDefinition& Asset,int32& Humans)
{
    Humans=0;
    if (!Asset.GetOutermost()->GetName().StartsWith(CampaignRoot)) return TEXT("Save under /Game/Campaigns.");
    const FString Error=CheckId(Asset.CampaignId,&Asset);
    if (!Error.IsEmpty()) return Error;
    rts::CampaignRuntime Run;
    const FString Problem=Asset.BuildRuntime(Run);
    if (!Problem.IsEmpty()) return Problem;
    Humans=static_cast<int32>(Run.definition().seats.size());
    return {};
}

FString Preview(const URTSCampaignDefinition& Asset,int32 Humans)
{
    FString Text=FString::Printf(TEXT("%s  |  revision %d  |  %d player(s)  |  %s\nCarry limits: %d Metal, %d Energy"),
        *Asset.CampaignId,Asset.ProgressRevision,Humans,Humans>1 ? TEXT("Listen server") : TEXT("Standalone"),
        Asset.MetalCarryLimit,Asset.EnergyCarryLimit);
    for (int32 I=0;I<Asset.Missions.Num();++I)
    {
        const FString& Id=Asset.Missions[I];
        Text+=FString::Printf(TEXT("\n\n%d. %s%s"),I+1,*Id,I==0 ? TEXT(" (entry)") : TEXT(""));
        for (const auto& B:Asset.Briefings)
            if (Id.Equals(B.Mission,ESearchCase::IgnoreCase))
                Text+=TEXT("\n    ")+B.Title+TEXT(" — ")+B.Orders+TEXT("\n    Victory: ")+B.Victory+
                    TEXT("\n    Defeat: ")+B.Defeat+TEXT("\n    Draw: ")+B.Draw;
        for (const auto& C:Asset.OpeningCameras)
        {
            if (!Id.Equals(C.Mission,ESearchCase::IgnoreCase)) continue;
            double Duration=C.Seconds;
            for (const auto& Shot:C.FollowUpShots) Duration+=Shot.Seconds;
            Text+=FString::Printf(TEXT("\n    %s opening: %d shot(s), %.2fs"),
                C.bSharedPlayback ? TEXT("Shared") : TEXT("Local"),1+C.FollowUpShots.Num(),Duration);
            if (!C.LevelSequenceId.IsEmpty()) Text+=TEXT(" / Sequence: ")+C.LevelSequenceId;
            for (const auto& Cue:C.Dialogue)
                Text+=FString::Printf(TEXT("\n    %.2f–%.2fs  %s: %s"),Cue.StartSeconds,Cue.EndSeconds,*Cue.Speaker,*Cue.Line);
        }
        bool HasRoute=false;
        if (Asset.SchemaVersion==1 && Asset.Missions.IsValidIndex(I+1))
        {
            Text+=TEXT("\n    Victory → ")+Asset.Missions[I+1];
            HasRoute=true;
        }
        for (const auto& L:Asset.Links)
        {
            if (!Id.Equals(L.SourceMission,ESearchCase::IgnoreCase)) continue;
            Text+=TEXT("\n    ")+L.OutcomeRule;
            if (!L.ChoiceId.IsEmpty()) Text+=TEXT(" / ")+L.ChoiceId+TEXT(" (")+L.ChoiceLabel+TEXT(")");
            Text+=TEXT(" → ")+L.TargetMission;
            HasRoute=true;
        }
        if (!HasRoute) Text+=TEXT("\n    End of route");
    }
    return Text;
}

FString TestArguments(const URTSCampaignDefinition& Asset,int32 Humans)
{
    return FString::Printf(TEXT("\"%s\" \"/Engine/Maps/Entry%s\" -game -windowed -ResX=1600 -ResY=900 -RTSCampaign=%s"),
        *FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()),Humans>1 ? TEXT("?listen") : TEXT(""),*Asset.CampaignId);
}

class SCampaignAuthor : public RTSWorkspace::SPanel
{
    TStrongObjectPtr<URTSCampaignDefinition> Draft;
    TSharedPtr<IDetailsView> Details;
    TSharedPtr<SEditableTextBox> NewId;
    TSharedPtr<STextBlock> Feedback;

    FReply Report(const FString& Text)
    {
        Feedback->SetText(FText::FromString(Text));
        return FReply::Handled();
    }

    void Select(URTSCampaignDefinition* Asset)
    {
        Draft.Reset(Asset);
        Details->SetObject(Asset);
        Report(Asset ? TEXT("Editing ")+Asset->GetPathName() : TEXT("Select a campaign or enter a new ID."));
    }

    FReply Create(bool Copy)
    {
        if (Copy && !Draft.IsValid()) return Report(TEXT("Select a campaign to copy."));
        FString Error;
        auto* Asset=CreateDraft(NewId->GetText().ToString().TrimStartAndEnd(),Copy ? Draft.Get() : nullptr,Error);
        if (!Asset) return Report(Error);
        Select(Asset);
        NewId->SetText(FText::GetEmpty());
        return Report(TEXT("New unsaved campaign: ")+Asset->CampaignId);
    }

    FReply Check(bool Save,bool Launch)
    {
        if (!Draft.IsValid()) return Report(TEXT("Select a campaign first."));
        int32 Humans=0;
        const FString Error=CheckCampaign(*Draft.Get(),Humans);
        if (!Error.IsEmpty()) return Report(Error);
        if (Launch)
        {
            const FString Problem=RTSWorkspace::CheckSavedDependencies(Draft.Get());
            if (!Problem.IsEmpty()) return Report(Problem);
        }
        if (!Save) return Report(Preview(*Draft.Get(),Humans));
        UPackage* Package=Draft->GetOutermost();
        if (!UEditorLoadingAndSavingUtils::SavePackages({Package},true) || Package->IsDirty())
            return Report(TEXT("Campaign save cancelled or failed."));
        if (!Launch) return Report(TEXT("Saved ")+Draft->CampaignId);
        const FString Args=TestArguments(*Draft.Get(),Humans);
        auto Handle=LaunchGame(Args);
        if (!Handle.IsValid()) return Report(TEXT("Saved, but the test game could not start."));
        FPlatformProcess::CloseProc(Handle);
        return Report(TEXT("Started test game for ")+Draft->CampaignId);
    }

public:
    UObject* Current() const override { return Draft.Get(); }
    void Open(UObject* Asset) override { Select(Cast<URTSCampaignDefinition>(Asset)); }

    SLATE_BEGIN_ARGS(SCampaignAuthor) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&)
    {
        auto& Properties=FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
        FDetailsViewArgs Args;
        Args.NameAreaSettings=FDetailsViewArgs::HideNameArea;
        Details=Properties.CreateDetailView(Args);
        auto Tools=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,5));
        auto Button=[&](const TCHAR* Text,TFunction<FReply()> Click)
        {
            Tools->AddSlot()[SNew(SButton).Text(FText::FromString(Text)).OnClicked_Lambda(MoveTemp(Click))];
        };
        Button(TEXT("Validate & Preview"),[this]{return Check(false,false);});
        Button(TEXT("Save"),[this]{return Check(true,false);});
        Button(TEXT("Save & Test"),[this]{return Check(true,true);});
        ChildSlot.Padding(10)
        [
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,3)
            [
                SNew(SObjectPropertyEntryBox).AllowedClass(URTSCampaignDefinition::StaticClass())
                .ObjectPath_Lambda([this](){return Draft.IsValid() ? Draft->GetPathName() : FString();})
                .OnObjectChanged_Lambda([this](const FAssetData& Data){Select(Cast<URTSCampaignDefinition>(Data.GetAsset()));})
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,3)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot()[SAssignNew(NewId,SEditableTextBox).HintText(FText::FromString(TEXT("New campaign ID")))]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("New"))).OnClicked(this,&SCampaignAuthor::Create,false)]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Duplicate"))).OnClicked(this,&SCampaignAuthor::Create,true)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5)[Tools]
            +SVerticalBox::Slot().FillHeight(2)[Details.ToSharedRef()]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,6)
            [SNew(SScrollBox)+SScrollBox::Slot()[SAssignNew(Feedback,STextBlock).AutoWrapText(true)
                .Text(FText::FromString(TEXT("Choose a campaign or enter a new ID.")))]]
        ];
        Details->OnFinishedChangingProperties().AddLambda([this](const FPropertyChangedEvent&){
            Report(TEXT("Draft changed. Validate & Preview to refresh."));
        });
    }
};

#if WITH_DEV_AUTOMATION_TESTS
bool SaveExample(const FString& Id,bool Shared)
{
    const FString Path=CampaignRoot+Id;
    if (FPackageName::DoesPackageExist(Path)) return true;
    FString Error;
    auto* Asset=CreateDraft(Id,nullptr,Error);
    if (!Asset) return false;
    Asset->StartingMission=Shared ? TEXT("LastScout") : TEXT("FinalStand");
    Asset->Missions={Asset->StartingMission,Shared ? TEXT("CrossingGuard") : TEXT("IndustrialExpansion")};
    Asset->Description=FText::FromString(Shared ? TEXT("Escort the patrol to the river.") : TEXT("Open the road to the factory."));
    Asset->Links.Add({Asset->StartingMission,Shared ? TEXT("EastLost") : TEXT("Captured"),Asset->Missions[1]});
    if (!Shared)
    {
        Asset->Missions.Add(TEXT("HoldTheLine"));
        Asset->Links.Add({Asset->StartingMission,TEXT("Timeout"),TEXT("HoldTheLine")});
    }
    auto& Camera=Asset->OpeningCameras.AddDefaulted_GetRef();
    Camera.Mission=Asset->StartingMission;
    Camera.bSharedPlayback=Shared;
    Camera.Dialogue.Add({0.,3.,TEXT("Command"),Shared ? TEXT("Keep the patrol together.") : TEXT("Secure the crossing before the convoy arrives.")});
    int32 Humans;
    Error=CheckCampaign(*Asset,Humans);
    if (!Error.IsEmpty())
    {
        UE_LOG(LogTemp,Error,TEXT("Campaign example: %s"),*Error);
        return false;
    }
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Asset->GetOutermost(),Asset,*File,Args);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSCampaignAuthorTest,"RTS.Foundation.CampaignAuthoring",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSCampaignAuthorTest::RunTest(const FString& Parameters)
{
    auto Tabs=FGlobalTabmanager::Get();
    if (!IsRunningCommandlet() && FApp::IsUnattended() && !Tabs->FindExistingLiveTab(FTabId(CampaignTab)))
    {
        auto Tab=Tabs->TryInvokeTab(FTabId(CampaignTab));
        if (!TestTrue(TEXT("Campaign editor opens"),Tab.IsValid())) return false;
        Tab->RequestCloseTab();
    }
    for (bool Shared:{false,true})
    {
        const FString Id=Shared ? TEXT("RiverPatrol") : TEXT("ConvoyRoad");
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSGenerateCampaignDrafts")) &&
            !TestTrue(TEXT("Save example"),SaveExample(Id,Shared))) return false;
        auto* Asset=LoadObject<URTSCampaignDefinition>(nullptr,*(CampaignRoot+Id+TEXT(".")+Id));
        if (!TestNotNull(TEXT("Saved campaign"),Asset)) return false;
        int32 Humans;
        if (!TestEqual(TEXT("Valid draft"),CheckCampaign(*Asset,Humans),FString())) return false;
        TestEqual(TEXT("Seat count"),Humans,Shared ? 2 : 1);
        TestFalse(TEXT("ID collision"),CheckId(Id.ToLower(),nullptr).IsEmpty());
        const FString Summary=Preview(*Asset,Humans);
        TestTrue(TEXT("Routes and timed captions"),Summary.Contains(Shared ? TEXT("EastLost → CrossingGuard") :
            TEXT("Timeout → HoldTheLine")) && Summary.Contains(TEXT("Command:")));
        TestEqual(TEXT("Listen mode"),TestArguments(*Asset,Humans).Contains(TEXT("?listen")),Shared);
        TestTrue(TEXT("Campaign argument"),TestArguments(*Asset,Humans).EndsWith(TEXT("-RTSCampaign=")+Id));
        if (Shared) continue;
        auto* Copy=DuplicateObject<URTSCampaignDefinition>(Asset,GetTransientPackage());
        if (!TestTrue(TEXT("Branch exists"),Copy->Links.Num()==2)) return false;
        Copy->Links[0].OutcomeRule=TEXT("UnknownRule");
        rts::CampaignRuntime Run;
        TestTrue(TEXT("Reject bad rule"),Copy->BuildRuntime(Run).Contains(TEXT("Unknown outcome rule")));
        TestEqual(TEXT("Source intact"),Asset->Links[0].OutcomeRule,FString(TEXT("Captured")));
        Copy->Missions[1]=TEXT("MissingMission");
        Copy->Links[0]=Asset->Links[0];
        TestTrue(TEXT("Reject missing mission"),Copy->BuildRuntime(Run).Contains(TEXT("Unknown mission ID")));
        if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("RTSAuthorLaunchSmoke")))
        {
            const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("CampaignLaunch"));
            IFileManager::Get().MakeDirectory(*Folder,true);
            const FString Log=Folder/TEXT("game.log");
            auto Handle=LaunchGame(TestArguments(*Asset,Humans)+FString::Printf(
                TEXT(" -NullRHI -NoSound -NoSplash -NoP4 -Unattended -NoAutoConnect -seconds=8 \"-ExecCmds=RTSCampaignValidate ConvoyRoad\" \"-UserDir=%s\" \"-abslog=%s\""),
                *Folder,*Log));
            if (!TestTrue(TEXT("Launch test process"),Handle.IsValid())) return false;
            const bool Exited=FPlatformProcess::WaitForProcWithTimeout(Handle,90.,.1);
            int32 Code=-1;
            if (Exited) FPlatformProcess::GetProcReturnCode(Handle,&Code);
            FPlatformProcess::CloseProc(Handle);
            FString Output;
            TestTrue(TEXT("Test game loads selected asset"),Exited && Code==0 &&
                FFileHelper::LoadFileToString(Output,*Log) && Output.Contains(TEXT("Campaign id=ConvoyRoad state=Active")) &&
                Output.Contains(TEXT("Campaign validation passed: ConvoyRoad")));
        }
    }
    TestFalse(TEXT("Reject paths"),CheckId(TEXT("../Bad"),nullptr).IsEmpty());
    return true;
}
#endif

}

namespace StrategyAuthor
{
const FName StrategyTab(TEXT("RTSStrategyAuthoring"));
const FString StrategyRoot(TEXT("/Game/Strategies/"));

FString CheckId(const FString& Id,const URTSStrategyDefinition* Current)
{
    if (!rts::missionName(TCHAR_TO_UTF8(*Id))) return TEXT("Use 1–64 ASCII letters, digits or underscores, starting with a letter.");
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    Registry.ScanPathsSynchronous({TEXT("/Game/Strategies")});
    TArray<FAssetData> Entries;
    Registry.GetAssetsByPath(TEXT("/Game/Strategies"),Entries,true);
    for (const auto& Entry:Entries)
    {
        if (Entry.AssetClassPath!=URTSStrategyDefinition::StaticClass()->GetClassPathName()) continue;
        const auto* Other=Cast<URTSStrategyDefinition>(Entry.GetAsset());
        if (!Other) return TEXT("Cannot read ")+Entry.PackageName.ToString();
        if (Other!=Current && Other->StrategyId.Equals(Id,ESearchCase::IgnoreCase))
            return TEXT("Strategy ID already used by ")+Entry.PackageName.ToString();
    }
    return {};
}

URTSStrategyDefinition* CreateDraft(const FString& Id,const URTSStrategyDefinition* Source,FString& Error)
{
    Error=CheckId(Id,nullptr);
    if (!Error.IsEmpty()) return nullptr;
    const FString Path=StrategyRoot+Id;
    if (!FPackageName::IsValidLongPackageName(Path) || FPackageName::DoesPackageExist(Path) || FindPackage(nullptr,*Path))
    {
        Error=TEXT("Package unavailable. Choose a new ID.");
        return nullptr;
    }
    UPackage* Package=CreatePackage(*Path);
    auto* Asset=Source ? DuplicateObject<URTSStrategyDefinition>(Source,Package,*Id) :
        NewObject<URTSStrategyDefinition>(Package,*Id,RF_Public|RF_Standalone|RF_Transactional);
    Asset->SetFlags(RF_Public|RF_Standalone|RF_Transactional);
    Asset->StrategyId=Id;
    FAssetRegistryModule::AssetCreated(Asset);
    Asset->MarkPackageDirty();
    return Asset;
}

FString CheckStrategy(const URTSStrategyDefinition& Asset,TArray<FString>& Summary)
{
    if (!Asset.GetOutermost()->GetName().StartsWith(StrategyRoot)) return TEXT("Save under /Game/Strategies.");
    const FString Error=CheckId(Asset.StrategyId,&Asset);
    return Error.IsEmpty() ? Asset.ValidateStrategy(Summary) : Error;
}

FString TestArguments(const URTSStrategyDefinition& Asset,bool Host)
{
    return FString::Printf(TEXT("\"%s\" \"/Engine/Maps/Entry%s\" -game -windowed -ResX=1600 -ResY=900 %s -RTSStrategy=%s"),
        *FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()),Host ? TEXT("?listen") : TEXT(""),
        Host ? TEXT("-RTSReference") : TEXT("-RTSPractice"),*Asset.StrategyId);
}

class SStrategyAuthor : public RTSWorkspace::SPanel
{
    TStrongObjectPtr<URTSStrategyDefinition> Draft;
    TSharedPtr<IDetailsView> Details;
    TSharedPtr<SEditableTextBox> NewId;
    TSharedPtr<STextBlock> Feedback;

    FReply Report(const FString& Text)
    {
        Feedback->SetText(FText::FromString(Text));
        return FReply::Handled();
    }

    void Select(URTSStrategyDefinition* Asset)
    {
        Draft.Reset(Asset);
        Details->SetObject(Asset);
        Report(Asset ? TEXT("Editing ")+Asset->GetPathName() : TEXT("Select a strategy or enter a new ID."));
    }

    FReply Create(bool Copy)
    {
        if (Copy && !Draft.IsValid()) return Report(TEXT("Select a strategy to copy."));
        FString Error;
        auto* Asset=CreateDraft(NewId->GetText().ToString().TrimStartAndEnd(),Copy ? Draft.Get() : nullptr,Error);
        if (!Asset) return Report(Error);
        Select(Asset);
        NewId->SetText(FText::GetEmpty());
        return Report(TEXT("New unsaved strategy: ")+Asset->StrategyId);
    }

    FReply Check(bool Save,bool Launch,bool Host=false)
    {
        if (!Draft.IsValid()) return Report(TEXT("Select a strategy first."));
        TArray<FString> Summary;
        const FString Error=CheckStrategy(*Draft.Get(),Summary);
        if (!Error.IsEmpty()) return Report(Error);
        if (Launch)
        {
            const FString Problem=RTSWorkspace::CheckSavedDependencies(Draft.Get());
            if (!Problem.IsEmpty()) return Report(Problem);
        }
        if (!Save) return Report(FString::Join(Summary,TEXT("\n")));
        UPackage* Package=Draft->GetOutermost();
        if (!UEditorLoadingAndSavingUtils::SavePackages({Package},true) || Package->IsDirty())
            return Report(TEXT("Strategy save cancelled or failed."));
        if (!Launch) return Report(TEXT("Saved ")+Draft->StrategyId);
        const FString Args=TestArguments(*Draft.Get(),Host);
        auto Handle=LaunchGame(Args);
        if (!Handle.IsValid()) return Report(TEXT("Saved, but the test game could not start."));
        FPlatformProcess::CloseProc(Handle);
        return Report(TEXT("Started test game for ")+Draft->StrategyId);
    }

public:
    UObject* Current() const override { return Draft.Get(); }
    void Open(UObject* Asset) override { Select(Cast<URTSStrategyDefinition>(Asset)); }

    SLATE_BEGIN_ARGS(SStrategyAuthor) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&)
    {
        auto& Properties=FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
        FDetailsViewArgs Args;
        Args.NameAreaSettings=FDetailsViewArgs::HideNameArea;
        Details=Properties.CreateDetailView(Args);
        auto Tools=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,5));
        auto Button=[&](const TCHAR* Text,TFunction<FReply()> Click)
        {
            Tools->AddSlot()[SNew(SButton).Text(FText::FromString(Text)).OnClicked_Lambda(MoveTemp(Click))];
        };
        Button(TEXT("Validate & Preview"),[this]{return Check(false,false);});
        Button(TEXT("Save"),[this]{return Check(true,false);});
        Button(TEXT("Save & Test"),[this]{return Check(true,true);});
        Button(TEXT("Save & Host"),[this]{return Check(true,true,true);});
        ChildSlot.Padding(10)
        [
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,3)
            [
                SNew(SObjectPropertyEntryBox).AllowedClass(URTSStrategyDefinition::StaticClass())
                .ObjectPath_Lambda([this](){return Draft.IsValid() ? Draft->GetPathName() : FString();})
                .OnObjectChanged_Lambda([this](const FAssetData& Data){Select(Cast<URTSStrategyDefinition>(Data.GetAsset()));})
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,3)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot()[SAssignNew(NewId,SEditableTextBox).HintText(FText::FromString(TEXT("New strategy ID")))]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("New"))).OnClicked(this,&SStrategyAuthor::Create,false)]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Duplicate"))).OnClicked(this,&SStrategyAuthor::Create,true)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5)[Tools]
            +SVerticalBox::Slot().FillHeight(2)[Details.ToSharedRef()]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,6)
            [SNew(SScrollBox)+SScrollBox::Slot()[SAssignNew(Feedback,STextBlock).AutoWrapText(true)
                .Text(FText::FromString(TEXT("Choose a strategy or enter a new ID.")))]]
        ];
        Details->OnFinishedChangingProperties().AddLambda([this](const FPropertyChangedEvent&){
            Report(TEXT("Draft changed. Validate & Preview to refresh."));
        });
    }
};

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSStrategyAuthorTest,"RTS.Foundation.StrategyAuthoring",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSStrategyAuthorTest::RunTest(const FString&)
{
    auto Tabs=FGlobalTabmanager::Get();
    if (!IsRunningCommandlet() && FApp::IsUnattended() && !Tabs->FindExistingLiveTab(FTabId(StrategyTab)))
    {
        auto Tab=Tabs->TryInvokeTab(FTabId(StrategyTab));
        if (!TestTrue(TEXT("Strategy tab opens"),Tab.IsValid())) return false;
        Tab->RequestCloseTab();
    }
    auto* Asset=LoadObject<URTSStrategyDefinition>(nullptr,TEXT("/Game/Strategies/BastionWatch.BastionWatch"));
    TArray<FString> Lines;
    if (!Asset || !CheckStrategy(*Asset,Lines).IsEmpty()) return false;
    TestTrue(TEXT("Practice launch"),TestArguments(*Asset,false).EndsWith(TEXT("-RTSPractice -RTSStrategy=BastionWatch")));
    TestTrue(TEXT("Listen launch"),TestArguments(*Asset,true).Contains(TEXT("?listen")));
    auto* Copy=DuplicateObject<URTSStrategyDefinition>(Asset,GetTransientPackage());
    TestFalse(TEXT("Duplicate ID"),Copy->ValidateStrategy(Lines).IsEmpty());
    Copy->StrategyId=TEXT("TemporaryDraft614");
    TestTrue(TEXT("Independent draft"),Copy->ValidateStrategy(Lines).IsEmpty());
    Copy->EastAIProfile=TEXT("MissingAI614");
    TestFalse(TEXT("Invalid AI"),Copy->ValidateStrategy(Lines).IsEmpty());
    Copy->EastAIProfile.Reset();
    Copy->GameModeId=TEXT("KingOfTheHill");
    TestFalse(TEXT("Missing ridge"),Copy->ValidateStrategy(Lines).IsEmpty());
    return true;
}
#endif
}

FProcHandle RTSWorkspace::LaunchPreview(const FString& Args)
{
    return LaunchGame(Args);
}

FString RTSWorkspace::ValidateDefinition(UObject* Asset)
{
    if (auto* Preview=Cast<URTSPreviewDefinition>(Asset)) return Preview->ValidatePreview();
    if (auto* Terrain=Cast<URTSTerrainDefinition>(Asset)) return Terrain->ValidateTerrain();
    if (auto* Environment=Cast<URTSWorldDefinition>(Asset)) return Environment->ValidateWorld();
    if (auto* Layout=Cast<URTSMapDefinition>(Asset)) return Layout->ValidateMap();
    if (auto* Hud=Cast<URTSHUDDefinition>(Asset)) return Hud->ValidateHUD();
    if (auto* Room=Cast<URTSMultiplayerDefinition>(Asset)) return Room->ValidateRoom();
    if (auto* Preset=Cast<URTSSettingsDefinition>(Asset)) return Preset->ValidateSettings();
    if (auto* Tactical=Cast<URTSTacticalMapDefinition>(Asset)) return Tactical->ValidateMap();
    if (auto* Menu=Cast<URTSFrontEndDefinition>(Asset))
    {
        TArray<FRTSMenuGame> Games;
        return Menu->Collect(Games);
    }
    if (auto* Sound=Cast<URTSAudioDefinition>(Asset)) return Sound->ValidateAudio();
    if (auto* Effect=Cast<URTSEffectDefinition>(Asset)) return Effect->ValidateEffect();
    if (auto* Motion=Cast<URTSAnimationProfile>(Asset)) return Motion->ValidateAnimation();
    if (auto* Part=Cast<URTSCapabilityDefinition>(Asset)) return Part->ValidateCapability();
    if (auto* Catalog=Cast<URTSEntityCatalog>(Asset)) return Catalog->ValidateCatalog();
    if (auto* Type=Cast<URTSCatalogEntity>(Asset)) return Type->ValidateEntity();
    if (auto* Library=Cast<URTSAssetLibrary>(Asset)) return Library->ValidateLibrary();
    if (auto* Theme=Cast<URTSThemeDefinition>(Asset))
    {
        const URTSAssetLibrary* Library=nullptr;
        return Theme->ResolveLibrary(Library);
    }
    if (auto* Manifest=Cast<URTSGameManifest>(Asset)) return Manifest->ValidateManifest();
    if (auto* Game=Cast<URTSGameDefinition>(Asset)) return Game->ValidateGame();
    if (auto* Mission=Cast<URTSMissionDefinition>(Asset)) return ValidateDraft(*Mission);
    if (auto* Campaign=Cast<URTSCampaignDefinition>(Asset))
    {
        int32 Humans=0;
        return CampaignAuthor::CheckCampaign(*Campaign,Humans);
    }
    if (auto* Strategy=Cast<URTSStrategyDefinition>(Asset))
    {
        TArray<FString> Lines;
        return StrategyAuthor::CheckStrategy(*Strategy,Lines);
    }
    if (auto* AI=Cast<URTSAIProfileDefinition>(Asset))
        if (!AI->IsValidProfile()) return TEXT("Invalid AI profile");
    if (auto* Mode=Cast<URTSGameModeDefinition>(Asset))
        if (!Mode->IsValidMode()) return TEXT("Invalid game mode");
    return {};
}

class FRTSCoreEditorModule : public IModuleInterface
{
public:
    void StartupModule() override
    {
        // Commandlets are discovered before PostEngineInit. Keep Slate registration late.
        if (!GIsEditor || IsRunningCommandlet()) return;
        if (GEngine) RegisterTabs();
        else FCoreDelegates::GetOnPostEngineInit().AddRaw(this,&FRTSCoreEditorModule::RegisterTabs);
    }
    void RegisterTabs()
    {
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(WorkspaceTab,FOnSpawnTab::CreateLambda(
            [](const FSpawnTabArgs&){return SNew(SDockTab).TabRole(ETabRole::NomadTab)
                [RTSWorkspace::Create(SNew(SMissionAuthor),SNew(CampaignAuthor::SCampaignAuthor),SNew(StrategyAuthor::SStrategyAuthor))];}))
            .SetDisplayName(NSLOCTEXT("RTS","Workspace","RTS Workspace"))
            .SetGroup(WorkspaceMenu::GetMenuStructure().GetLevelEditorCategory());
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(StrategyAuthor::StrategyTab,FOnSpawnTab::CreateLambda(
            [](const FSpawnTabArgs&){return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(StrategyAuthor::SStrategyAuthor)];}))
            .SetDisplayName(NSLOCTEXT("RTS","StrategyAuthoring","RTS Strategy Authoring"))
            .SetGroup(WorkspaceMenu::GetMenuStructure().GetLevelEditorCategory());
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(CampaignAuthor::CampaignTab,FOnSpawnTab::CreateLambda(
            [](const FSpawnTabArgs&){return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(CampaignAuthor::SCampaignAuthor)];}))
            .SetDisplayName(NSLOCTEXT("RTS","CampaignAuthoring","RTS Campaign Authoring"))
            .SetGroup(WorkspaceMenu::GetMenuStructure().GetLevelEditorCategory());
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(AuthorTab,FOnSpawnTab::CreateLambda(
            [](const FSpawnTabArgs&){return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SMissionAuthor)];}))
            .SetDisplayName(NSLOCTEXT("RTS","Authoring","RTS Mission Authoring"))
            .SetGroup(WorkspaceMenu::GetMenuStructure().GetLevelEditorCategory());
    }
    void ShutdownModule() override
    {
        FCoreDelegates::GetOnPostEngineInit().RemoveAll(this);
        if (GIsEditor && !IsRunningCommandlet() && FSlateApplication::IsInitialized())
        {
            FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(WorkspaceTab);
            FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(StrategyAuthor::StrategyTab);
            FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(CampaignAuthor::CampaignTab);
            FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(AuthorTab);
        }
    }
};

IMPLEMENT_MODULE(FRTSCoreEditorModule,RTSCoreEditor)
