#include "RTSFrontEndDefinition.h"
#include "RTSMatch.h"
#include "RTSGameEngine.h"
#include "RTSMultiplayerDefinition.h"
#include "RTSEndpoint.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "RTSWorldDefinition.h"
#include "Engine/GameViewportClient.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"

namespace RTSFrontEnd
{
const FLinearColor Navy(.008f,.016f,.036f);
const FLinearColor Panel(.021f,.041f,.076f);
const FLinearColor Tile(.043f,.082f,.132f);
const FLinearColor Soft(.60f,.74f,.86f);
const FLinearColor Mint(.12f,.85f,.68f);

const FButtonStyle* ButtonStyle()
{
    // Apply the definition's tint directly, independent of editor theme colors.
    static const FButtonStyle Style=FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor::White,5.f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(1.45f,1.45f,1.45f),5.f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(.78f,.78f,.78f),5.f));
    return &Style;
}

TSharedRef<SWidget> Label(const FString& Value,int32 Size,FLinearColor Color,bool Bold=false)
{
    return SNew(STextBlock).Text(FText::FromString(Value))
        .Font(FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular",Size))
        .ColorAndOpacity(Color).OverflowPolicy(ETextOverflowPolicy::Ellipsis);
}

TSharedRef<SWidget> Surface(FLinearColor Color,float Padding,TSharedRef<SWidget> Content)
{
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(Color).Padding(Padding)[Content];
}

TSharedRef<SWidget> Scaled(TSharedRef<SWidget> Content)
{
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
        [ SNew(SBox).WidthOverride(1080).HeightOverride(620)[Content] ];
}

void Focus(APlayerController& PC,TSharedRef<SWidget> Widget)
{
    PC.bShowMouseCursor=true;
    PC.SetInputMode(FInputModeUIOnly().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetWidgetToFocus(Widget));
    FSlateApplication::Get().SetAllUserFocus(Widget);
}

enum class Action { Previous,Next,Left,Right,Play,Back,Confirm,Pick,Network,Host,Join,Watch,Retry };
class SLibrary final : public SCompoundWidget
{
    TWeakObjectPtr<APlayerController> Player;
    TArray<FRTSMenuGame> Games;
    int32 Game=0,Entry=0;
    FString MenuId,Heading,Problem;
    FLinearColor Accent=Mint;
    bool bQuit=false,bTravel=false;
    static constexpr int32 PageSize=6;

    TSharedRef<SWidget> Button(const FString& Text,Action Command,bool Selected=false,int32 Index=0)
    {
        return SNew(SButton).ButtonStyle(RTSFrontEnd::ButtonStyle()).IsFocusable(false).ContentPadding(FMargin(14,9))
            .IsEnabled((Command!=Action::Left && Command!=Action::Right) || Games[Game].Entries.Num()>1)
            .ButtonColorAndOpacity(Selected ? Accent : Tile)
            .HAlign(Command==Action::Pick ? HAlign_Left : HAlign_Center)
            .VAlign(VAlign_Center).OnClicked(this,&SLibrary::Invoke,Command,Index)
            [Label(Text,14,Selected ? Navy : FLinearColor::White,true)];
    }

    bool bNetwork=false;
    TArray<FString> Rooms;
    int32 RoomIndex=0;
    FString Address,Port;

    TSharedRef<SWidget> NetworkContent()
    {
        const auto* Room=Rooms.IsValidIndex(RoomIndex)?URTSMultiplayerDefinition::Resolve(Rooms[RoomIndex]):nullptr;
        const auto* Engine=Cast<URTSGameEngine>(GEngine);
        auto Field=[this](bool HostAddress)
        {
            return SNew(SEditableTextBox)
                .Font(FCoreStyle::GetDefaultFontStyle("Regular",17))
                .Text(FText::FromString(HostAddress?Address:Port))
                .IsReadOnly(bTravel)
                .SelectAllTextWhenFocused(true)
                .OnTextChanged_Lambda([this,HostAddress](const FText& Value)
                {
                    (HostAddress?Address:Port)=Value.ToString();
                });
        };
        auto HostBox=SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Label(TEXT("HOST   /   1 vs 1"),14,Accent,true)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,24,0,12)[Label(Room?Room->Title.ToString():TEXT("Preset unavailable"),22,FLinearColor::White,true)]
            +SVerticalBox::Slot().AutoHeight()[Label(Room?FString::Printf(TEXT("%s    /    Fog %s    /    Observers %s"),
                Room->bDivide?TEXT("Divide"):TEXT("Open field"),Room->bFog?TEXT("on"):TEXT("off"),Room->bObservers?TEXT("on"):TEXT("off")):TEXT("Check installed content"),13,Soft)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,20)[Button(TEXT("Change setup    >"),Action::Next)]
            +SVerticalBox::Slot().FillHeight(1)[Label(TEXT("Share your LAN IPv4 address and game port."),12,Soft)]
            +SVerticalBox::Slot().AutoHeight()[Button(TEXT("Host lobby    H"),Action::Host,true)];
        auto JoinBox=SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Label(TEXT("CONNECT   /   DIRECT IP"),14,Accent,true)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,24,0,10)[Label(TEXT("Host IPv4 address"),14,Soft)]
            +SVerticalBox::Slot().AutoHeight()[Field(true)]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,16)[Label(TEXT("Returning guests may receive an observer seat."),12,Soft)]
            +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                +SHorizontalBox::Slot().Padding(0,0,6,0)[Button(TEXT("Join    J"),Action::Join,true)]
                +SHorizontalBox::Slot().Padding(6,0,0,0)[Button(TEXT("Observe    O"),Action::Watch)]];
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,16)
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(TEXT("Game port   "),14,Soft,true)]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(110)[Field(false)]]
                +SHorizontalBox::Slot().Padding(20,0).VAlign(VAlign_Center)
                    [Label(Problem.IsEmpty()?TEXT("Use matching builds on the same network."):Problem,13,Problem.IsEmpty()?Soft:FLinearColor(1,.6f,.25f),true)]
                +SHorizontalBox::Slot().AutoWidth()[Engine && Engine->bRetry?Button(TEXT("Retry    R"),Action::Retry):SNullWidget::NullWidget]]
            +SVerticalBox::Slot().FillHeight(1)[SNew(SHorizontalBox)
                +SHorizontalBox::Slot().Padding(0,0,10,0)[Surface(Panel,24,HostBox)]
                +SHorizontalBox::Slot().Padding(10,0,0,0)[Surface(Panel,24,JoinBox)]];
    }

    void NetworkAction(APlayerController& PC,Action Command)
    {
        auto* Engine=Cast<URTSGameEngine>(GEngine);
        if (!Engine) { Problem=TEXT("Launch a standalone game."); return; }
        if (Command==Action::Back) { bNetwork=false; Problem.Reset(); return; }
        if (Command==Action::Next || Command==Action::Previous)
        {
            if (!Rooms.IsEmpty()) RoomIndex=(RoomIndex+Rooms.Num()+(Command==Action::Next?1:-1))%Rooms.Num();
            return;
        }
        if (Command==Action::Retry && Engine->bRetry)
            Command=Engine->bHosting?Action::Host:Engine->bWatching?Action::Watch:Action::Join;
        if (Command!=Action::Host && Command!=Action::Join && Command!=Action::Watch) return;
        Address.TrimStartAndEndInline();
        Port.TrimStartAndEndInline();
        const int Number=rts::network::port(TCHAR_TO_UTF8(*Port));
        if (!Number) { Problem=TEXT("Enter a port from 1 to 65535."); return; }
        if (Command!=Action::Host && !rts::network::address(TCHAR_TO_UTF8(*Address)))
        {
            Problem=TEXT("Enter an IPv4 address without a port or options.");
            return;
        }
        if (Command==Action::Host && (!Rooms.IsValidIndex(RoomIndex) || !URTSMultiplayerDefinition::Resolve(Rooms[RoomIndex])))
        {
            Problem=TEXT("Select an installed lobby preset.");
            return;
        }
        Engine->SessionMenu=MenuId;
        Engine->bHosting=Command==Action::Host;
        Engine->bWatching=Command==Action::Watch;
        Engine->bRetry=false;
        Engine->LastPort=Number;
        if (Rooms.IsValidIndex(RoomIndex)) Engine->LastRoom=Rooms[RoomIndex];
        bTravel=true;
        if (Engine->bHosting)
        {
            Problem=TEXT("Starting lobby...");
            UE_LOG(LogTemp,Display,TEXT("RTS multiplayer host %s port=%d"),*Engine->LastRoom,Number);
            UGameplayStatics::OpenLevel(&PC,TEXT("/Engine/Maps/Entry"),true,TEXT("listen?RTSRoom=")+Engine->LastRoom);
        }
        else
        {
            Engine->LastAddress=Address;
            Problem=TEXT("Connecting to host...");
            const FString Target=(Address==TEXT("localhost")?FString(TEXT("127.0.0.1")):Address)+TEXT(":")+Port;
            UE_LOG(LogTemp,Display,TEXT("RTS multiplayer connect port=%d observe=%d"),Number,Engine->bWatching);
            PC.ClientTravel(Target+(Engine->bWatching?TEXT("?RTSObserve"):TEXT("")),TRAVEL_Absolute);
        }
    }

    TSharedRef<SWidget> Content()
    {
        if (bNetwork) return NetworkContent();
        if (bQuit || Games.IsEmpty())
        {
            return SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().Padding(0,64,0,18)
                [Label(bQuit ? TEXT("Quit to desktop?") : TEXT("Library unavailable"),30,FLinearColor::White,true)]
                +SVerticalBox::Slot().FillHeight(1)
                [SNew(STextBlock).Text(FText::FromString(bQuit ? TEXT("Enter to quit     /     Esc to go back") : Problem))
                    .Font(FCoreStyle::GetDefaultFontStyle("Regular",16)).AutoWrapText(true).ColorAndOpacity(Soft)]
                +SVerticalBox::Slot().AutoHeight()
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth()[Button(bQuit ? TEXT("Quit to desktop") : TEXT("Quit"),Action::Confirm,true)]
                    +SHorizontalBox::Slot().AutoWidth().Padding(12,0)[bQuit ? Button(TEXT("Cancel"),Action::Back) : SNullWidget::NullWidget]];
        }
        const auto& Item=Games[Game];
        const auto& Row=Item.Entries[Entry];
        const int32 First=FMath::Min(Game/PageSize*PageSize,FMath::Max(0,Games.Num()-PageSize));
        auto List=SNew(SVerticalBox);
        List->AddSlot().AutoHeight().Padding(0,0,0,12)
            [Label(FString::Printf(TEXT("GAMES     /     %02d OF %02d"),Game+1,Games.Num()),12,Soft,true)];
        for (int32 I=First;I<FMath::Min(First+PageSize,Games.Num());++I)
            List->AddSlot().AutoHeight().Padding(0,0,0,5)
                [SNew(SBox).HeightOverride(45)[Button(Games[I].Title,Action::Pick,Game==I,I)]];
        List->AddSlot().FillHeight(1)[SNullWidget::NullWidget];
        List->AddSlot().AutoHeight()
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().Padding(0,0,3,0)[Button(TEXT("Previous"),Action::Previous)]
                +SHorizontalBox::Slot().Padding(3,0,0,0)[Button(TEXT("Next"),Action::Next)]];
        auto Details=SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Label(Item.Id.ToUpper(),12,Accent,true)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,26)[Label(Item.Title,26,FLinearColor::White,true)]
            +SVerticalBox::Slot().AutoHeight()[Label(FString::Printf(TEXT("SCENARIO     /     %02d OF %02d"),Entry+1,Item.Entries.Num()),12,Soft,true)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,16)
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("<"),Action::Left)]
                +SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Label(Row.EntryId,18,FLinearColor::White,true)]
                +SHorizontalBox::Slot().AutoWidth()[Button(TEXT(">"),Action::Right)]]
            +SVerticalBox::Slot().AutoHeight()[Label(Row.Kind()+TEXT("   /   ")+Row.TargetId,15,Soft)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5)
                [Label(Row.MapId.IsEmpty() ? TEXT("Standalone") : TEXT("Map   /   ")+Row.MapId,14,Soft)]
            +SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Center)
                [Label(Problem.IsEmpty() ? TEXT("F10 during play to return to this library") : Problem,12,
                    Problem.IsEmpty() ? Soft : FLinearColor(1,.42f,.28f))]
            +SVerticalBox::Slot().AutoHeight()[Button(bTravel ? TEXT("Loading...") : TEXT("Play scenario"),Action::Play,true)];
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(.38f).Padding(0,0,24,0)[List]
            +SHorizontalBox::Slot().FillWidth(.62f)[Surface(Panel,28,Details)];
    }

    void Refresh()
    {
        auto Layout=SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Label(bNetwork?TEXT("RTS MACHINE     /     MULTIPLAYER"):TEXT("RTS MACHINE     /     SINGLE PLAYER"),12,Accent,true)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,20)[Label(bNetwork?TEXT("Network play"):Heading,28,FLinearColor::White,true)]
            +SVerticalBox::Slot().FillHeight(1)[Content()]
            +SVerticalBox::Slot().AutoHeight().Padding(0,20,0,0)
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                [Label(bNetwork?TEXT("Left / Right   Setup      H   Host      J   Join      O   Observe      Esc   Back"):TEXT("Up / Down    Game        Left / Right    Scenario        Enter    Play        Esc    Back"),12,Soft)]
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[!bNetwork && !bQuit && !Games.IsEmpty()?Button(TEXT("Multiplayer    M"),Action::Network):SNullWidget::NullWidget]
                +SHorizontalBox::Slot().AutoWidth()[Button(bQuit || bNetwork ? TEXT("Back") : TEXT("Quit"),Action::Back)]];
        ChildSlot[Surface(Navy,0,Scaled(Surface(Navy,36,Layout)))];
    }

    FReply Invoke(Action Command,int32 Index=0)
    {
        auto* PC=Player.Get();
        if (!PC || bTravel) return FReply::Handled();
        if (bNetwork) NetworkAction(*PC,Command);
        else if (Command==Action::Network && !bQuit && !Games.IsEmpty())
        {
            bNetwork=true;
            Problem.Reset();
        }
        else if (Command==Action::Back) bQuit=!bQuit;
        else if (bQuit || Games.IsEmpty())
        {
            if (Command==Action::Confirm || Command==Action::Play)
                UKismetSystemLibrary::QuitGame(PC,PC,EQuitPreference::Quit,false);
        }
        else if (Command==Action::Play)
        {
            const auto& Item=Games[Game];
            FString Options=TEXT("RTSGame=")+Item.Id+TEXT("?RTSEntry=")+Item.Entries[Entry].EntryId;
            FString Effective;
            const URTSMapDefinition* Layout=nullptr;
            Problem=URTSGameDefinition::ResolveLaunch(Options,FCommandLine::Get(),false,Effective,&Layout);
            if (Problem.IsEmpty())
            {
                bTravel=true;
                UE_LOG(LogTemp,Display,TEXT("RTS library launch %s"),*Options);
                const FString Package=Layout ? Layout->Environment->Level.ToSoftObjectPath().GetLongPackageName() : TEXT("/Engine/Maps/Entry");
                UGameplayStatics::OpenLevel(PC,FName(*Package),true,Options+TEXT("?RTSReturnMenu=")+MenuId);
            }
        }
        else
        {
            Problem.Reset();
            if (Command==Action::Left || Command==Action::Right)
            {
                const int32 Count=Games[Game].Entries.Num();
                Entry=(Entry+Count+(Command==Action::Right ? 1 : -1))%Count;
            }
            else
            {
                Game=Command==Action::Pick ? Index : (Game+Games.Num()+(Command==Action::Next ? 1 : -1))%Games.Num();
                Entry=Games[Game].Default;
            }
        }
        Refresh();
        return FReply::Handled();
    }
