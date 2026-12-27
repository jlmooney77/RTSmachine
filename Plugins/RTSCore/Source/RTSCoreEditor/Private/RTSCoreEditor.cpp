#include "CoreMinimal.h"
#include "RTSMissionDefinition.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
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

class SMissionAuthor : public SCompoundWidget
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

class FRTSCoreEditorModule : public IModuleInterface
{
public:
    void StartupModule() override
    {
        if (!GIsEditor || IsRunningCommandlet()) return;
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(AuthorTab,FOnSpawnTab::CreateLambda(
            [](const FSpawnTabArgs&){return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SMissionAuthor)];}))
            .SetDisplayName(NSLOCTEXT("RTS","Authoring","RTS Mission Authoring"))
            .SetGroup(WorkspaceMenu::GetMenuStructure().GetLevelEditorCategory());
    }
    void ShutdownModule() override
    {
        if (GIsEditor && !IsRunningCommandlet() && FSlateApplication::IsInitialized())
            FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(AuthorTab);
    }
};

IMPLEMENT_MODULE(FRTSCoreEditorModule,RTSCoreEditor)