public:
    SLATE_BEGIN_ARGS(SLibrary) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,APlayerController* PC)
    {
        Player=PC;
        const auto& URL=PC->GetWorld()->URL;
        MenuId=URL.GetOption(TEXT("RTSMenu="),TEXT(""));
        Heading=TEXT("Game library");
        const URTSFrontEndDefinition* Menu=nullptr;
        Problem=URTSFrontEndDefinition::Resolve(MenuId,Menu);
        if (Problem.IsEmpty()) Problem=Menu->Collect(Games);
        if (Problem.IsEmpty())
        {
            MenuId=Menu->MenuId;
            Rooms=URTSMultiplayerDefinition::Rooms();
            if (const auto* Engine=Cast<URTSGameEngine>(GEngine))
            {
                Address=Engine->LastAddress;
                Port=FString::FromInt(Engine->LastPort);
                RoomIndex=FMath::Max(0,Rooms.IndexOfByKey(Engine->LastRoom));
                bNetwork=Engine->bRetry || URL.HasOption(TEXT("RTSNetwork"));
                if (Engine->bRetry)
                {
                    Problem=TEXT("Connection ended. Check the host and retry.");
                    UE_LOG(LogTemp,Display,TEXT("RTS multiplayer retry available port=%d"),Engine->LastPort);
                }
#if WITH_DEV_AUTOMATION_TESTS
                int32 TestPort=0;
                if (FParse::Value(FCommandLine::Get(),TEXT("RTSRoomPort="),TestPort)) Port=FString::FromInt(TestPort);
#endif
            }
            Heading=Menu->Title.ToString();
            Accent=Menu->Accent;
            const FString Selected=URL.GetOption(TEXT("RTSFocusGame="),*Menu->DefaultGame);
            const FString Scenario=URL.GetOption(TEXT("RTSFocusEntry="),TEXT(""));
            for (int32 I=0;I<Games.Num();++I)
                if (Games[I].Id.Equals(Selected,ESearchCase::IgnoreCase)) Game=I;
            Entry=Games[Game].Default;
            for (int32 I=0;I<Games[Game].Entries.Num();++I)
                if (Games[Game].Entries[I].EntryId.Equals(Scenario,ESearchCase::IgnoreCase)) Entry=I;
            UE_LOG(LogTemp,Display,TEXT("RTS library ready menu=%s games=%d game=%s entry=%s"),
                *MenuId,Games.Num(),*Games[Game].Id,*Games[Game].Entries[Entry].EntryId);
        }
        else UE_LOG(LogTemp,Warning,TEXT("RTS library unavailable: %s"),*Problem);
        Refresh();
    }
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override
    {
        return FReply::Handled().SetUserFocus(SharedThis(this));
    }
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        const FKey Key=Event.GetKey();
        if (!bNetwork && (Key==EKeys::M || Key==EKeys::Gamepad_FaceButton_Left)) return Invoke(Action::Network);
        if (bNetwork)
        {
            if (Event.IsRepeat()) return FReply::Handled();
            if (Key==EKeys::Left || Key==EKeys::Gamepad_DPad_Left) return Invoke(Action::Previous);
            if (Key==EKeys::Right || Key==EKeys::Gamepad_DPad_Right) return Invoke(Action::Next);
            if (Key==EKeys::H || Key==EKeys::Gamepad_FaceButton_Top) return Invoke(Action::Host);
            if (Key==EKeys::J || Key==EKeys::Gamepad_FaceButton_Bottom) return Invoke(Action::Join);
            if (Key==EKeys::O || Key==EKeys::Gamepad_FaceButton_Left) return Invoke(Action::Watch);
            if (Key==EKeys::R) return Invoke(Action::Retry);
            if (Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right) return Invoke(Action::Back);
            return FReply::Handled();
        }
        if (Key==EKeys::Up || Key==EKeys::Gamepad_DPad_Up) return Invoke(Action::Previous);
        if (Key==EKeys::Down || Key==EKeys::Gamepad_DPad_Down) return Invoke(Action::Next);
        if (Key==EKeys::Left || Key==EKeys::Gamepad_DPad_Left) return Invoke(Action::Left);
        if (Key==EKeys::Right || Key==EKeys::Gamepad_DPad_Right) return Invoke(Action::Right);
        if (!Event.IsRepeat())
        {
            if (Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Bottom) return Invoke(Action::Play);
            if (Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right) return Invoke(Action::Back);
        }
        return FReply::Handled();
    }
};

class SLeave final : public SCompoundWidget
{
    TWeakObjectPtr<ARTSCommander> Owner;
    FReply Choose(bool Leave)
    {
        if (auto* PC=Owner.Get())
        {
            if (!Leave) PC->InitLibraryExit();
            else
            {
                if (auto* Network=Cast<URTSGameEngine>(GEngine); Network && !Network->SessionMenu.IsEmpty())
                {
                    const FString ReturnMenu=Network->SessionMenu;
                    Network->SessionMenu.Reset();
                    UE_LOG(LogTemp,Display,TEXT("RTS multiplayer leave"));
                    UGameplayStatics::OpenLevel(PC,TEXT("/Engine/Maps/Entry"),true,TEXT("RTSMenu=")+ReturnMenu+TEXT("?RTSNetwork"));
                    return FReply::Handled();
                }
                const auto& URL=PC->GetWorld()->URL;
                FString Options=TEXT("RTSMenu=")+FString(URL.GetOption(TEXT("RTSReturnMenu="),TEXT("Library")));
                for (const auto& Pair:{TPair<FString,FString>(TEXT("RTSGame="),TEXT("?RTSFocusGame=")),
                                      TPair<FString,FString>(TEXT("RTSEntry="),TEXT("?RTSFocusEntry="))})
                {
                    const FString Value=URL.GetOption(*Pair.Key,TEXT(""));
                    if (rts::missionName(TCHAR_TO_UTF8(*Value))) Options+=Pair.Value+Value;
                }
                UE_LOG(LogTemp,Display,TEXT("RTS library return %s"),*Options);
                UGameplayStatics::OpenLevel(PC,TEXT("/Engine/Maps/Entry"),true,Options);
            }
        }
        return FReply::Handled();
    }
public:
    SLATE_BEGIN_ARGS(SLeave) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,ARTSCommander* PC)
    {
        Owner=PC;
        auto Prompt=SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Label(TEXT("Return to the library?"),26,FLinearColor::White,true)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,14,0,32)[Label(PC->GetNetMode()==NM_ListenServer?TEXT("Leaving ends this session for every player."):PC->GetNetMode()==NM_Client?TEXT("Disconnect from this host? Guest seats are not reserved."):TEXT("Unsaved progress in this scenario will be lost."),15,Soft)]
            +SVerticalBox::Slot().AutoHeight()
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().Padding(0,0,8,0)[SNew(SButton).ButtonStyle(RTSFrontEnd::ButtonStyle()).IsFocusable(false).ContentPadding(14)
                    .ButtonColorAndOpacity(Mint).OnClicked(this,&SLeave::Choose,false)[Label(TEXT("Resume    Esc"),14,Navy,true)]]
                +SHorizontalBox::Slot()[SNew(SButton).ButtonStyle(RTSFrontEnd::ButtonStyle()).IsFocusable(false).ContentPadding(14)
                    .ButtonColorAndOpacity(Tile).OnClicked(this,&SLeave::Choose,true)[Label(TEXT("Leave    Enter"),14,FLinearColor::White,true)]]];
        ChildSlot[Surface(FLinearColor(.005f,.01f,.02f,.8f),0,Scaled(
            SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[Surface(Panel,42,Prompt)]))];
    }
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override
    {
        return FReply::Handled().SetUserFocus(SharedThis(this));
    }
    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        if (!Event.IsRepeat())
        {
            const auto Key=Event.GetKey();
            if (Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right) return Choose(false);
            if (Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Bottom) return Choose(true);
        }
        return FReply::Handled();
    }
};

#if WITH_DEV_AUTOMATION_TESTS
void Press(FKey Key)
{
    const FKeyEvent Event(Key,FModifierKeysState(),0,false,0,0);
    FSlateApplication::Get().ProcessKeyDownEvent(Event);
    FSlateApplication::Get().ProcessKeyUpEvent(Event);
}
#endif

void Remove(UWorld* World,TSharedPtr<SWidget>& Widget)
{
    if (!Widget) return;
    if (auto* Viewport=World->GetGameViewport()) Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
    Widget.Reset();
}
}

ARTSFrontEndMode::ARTSFrontEndMode()
{
    DefaultPawnClass=nullptr;
}

void ARTSFrontEndMode::StartPlay()
{
    Super::StartPlay();
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Viewport=GetWorld()->GetGameViewport();
    if (!PC || !Viewport || GetNetMode()!=NM_Standalone) return;
    Library=SNew(RTSFrontEnd::SLibrary,PC);
    Viewport->AddViewportWidgetContent(Library.ToSharedRef(),50);
    RTSFrontEnd::Focus(*PC,Library.ToSharedRef());
#if WITH_DEV_AUTOMATION_TESTS
    auto* Network=Cast<URTSGameEngine>(GEngine);
    if (Network && FParse::Param(FCommandLine::Get(),TEXT("RTSRoomSmoke")) &&
        (GetWorld()->URL.HasOption(TEXT("RTSNetwork")) || Network->bRetry) && !Network->bRoomRetryTested)
    {
        Network->bRoomRetryTested=true;
        const bool Retry=Network->bRetry;
        FTimerHandle Again;
        GetWorldTimerManager().SetTimer(Again,FTimerDelegate::CreateWeakLambda(this,[Retry]()
        {
            if (!Retry) RTSFrontEnd::Press(EKeys::Right);
            RTSFrontEnd::Press(Retry?EKeys::R:EKeys::H);
        }),Retry?7.f:2.f,false);
    }
    else if (Network && FParse::Param(FCommandLine::Get(),TEXT("RTSRoomSmoke")) &&
        !GetWorld()->URL.HasOption(TEXT("RTSNetwork")) && !Network->bRetry)
    {
        FTimerHandle Open,Launch;
        GetWorldTimerManager().SetTimer(Open,FTimerDelegate::CreateWeakLambda(this,[]()
        {
            RTSFrontEnd::Press(EKeys::M);
            FScreenshotRequest::RequestScreenshot(true);
        }),1.f,false);
        GetWorldTimerManager().SetTimer(Launch,FTimerDelegate::CreateWeakLambda(this,[]()
        {
            RTSFrontEnd::Press(FParse::Param(FCommandLine::Get(),TEXT("RTSRoomHost"))?EKeys::H:EKeys::J);
        }),3.f,false);
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSMenuSmoke")) &&
        !GetWorld()->URL.GetOption(TEXT("RTSFocusEntry="),nullptr))
    {
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[]()
        {
            RTSFrontEnd::Press(EKeys::Escape);
            RTSFrontEnd::Press(EKeys::Gamepad_FaceButton_Right);
            RTSFrontEnd::Press(EKeys::Down);
            RTSFrontEnd::Press(EKeys::Gamepad_DPad_Up);
            if (!FParse::Param(FCommandLine::Get(),TEXT("RTSMenuDefaultEntry")))
                RTSFrontEnd::Press(EKeys::Gamepad_DPad_Right);
            RTSFrontEnd::Press(EKeys::Enter);
        }),3.f,false);
    }
#endif
}

void ARTSFrontEndMode::EndPlay(const EEndPlayReason::Type Reason)
{
    RTSFrontEnd::Remove(GetWorld(),Library);
    Super::EndPlay(Reason);
}

void ARTSCommander::CloseLibraryUI()
{
    RTSFrontEnd::Remove(GetWorld(),LibraryUI);
}

void ARTSCommander::InitLibraryExit()
{
    auto* Viewport=GetWorld()->GetGameViewport();
    const FString Id=GetWorld()->URL.GetOption(TEXT("RTSReturnMenu="),TEXT(""));
    const auto* Network=Cast<URTSGameEngine>(GEngine);
    const bool Online=Network && !Network->SessionMenu.IsEmpty() && IsLocalController();
    if (!Viewport || (!Online && GetNetMode()!=NM_Standalone)) return;
    if (!Online && Id.IsEmpty() && !bLibraryConfirm)
    {
        if (GetWorld()->URL.GetOption(TEXT("RTSGame="),nullptr) || !CanBrowseStrategies()) return;
    }
    else if (!Id.IsEmpty() && !rts::missionName(TCHAR_TO_UTF8(*Id))) return;
    CloseLibraryUI();
    if (bLibraryConfirm)
    {
        bLibraryConfirm=false;
        if (bLibraryPaused) SetPause(false);
        bShowMouseCursor=bLibraryCursor;
        SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        UE_LOG(LogTemp,Display,TEXT("RTS library resumed"));
    }
    FSlateApplication::Get().SetAllUserFocusToGameViewport();
    LibraryUI=SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Top)
        .Visibility(EVisibility::SelfHitTestInvisible)
        [SNew(SButton).ButtonStyle(RTSFrontEnd::ButtonStyle()).IsFocusable(false).ContentPadding(FMargin(12,4)).ButtonColorAndOpacity(RTSFrontEnd::Panel)
            .OnClicked_Lambda([Weak=TWeakObjectPtr<ARTSCommander>(this)]()
            {
                if (Weak.IsValid()) Weak->ConfirmLibraryExit();
                return FReply::Handled();
            })[RTSFrontEnd::Label(TEXT("Library    F10"),10,RTSFrontEnd::Soft,true)]];
    Viewport->AddViewportWidgetContent(LibraryUI.ToSharedRef(),40);
#if WITH_DEV_AUTOMATION_TESTS
    if (!Id.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("RTSMenuSmoke")) && !bLibrarySmoke)
    {
        bLibrarySmoke=true;
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[this]()
        {
            Pad.page=rts::pad::Page::Pause;
            const bool Restart=FParse::Param(FCommandLine::Get(),TEXT("RTSMenuRestart")) &&
                !GetWorld()->URL.HasOption(TEXT("RTSMenuRestarted"));
            Pad.row=PadItems().IndexOfByKey(FString(Restart ? TEXT("Restart mission") : TEXT("Game library")));
            PadMenu(0,true);
            if (Restart) return;
            RTSFrontEnd::Press(EKeys::Escape);
            ConfirmLibraryExit();
            RTSFrontEnd::Press(EKeys::Gamepad_FaceButton_Bottom);
        }),2.f,false);
    }
#endif
}

#if WITH_DEV_AUTOMATION_TESTS
void ARTSCommander::RoomExitSmoke()
{
    bLibrarySmoke=true;
    FTimerHandle Leave;
    GetWorldTimerManager().SetTimer(Leave,FTimerDelegate::CreateWeakLambda(this,[this]()
    {
        ConfirmLibraryExit();
        RTSFrontEnd::Press(EKeys::Escape);
        ConfirmLibraryExit();
        RTSFrontEnd::Press(EKeys::Enter);
    }),3.f,false);
}
#endif

void ARTSCommander::ConfirmLibraryExit()
{
    if (!LibraryUI || bLibraryConfirm) return;
    bLibraryConfirm=true;
    bLibraryCursor=bShowMouseCursor;
    bLibraryPaused=GetNetMode()==NM_Standalone && !GetWorld()->IsPaused() && SetPause(true);
    ResetPad();
    bDraggingView=bPicking=false;
    CloseLibraryUI();
    LibraryUI=SNew(RTSFrontEnd::SLeave,this);
    GetWorld()->GetGameViewport()->AddViewportWidgetContent(LibraryUI.ToSharedRef(),50);
    RTSFrontEnd::Focus(*this,LibraryUI.ToSharedRef());
    UE_LOG(LogTemp,Display,TEXT("RTS library confirm paused=%d"),GetWorld()->IsPaused());
}
