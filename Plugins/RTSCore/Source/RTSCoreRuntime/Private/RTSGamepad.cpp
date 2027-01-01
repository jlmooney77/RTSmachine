#include "RTSGamepad.h"
#include "RTSPackageProfile.h"
#include "RTSHUDDefinition.h"
#include "RTSMatch.h"
#include "RTSCampaignDefinition.h"
#include "RTSReference.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "InputKeyEventArgs.h"
#include "InputMappingContext.h"
#include "Engine/Canvas.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerState.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/AutomationTest.h"

namespace gp=rts::pad;
namespace
{
const TCHAR* Missions[]={TEXT("IndustrialExpansion"),TEXT("HoldTheLine"),TEXT("OperationNorthernPass")};
const TCHAR* Actions[]={TEXT("Select"),TEXT("Cancel"),TEXT("Order"),TEXT("Stop"),TEXT("Select all"),
    TEXT("In view"),TEXT("Boost"),TEXT("Filter"),TEXT("Home"),TEXT("Focus"),TEXT("Objectives"),
    TEXT("Game menu"),TEXT("Commands"),TEXT("Next worker"),TEXT("Next base"),TEXT("Last notice")};
const TCHAR* Xbox[]={TEXT("A"),TEXT("B"),TEXT("X"),TEXT("Y"),TEXT("LB"),TEXT("RB"),TEXT("LT"),TEXT("RT"),
    TEXT("LS"),TEXT("RS"),TEXT("View"),TEXT("Menu"),TEXT("Up"),TEXT("Down"),TEXT("Left"),TEXT("Right")};
const TCHAR* Sony[]={TEXT("Cross"),TEXT("Circle"),TEXT("Square"),TEXT("Triangle"),TEXT("L1"),TEXT("R1"),
    TEXT("L2"),TEXT("R2"),TEXT("L3"),TEXT("R3"),TEXT("Touchpad"),TEXT("Options"),TEXT("Up"),TEXT("Down"),TEXT("Left"),TEXT("Right")};
const TCHAR* Verbs[]={TEXT("Select a unit"),TEXT("Move"),TEXT("Gather"),TEXT("Deliver"),TEXT("Attack"),TEXT("Rally")};
}

void ARTSCommander::PadSettings(bool Save)
{
    if (PadInjecting) return;
    auto& P=Pad.prefs;
    const FString Section=RTSPackage::Section(TEXT("RTSmachine.Gamepad"));
    auto Value=[&](const TCHAR* Key,int& V,int Min,int Max)
    {
        if (Save) GConfig->SetInt(*Section,Key,V,GGameUserSettingsIni);
        else if (GConfig->GetInt(*Section,Key,V,GGameUserSettingsIni)) V=FMath::Clamp(V,Min,Max);
    };
    Value(TEXT("DeadZone"),P.dead,5,45);
    Value(TEXT("Sensitivity"),P.speed,50,150);
    Value(TEXT("Assistance"),P.assist,0,96);
    Value(TEXT("Hold"),P.hold,15,80);
    Value(TEXT("InvertZoom"),P.invert,0,1);
    Value(TEXT("PlayStation"),P.sony,0,1);
    for (int I=0;I<gp::PanX;++I)
    {
        int Key=P.keys[I];
        Value(*FString::Printf(TEXT("Button%d"),I),Key,0,gp::PanX-1);
        if (!Save) P.bind(I,Key);
    }
    if (Save) GConfig->Flush(false,GGameUserSettingsIni);
}

void ARTSCommander::InitPad()
{
    auto* Input=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
    if (!Input || PadContext) return;
    const FKey Keys[]={EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,
        EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_LeftShoulder,
        EKeys::Gamepad_RightShoulder,EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger,
        EKeys::Gamepad_LeftThumbstick,EKeys::Gamepad_RightThumbstick,EKeys::Gamepad_Special_Left,
        EKeys::Gamepad_Special_Right,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Down,
        EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,
        EKeys::Gamepad_RightX,EKeys::Gamepad_RightY};
    static_assert(UE_ARRAY_COUNT(Keys)==gp::Count);
    PadContext=NewObject<UInputMappingContext>(this);
    for (const auto& Key:Keys)
    {
        auto* Action=NewObject<UInputAction>(this);
        Action->ValueType=EInputActionValueType::Axis1D;
        PadActions.Add(Action);
        PadContext->MapKey(Action,Key);
    }
    Input->AddMappingContext(PadContext,1);
    PadDeviceHandle=IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddWeakLambda(this,
        [this](EInputDeviceConnectionState,FPlatformUserId,FInputDeviceId){ ResetPad(); });
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Value(FCommandLine::Get(),TEXT("RTSPadTest="),PadScenario))
        PadInjecting=PadScenario>=1 && PadScenario<=8;
#endif
    PadSettings(false);
}

void ARTSCommander::ReleasePad()
{
    if (!PadContext) return;
    IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(PadDeviceHandle);
    if (auto* Input=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        Input->RemoveMappingContext(PadContext);
    PadContext=nullptr;
    PadActions.Reset();
}

void ARTSCommander::ResetPad()
{
    if (Pad.tool!=gp::Tool::None) { PreviewRequest=0; PreviewWidth=0; }
    Pad.cancel();
    Pad.active=false;
}

const rts::Entity* ARTSCommander::PadUnit(uint64 Id) const
{
    const auto& Units=LocalEntities();
    auto It=Units.find(Id);
    return It==Units.end()?nullptr:&It->second;
}

gp::Intent ARTSCommander::PadIntent() const
{
    const auto* Target=PadUnit(Pad.hover);
    const auto* PS=GetPlayerState<APlayerState>();
    const auto* First=Picked.ids().empty()?nullptr:PadUnit(*Picked.ids().begin());
    if (Picked.ids().size()>1)
        for (auto Id:Picked.ids())
            if (auto* Unit=PadUnit(Id); Unit && !Unit->production.product) { First=Unit; break; }
    return gp::intent(First,Target,PS && Target && Target->owner!=PS->GetPlayerId());
}

void ARTSCommander::PadSelect(int Mode)
{
    int32 W=0,H=0;
    GetViewportSize(W,H);
    // NullRHI has no viewport. Use the camera's 75 degree horizontal field
    // of view and the regression reference resolution for headless input.
    const bool Headless=W<=0 || H<=0;
    if (Headless) { W=1600; H=900; }
    auto Project=[&](const FVector& Position,FVector2D& Pixel)
    {
        if (!Headless) return ProjectWorldLocationToScreen(Position,Pixel,true);
        const auto Eye=Rig.eye();
        const FVector V=FRotator(Rig.pitch,Rig.yaw,0).UnrotateVector(Position-FVector(Eye.x,Eye.y,Eye.z));
        if (V.X<=0) return false;
        const double Scale=W*.5/(V.X*FMath::Tan(FMath::DegreesToRadians(37.5)));
        Pixel=FVector2D(W*.5+V.Y*Scale,H*.5-V.Z*Scale);
        return true;
    };
    const double Radius=gp::radius(Pad.held,Pad.prefs.hold*.01)*H/900.;
    double Best=FMath::Square(FMath::Max(8.,Pad.prefs.assist*H/900.));
    rts::SelectionIds Hits;
    Pad.hover=0;
    for (const auto& Pair:LocalEntities())
    {
        const auto& E=Pair.second;
        const auto& P=E.transform.position;
        FVector2D Pixel;
        const bool Visible=Project(FVector(P.x,P.y,P.z),Pixel) &&
            Pixel.X>=0 && Pixel.Y>=0 && Pixel.X<W && Pixel.Y<H;
        const double D=Visible ? FVector2D::DistSquared(Pixel,FVector2D(W*.5,H*.5)) : 1.e18;
        if (D<Best) { Pad.hover=Pair.first; Best=D; }
        if (Mode && CanSelect(E) && (Mode==1 || (Mode==2 && Visible) || (Mode==3 && D<=Radius*Radius)))
            Hits.insert(Pair.first);
    }
    if (Mode)
    {
        Picked.apply(Hits,rts::SelectionOp::Replace);
        Pad.filterPool.clear();
    }
}

FString ARTSCommander::PadLabel(int Index) const
{
    return (Pad.prefs.sony ? Sony : Xbox)[Pad.prefs.keys[Index]];
}

bool ARTSCommander::PadCanTravel() const
{
    return GetNetMode()==NM_Standalone && !bReference &&
        !FParse::Param(FCommandLine::Get(),TEXT("RTSWorkers")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("RTSDepots"));
}

TArray<FString> ARTSCommander::PadItems() const
{
    TArray<FString> Rows;
    const auto& P=Pad.prefs;
    switch (Pad.page)
    {
    case gp::Page::Pause:
        Rows={TEXT("Resume"),TEXT("Controller settings")};
        if (PadCanTravel())
        {
            const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
            if (Match && Match->bCampaignWorld)
            {
                const auto& Run=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->GetCampaign();
                if (!Run.next().empty())
                    Rows.Add(FString(TEXT("Continue: "))+UTF8_TO_TCHAR(Run.next().c_str()));
                if (Run.phase()!=rts::CampaignPhase::Aborted) Rows.Add(TEXT("Retry mission"));
            }
            else if (!MissionView.MissionId.IsEmpty()) Rows.Add(TEXT("Restart mission"));
            const FString Args=FCommandLine::Get();
            if (!Args.Contains(TEXT("-RTSMission=")) && !Args.Contains(TEXT("-RTSCampaign=")))
            {
                for (const auto* Id:Missions) Rows.Add(Id);
                Rows.Add(TEXT("Campaign: NorthernFront"));
                Rows.Add(TEXT("Campaign: Crossroads"));
                Rows.Add(TEXT("Campaign: TrainingCampaign"));
                Rows.Add(TEXT("Campaign: ForkedPass"));
                Rows.Add(TEXT("Campaign: FactoryRelief"));
                Rows.Add(TEXT("Campaign: CheckpointTrail"));
                Rows.Add(TEXT("Campaign: ReliefWatch"));
                Rows.Add(TEXT("Campaign: SupplyConvoy"));
            }
            if (!Args.Contains(TEXT("-RTSMission="))) Rows.Add(TEXT("Campaign saves"));
        }
        if (LibraryUI) Rows.Add(TEXT("Game library"));
        Rows.Add(TEXT("Exit game"));
        break;
    case gp::Page::Settings:
        Rows={P.sony?TEXT("Labels     PlayStation"):TEXT("Labels     Xbox"),
            FString::Printf(TEXT("Dead zone     %d%%"),P.dead),
            FString::Printf(TEXT("Pan sensitivity     %d%%"),P.speed),
            FString::Printf(TEXT("Target assist     %d px"),P.assist),
            FString::Printf(TEXT("Group hold     %d ms"),P.hold*10),
            P.invert?TEXT("Zoom     Inverted"):TEXT("Zoom     Normal"),
            TEXT("Settings & accessibility"),TEXT("Remap buttons"),TEXT("Restore defaults")};
        break;
    case gp::Page::Saves:
        Rows={TEXT("Resume Auto"),TEXT("Resume Quick"),TEXT("Save to Quick")};
        break;
    case gp::Page::Bindings:
        for (int I=0;I<gp::PanX;++I) Rows.Add(FString(Actions[I])+TEXT("     ")+PadLabel(I));
        break;
    case gp::Page::Wheel:
        if (DynamicHUD())
        {
            const auto Panel=CommandPanel();
            for (const auto& Button:Panel.buttons)
                if (Button.action!=rts::hud::Action::None)
                    Rows.Add((Button.enabled ? FString() : FString(TEXT("-  ")))+ControlText(Button));
            if (!Rows.Num()) Rows.Add(TEXT("No available orders"));
            break;
        }
        if (const auto* Unit=Picked.ids().size()==1 ? PadUnit(*Picked.ids().begin()) : nullptr)
        {
            const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
            const auto* Catalog=Match ? Match->Rules.Get() : RemoteRules.Get();
            auto Price=[Catalog](int Key)
            {
                if (!Catalog || Catalog->Types.IsEmpty())
                    return FString(Key==4?TEXT("600 M  200 E"):TEXT("300 M  100 E"));
                FString Cost;
                for (const auto& Type:Catalog->Types)
                    if (Type && Type->Key==Key)
                        for (const auto& Row:Type->Costs)
                            Cost+=FString::Printf(TEXT("%d R%d  "),Row.Amount,Row.ResourceKey);
                return Cost;
            };
            if (Unit->key==3) Rows.Add(TEXT("Factory   ")+Price(4));
            if (Unit->site.builder) Rows.Add(TEXT("Cancel build"));
            if (Unit->production.product)
            {
                Rows.Add(Unit->production.orders.size()>=rts::Production::capacity ?
                    FString(TEXT("Queue full")) : TEXT("Train   ")+Price(Unit->production.product));
                Rows.Add(TEXT("Set rally"));
                if (Unit->production.hasRally) Rows.Add(TEXT("Clear rally"));
                if (!Unit->production.orders.empty()) Rows.Add(TEXT("Refund last"));
            }
        }
        Rows.Add(TEXT("Focus"));
        Rows.Add(TEXT("Stop"));
        break;
    default: break;
    }
    return Rows;
}

void ARTSCommander::PadMenu(int Direction,bool Accept)
{
    auto& P=Pad.prefs;
    const auto Rows=PadItems();
    if (!Rows.IsValidIndex(Pad.row)) { Pad.row=0; return; }
    int I=Pad.row;
    const FString& Item=Rows[I];
    auto Open=[&](gp::Page Page) { Pad.page=Page; Pad.row=0; };
    if (Pad.page==gp::Page::Settings)
    {
        if (!Direction && !Accept) return;
        const int Change=Direction?Direction:1;
        switch (I)
        {
        case 0: P.sony=!P.sony; break;
        case 1: P.dead=FMath::Clamp(P.dead+Change*2,5,45); break;
        case 2: P.speed=FMath::Clamp(P.speed+Change*10,50,150); break;
        case 3: P.assist=FMath::Clamp(P.assist+Change*8,0,96); break;
        case 4: P.hold=FMath::Clamp(P.hold+Change*5,15,80); break;
        case 5: P.invert=!P.invert; break;
        case 6: if (Accept) RTSSettings(); return;
        case 7: if (Accept) Open(gp::Page::Bindings); return;
        case 8: if (!Accept) return; P={}; break;
        }
        return PadSettings(true);
    }
    if (!Accept) return;
    if (Pad.page==gp::Page::Saves)
    {
        Open(gp::Page::Field);
        if (I==2) return RTSCampaignSave(TEXT("Quick"));
        return RTSCampaignResume(I==0 ? TEXT("Auto") : TEXT("Quick"));
    }
    if (Pad.page==gp::Page::Bindings) { Pad.rebinding=I; return; }
    if (Pad.page==gp::Page::Pause)
    {
        if (I==0) return Open(gp::Page::Field);
        if (I==1) return Open(gp::Page::Settings);
        if (Item==TEXT("Game library")) return ConfirmLibraryExit();
        if (I==Rows.Num()-1)
            return UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        if (!PadCanTravel()) return;
        if (Item==TEXT("Campaign saves")) return Open(gp::Page::Saves);
        if (Item.StartsWith(TEXT("Campaign: "))) return RTSCampaignStart(Item.Mid(10));
        const bool Restart=Item==TEXT("Restart mission");
        if (Item.StartsWith(TEXT("Continue: "))) return RTSCampaignNext();
        if (Item==TEXT("Retry mission")) return RTSCampaignRetry();
        const FString Id=Restart ? MissionView.MissionId : Item;
        FString Options=Restart && FString(FCommandLine::Get()).Contains(TEXT("-RTSMission="))
            ? FString() : TEXT("RTSMission=")+Id;
        if (Restart && GetWorld()->URL.GetOption(TEXT("RTSManifest="),nullptr))
        {
            const auto& URL=GetWorld()->URL;
            Options=FString(TEXT("RTSManifest="))+URL.GetOption(TEXT("RTSManifest="),TEXT(""))+
                TEXT("?RTSGame=")+URL.GetOption(TEXT("RTSGame="),TEXT(""))+
                TEXT("?RTSEntry=")+URL.GetOption(TEXT("RTSEntry="),TEXT(""));
        }
        else if (Restart && LibraryUI)
        {
            const auto& URL=GetWorld()->URL;
            const FString Menu=URL.GetOption(TEXT("RTSReturnMenu="),TEXT(""));
            const FString Game=URL.GetOption(TEXT("RTSGame="),TEXT(""));
            const FString Entry=URL.GetOption(TEXT("RTSEntry="),TEXT(""));
            if (rts::missionName(TCHAR_TO_UTF8(*Menu)) && rts::missionName(TCHAR_TO_UTF8(*Game)) &&
                rts::missionName(TCHAR_TO_UTF8(*Entry)))
                Options=TEXT("RTSGame=")+Game+TEXT("?RTSEntry=")+Entry+TEXT("?RTSReturnMenu=")+Menu;
        }
#if WITH_DEV_AUTOMATION_TESTS
        if (Restart && FParse::Param(FCommandLine::Get(),TEXT("RTSMenuRestart")))
            Options+=TEXT("?RTSMenuRestarted");
#endif
        UE_LOG(LogTemp,Display,TEXT("Gamepad mission %s"),*Id);
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,Options);
        return;
    }
    if (Pad.page==gp::Page::Wheel && DynamicHUD())
    {
        const int Slot=PaintedPanel.slotForRow(I);
        if (Slot>=0 && CommandPanel().slotForRow(I)==Slot) ActivatePanel(Slot,true);
        return;
    }
    Open(gp::Page::Field);
    if (Item==TEXT("Focus")) return RTSFocusSelection();
    if (Item==TEXT("Stop")) return RTSStop();
    if (Picked.ids().size()!=1) return;
    const auto* Unit=PadUnit(*Picked.ids().begin());
    if (!Unit) return;
    if (Item.StartsWith(TEXT("Factory"))) Pad.tool=gp::Tool::Site;
    if (Item==TEXT("Queue full")) return NotifyPlayer(TEXT("Queue full"));
    if (Item.StartsWith(TEXT("Train"))) return RTSProduce();
    if (Item==TEXT("Cancel build")) return RTSCancelBuild();
    if (Item==TEXT("Clear rally")) return RTSClearRally();
    if (Item==TEXT("Set rally")) Pad.tool=gp::Tool::Rally;
    if (Item==TEXT("Refund last") && !Unit->production.orders.empty())
        RTSCancelProduction(static_cast<int64>(Unit->production.orders.back()));
}

bool ARTSCommander::ProcessPad(float Delta)
{
    auto* Input=Cast<UEnhancedPlayerInput>(PlayerInput);
    if (!Input || PadActions.Num()!=gp::Count) return false;
    static const FKey DesktopKeys[]={EKeys::P,EKeys::B,EKeys::V,EKeys::PageUp,EKeys::PageDown,
        EKeys::Left,EKeys::Right,EKeys::Up,EKeys::Down,EKeys::Zero,EKeys::One,EKeys::Two,
        EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    bool Desktop=false;
    for (const auto& Key:DesktopKeys) if (IsInputKeyDown(Key)) { Desktop=true; break; }
    if (DynamicHUD() && (WasInputKeyJustPressed(EKeys::LeftBracket) || WasInputKeyJustPressed(EKeys::RightBracket)))
        Desktop=true;
    if (!PadInjecting && (Desktop || WasInputKeyJustPressed(EKeys::LeftMouseButton) ||
        WasInputKeyJustPressed(EKeys::RightMouseButton) || IsInputKeyDown(EKeys::MiddleMouseButton) ||
        GetInputAnalogKeyState(EKeys::MouseWheelAxis)!=0 || IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::S) ||
        IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Q) || IsInputKeyDown(EKeys::E) ||
        WasInputKeyJustPressed(EKeys::O) || WasInputKeyJustPressed(EKeys::Home) ||
        WasInputKeyJustPressed(EKeys::C) || WasInputKeyJustPressed(EKeys::F) || WasInputKeyJustPressed(EKeys::X)))
    {
        if (Pad.active) ResetPad();
        return false;
    }
    const auto& Pref=Pad.prefs;
    auto Raw=[&](int Index){return Input->GetActionValue(PadActions[Index]).Get<float>();};
    auto Axis=[&](int Index){return gp::analog(Raw(Index),Pref.dead*.01);};
    const double X=Axis(gp::PanX),Y=Axis(gp::PanY),Turn=Axis(gp::Orbit),Wheel=Axis(gp::Zoom);
    unsigned Mask=0;
    for (int I=0;I<gp::PanX;++I) if (Raw(Pref.keys[I])>.5f) Mask|=1u<<I;
    auto& Keys=Pad.edges;
    Keys.sample(Mask);
    if (Keys.blocked) return Pad.active;
    if (!Pad.active && !Mask && !X && !Y && !Turn && !Wheel) return false;
    if (!Pad.active)
    {
        bDraggingView=bPicking=bPlacingFactory=false;
        PreviewRequest=0;
        PreviewWidth=0;
        Pad.active=true;
        PanelTool=rts::hud::Action::None;
        Pad.filterPool.clear();
    }
    auto Hit=[&](gp::Button B){return Keys.hit(B);};
    if (Pad.rebinding>=0)
    {
        for (int I=0;I<gp::PanX;++I)
            if (Keys.pressed&(1u<<I))
            {
                Pad.prefs.bind(Pad.rebinding,Pref.keys[I]);
                Pad.rebinding=-1;
                Keys.reset();
                PadSettings(true);
                break;
            }
        return true;
    }
    if (Hit(gp::Panel) && Pad.page==gp::Page::Field && CanBrowseStrategies())
    {
        RTSStrategies();
        return true;
    }
    if (Hit(gp::Menu) || Hit(gp::Back))
    {
        const bool WasHolding=Pad.selecting;
        Pad.selecting=false;
        Pad.held=0;
        Pad.row=0;
        if (Hit(gp::Menu)) Pad.page=Pad.page==gp::Page::Pause?gp::Page::Field:gp::Page::Pause;
        else if (Pad.page==gp::Page::Bindings) Pad.page=gp::Page::Settings;
        else if (Pad.page==gp::Page::Settings || Pad.page==gp::Page::Saves) Pad.page=gp::Page::Pause;
        else if (Pad.page!=gp::Page::Field) Pad.page=gp::Page::Field;
        else if (!WasHolding && Pad.tool==gp::Tool::None) { RTSClearSelection(); Pad.filterPool.clear(); }
        Pad.tool=gp::Tool::None;
        PreviewRequest=0; PreviewWidth=0;
        return true;
    }
    if (Pad.page!=gp::Page::Field)
    {
        const int Count=PadItems().Num();
        int Step=Hit(gp::Next)-Hit(gp::Commands);
        int Change=Hit(gp::Alert)-Hit(gp::Previous);
        if (Pad.page==gp::Page::Wheel)
        {
            if (DynamicHUD())
            {
                if (Hit(gp::All) || Hit(gp::Visible)) CycleResources(Hit(gp::Visible)-Hit(gp::All));
                if (!Pad.tilted && FMath::Abs(Y)>.55) Step=Y>0?-1:1;
            }
            Step+=Change;
            if (!DynamicHUD() && X*X+Y*Y>.36)
                Pad.row=(FMath::RoundToInt(FMath::Atan2(X,Y)*Count/(2.*PI))+Count)%Count;
        }
        else if (!Pad.tilted)
        {
            if (FMath::Abs(Y)>.55) Step=Y>0?-1:1;
            else if (FMath::Abs(X)>.55) Change=X>0?1:-1;
        }
        if (X*X+Y*Y>.30) Pad.tilted=true;
        if (X*X+Y*Y<.08) Pad.tilted=false;
        Pad.row=(Pad.row+Count+Step)%Count;
        PadMenu(Change,Hit(gp::Select));
        return true;
    }
    rts::CameraInput Motion;
    Motion.forward=Y; Motion.right=X; Motion.turn=Turn;
    Motion.fast=(Mask&(1u<<gp::Fast))!=0;
    Motion.wheel=Wheel*(Pref.invert?-1:1)*FMath::Min(Delta,.1f)*5.;
    if (Pad.tool!=gp::Tool::Confirm) Rig.update(Motion,Delta*Pref.speed*.01);
    PadSelect(0);
    const auto& Point=Rig.focus;
    if (Pad.tool!=gp::Tool::None)
    {
        const bool Moving=Pad.tool==gp::Tool::Move;
        if ((DynamicHUD() && ToolSelection!=Picked.ids()) || Picked.ids().empty() ||
            (!Moving && Picked.ids().size()!=1) || !PadUnit(*Picked.ids().begin()))
        {
            Pad.tool=gp::Tool::None;
            PreviewRequest=0;
            PreviewWidth=0;
            NotifyPlayer(TEXT("Selection no longer available"));
            return true;
        }
        if (Hit(gp::Select))
        {
            if (Moving)
            {
                IssueOrder(rts::Action::Move,FVector(Point.x,Point.y,Point.z),true);
                Pad.tool=gp::Tool::None;
            }
            else if (Pad.tool==gp::Tool::Rally) { RTSRally(Point.x,Point.y,Point.z); Pad.tool=gp::Tool::None; }
            else if (Pad.tool==gp::Tool::Site)
            {
                bPreviewValid=false;
                RTSPreview(DynamicHUD()?BuildType():4,Point.x,Point.y,Point.z);
                Pad.tool=gp::Tool::Confirm;
            }
            else if (PreviewWidth>0)
            {
                if (bPreviewValid) { ConfirmPlacement(); Pad.tool=gp::Tool::None; }
                else { Pad.tool=gp::Tool::Site; PreviewWidth=0; }
            }
        }
        return true;
    }
    if (Hit(gp::Select)) { Pad.selecting=true; Pad.held=0; }
    if (Pad.selecting && (Mask&1)) Pad.held+=Delta;
    if (Pad.selecting && (Keys.released&1))
    {
        Pad.selecting=false;
        Pad.filterPool.clear();
        if (gp::radius(Pad.held,Pref.hold*.01)>0) PadSelect(3);
        else if (const auto* Unit=PadUnit(Pad.hover); Unit && CanSelect(*Unit))
        {
            Picked.apply({Pad.hover},rts::SelectionOp::Replace);
            if (Unit->production.product) { Pad.page=gp::Page::Wheel; Pad.row=0; }
        }
        Pad.held=0;
    }
    if (Hit(gp::All) || Hit(gp::Visible)) PadSelect(Hit(gp::All)?1:2);
    if (Hit(gp::Filter))
    {
        if (Pad.filterPool.empty()) { Pad.filterPool=Picked.ids(); Pad.filterKey=0; }
        std::map<int,rts::SelectionIds> Types;
        for (auto Id:Pad.filterPool)
            if (auto* Unit=PadUnit(Id); Unit && CanSelect(*Unit)) Types[Unit->key].insert(Id);
        if (!Types.empty())
        {
            auto It=Types.upper_bound(Pad.filterKey);
            if (It==Types.end()) It=Types.begin();
            Pad.filterKey=It->first;
            Picked.apply(It->second,rts::SelectionOp::Replace);
        }
    }
    if (Hit(gp::Home)) RTSResetCamera();
    if (Hit(gp::Focus)) RTSFocusSelection();
    if (Hit(gp::Panel) && !MissionReport.Mission.IsEmpty()) RTSReportPanel();
    else if (Hit(gp::Panel) && !MissionView.MissionId.IsEmpty()) RTSMissionPanel();
    if (Hit(gp::Alert))
    {
        MissionNoticeUntil=GetWorld()->GetTimeSeconds()+4;
        if (MissionNotice.IsEmpty() && !Feedback.IsEmpty()) FeedbackUntil=MissionNoticeUntil;
    }
    if (Hit(gp::Next) || Hit(gp::Previous))
    {
        rts::SelectionIds Units;
        for (const auto& Pair:LocalEntities())
            if (CanSelect(Pair.second) && (Hit(gp::Next) ? Pair.second.key==3 :
                Pair.second.production.product || Pair.second.key==rts::headquarters)) Units.insert(Pair.first);
        if (!Units.empty())
        {
            auto It=Units.upper_bound(Pad.base);
            Pad.base=It==Units.end()?*Units.begin():*It;
            Picked.apply({Pad.base},rts::SelectionOp::Replace);
            Pad.filterPool.clear();
            RTSFocusSelection();
        }
    }
    if (Hit(gp::Commands)) { Pad.page=gp::Page::Wheel; Pad.row=0; Pad.selecting=false; Pad.held=0; return true; }
    if (Pad.page!=gp::Page::Field) return true;
    if (Hit(gp::Stop)) RTSStop();
    if (Hit(gp::Order))
    {
        const auto Intent=PadIntent();
        UE_LOG(LogTemp,Display,TEXT("Gamepad order %s"),Verbs[static_cast<int>(Intent)]);
        switch (Intent)
        {
        case gp::Intent::Move: IssueOrder(rts::Action::Move,FVector(FMath::RoundToDouble(Point.x),FMath::RoundToDouble(Point.y),Point.z),true); break;
        case gp::Intent::Rally: RTSRally(Point.x,Point.y,Point.z); break;
        case gp::Intent::Attack: IssueOrder(rts::Action::Attack,FVector::ZeroVector,false,Pad.hover); break;
        case gp::Intent::Deliver: IssueOrder(rts::Action::Deliver,FVector::ZeroVector,false,Pad.hover); break;
        case gp::Intent::Gather: IssueOrder(rts::Action::Gather,FVector::ZeroVector,false,Pad.hover); break;
        default: break;
        }
    }
    return true;
}


void ARTSDebugHUD::DrawPad(const ARTSCommander& PC)
{
    const auto& Pad=PC.Pad;
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
    const float S=FMath::Clamp(FMath::Min(X/640.f,Y/360.f),.5f,2.f);
    const FLinearColor Ink(.008f,.024f,.052f,.97f),Teal(.18f,1.f,.77f),Gold(1.f,.77f,.19f),White(.88f,.94f,1.f);
    auto Label=[&](const FString& Text,float CX,float CY,FLinearColor Color,float Limit,float Scale=1.f)
    {
        float W=0,H=0;
        GetTextSize(Text,W,H);
        const float Size=FMath::Min(S*Scale,Limit*S/FMath::Max(W,1.f));
        DrawText(Text,Color,CX-W*Size*.5f,CY-H*Size*.5f,nullptr,Size);
    };
    auto Key=[&](int I){return TEXT("[")+PC.PadLabel(I)+TEXT("] ");};
    if (Pad.page!=gp::Page::Field)
    {
        const auto Rows=PC.PadItems();
        const bool Wheel=Pad.page==gp::Page::Wheel;
        if (Wheel && PC.DynamicHUD())
        {
            const auto& Panel=PC.PaintedPanel;
            const int Slot=Panel.slotForRow(Pad.row);
            const FLinearColor Accent=PC.HighContrast()?FLinearColor(0,1,1):PC.CommandProfile()->Accent;
            const float HalfHeight=Rows.Num()*14.f+82.f;
            const float Top=Y-HalfHeight*S,Bottom=Y+HalfHeight*S;
            const rts::hud::Layout Layout(X*2,Y*2,PC.CompactHUD(PC.CommandProfile()->bCompact));
            const float StripEnd=Layout.top+52*Layout.scale;
            DrawRect(FLinearColor(0,0,0,.62f),0,StripEnd,2*X,2*Y-StripEnd);
            DrawRect(PC.HighContrast()?FLinearColor::Black:Ink,X-290*S,Top,580*S,2*HalfHeight*S);
            DrawRect(Accent,X-290*S,Top,580*S,3*S);
            Label(TEXT("ORDERS"),X,Top+27*S,Accent,500,1.3f);
            for (int I=0;I<Rows.Num();++I)
            {
                const float CY=Y+(I-(Rows.Num()-1)*.5f)*28*S-20*S;
                const bool Selected=Pad.row==I;
                DrawRect(Selected?Accent:FLinearColor(.03f,.075f,.12f),X-250*S,CY-12*S,500*S,24*S);
                Label(Rows[I],X,CY,Selected?Ink:White,480);
            }
            if (Slot>=0) Label(PC.ControlText(Panel.buttons[Slot],true),X,Bottom-61*S,PC.HighContrast()?FLinearColor::White:Gold,550);
            Label(Key(gp::All)+Key(gp::Visible)+TEXT("Resources    ")+Key(gp::Select)+TEXT("Confirm    ")+
                Key(gp::Back)+TEXT("Back"),X,Bottom-24*S,White,550);
            return;
        }
        DrawRect(FLinearColor(0,0,0,.62f),0,0,2*X,2*Y);
        const float Half=(Wheel?225.f:Rows.Num()*15.f+64.f)*S;
        const float Wide=(Wheel?316.f:224.f)*S;
        DrawRect(Ink,X-Wide,Y-Half,Wide*2,Half*2);
        DrawRect(Teal,X-Wide,Y-Half,Wide*2,3*S);
        const FString Title=Wheel?TEXT("COMMANDS"):Pad.page==gp::Page::Pause?TEXT("MISSION CONTROL"):
            Pad.page==gp::Page::Saves?TEXT("CAMPAIGN SAVES"):
            Pad.page==gp::Page::Settings?TEXT("CONTROLLER SETTINGS"):TEXT("BUTTON ASSIGNMENTS");
        Label(Title,X,Y-Half+28*S,Teal,390,1.35f);
        if (Wheel)
        {
            Label(FString::Printf(TEXT("%d SELECTED"),static_cast<int>(PC.Picked.ids().size())),X,Y,Teal,120);
            Label(PC.Funds,X,Y+36*S,White,290);
        }
        for (int I=0;I<Rows.Num();++I)
        {
            const double Angle=I*2.*PI/Rows.Num();
            const float CX=Wheel?X+FMath::Sin(Angle)*175*S:X;
            const float CY=Wheel?Y-FMath::Cos(Angle)*126*S:Y+(I-(Rows.Num()-1)*.5f)*30*S;
            const float W=(Wheel?184.f:392.f)*S;
            const bool Selected=Pad.row==I;
            DrawRect(Selected?Teal:FLinearColor(.03f,.075f,.12f),CX-W/2,CY-13*S,W,26*S);
            Label(Rows[I],CX,CY,Selected?Ink:White,W/S-12);
        }
        const FString Help=Pad.rebinding>=0 ? TEXT("Press the replacement button to swap") :
            Key(gp::Select)+TEXT("Confirm    ")+Key(gp::Back)+TEXT("Back")+
            (Pad.page==gp::Page::Settings?TEXT("    Left / Right adjust"):TEXT(""));
        Label(Help,X,Y+Half-27*S,Gold,410);
        return;
    }
    auto Ring=[&](float CX,float CY,float R,FLinearColor Color)
    {
        for (int I=0;I<48;++I)
        {
            const float A=I*PI/24,B=(I+1)*PI/24;
            DrawLine(CX+R*FMath::Cos(A),CY+R*FMath::Sin(A),CX+R*FMath::Cos(B),CY+R*FMath::Sin(B),Color,2*S);
        }
    };
    if (const auto* E=PC.PadUnit(Pad.hover))
    {
        const auto& V=E->transform.position;
        FVector2D Center;
        if (PC.ProjectWorldLocationToScreen(FVector(V.x,V.y,V.z),Center,true))
            Ring(Center.X,Center.Y,21*S,Gold);
    }
    const double Radius=gp::radius(Pad.held,Pad.prefs.hold*.01);
    if (Radius>0) Ring(X,Y,Radius*Y/450.,Teal);
    for (int Sign:{-1,1})
    {
        DrawLine(X+Sign*5*S,Y,X+Sign*15*S,Y,White,2*S);
        DrawLine(X,Y+Sign*5*S,X,Y+Sign*15*S,White,2*S);
    }
    FString Prompt=Key(gp::Select)+TEXT("Select / hold group     ")+Key(gp::Order)+
        Verbs[static_cast<int>(PC.PadIntent())]+TEXT("     ")+Key(gp::Commands)+TEXT("Commands     ")+Key(gp::Menu)+TEXT("Menu");
    if (Pad.tool!=gp::Tool::None)
    {
        const TCHAR* Tool=Pad.tool==gp::Tool::Move ? TEXT("Move here") : Pad.tool==gp::Tool::Site ? TEXT("Preview site") :
            Pad.tool==gp::Tool::Rally ? TEXT("Set rally") : PC.PreviewWidth<=0 ? TEXT("Checking site...") :
            PC.bPreviewValid ? TEXT("Confirm site") : TEXT("Invalid site / retry");
        Prompt=Key(gp::Select)+Tool+TEXT("     ")+Key(gp::Back)+TEXT("Cancel");
    }
    DrawRect(Ink,X-308*S,2*Y-70*S,616*S,58*S);
    FString Status=FString::Printf(TEXT("%d SELECTED    /    TARGET %s"),static_cast<int>(PC.Picked.ids().size()),
        Pad.hover?*FString::Printf(TEXT("#%llu"),static_cast<unsigned long long>(Pad.hover)):TEXT("GROUND"));
    if (PC.FeedbackUntil>GetWorld()->GetTimeSeconds()) Status=PC.Feedback;
    Label(Status,X,2*Y-54*S,Teal,585);
    Label(Prompt,X,2*Y-30*S,White,585,1.06f);
}

void ARTSCommander::InjectPad(float Delta)
{
#if WITH_DEV_AUTOMATION_TESTS
    auto* Input=Cast<UEnhancedPlayerInput>(PlayerInput);
    if (!Input || PadActions.Num()!=gp::Count) return;
    PadWait+=Delta;
    if (PadWait<.12) return;
    auto Push=[&](int Key,float Amount=1.f)
    {
        Input->InjectInputForAction(PadActions[Key],FInputActionValue(Amount));
    };
    auto Tap=[&](int Key)
    {
        Push(Key);
        PadWait=0;
        UE_LOG(LogTemp,Display,TEXT("Pad input %s step=%d"),Actions[Key],PadSmokeStep);
        ++PadSmokeStep;
    };
    if (PadScenario==7 || PadScenario==8)
    {
        if (!CanBrowseStrategies() || GetWorld()->GetTimeSeconds()<1.) return;
        if (!bStrategyOpen) { if (!PadSmokeStep) Tap(gp::Panel); return; }
        if (StrategyIds.IsEmpty() || PadSmokeStep>StrategyIds.Num()+1) return;
        const FString Target=PadScenario==7 ? TEXT("BastionWatch") : TEXT("CrownCrossing");
        if (StrategyIds[StrategyMenu.index]!=Target) Tap(gp::Next);
        else if (GetWorld()->GetTimeSeconds()>3.) Tap(PadScenario==7 ? gp::Select : gp::Order);
        return;
    }
    if (PadScenario==6)
    {
        const auto& Run=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->GetCampaign();
        if (Run.current()=="HoldTheLine") return;
        if (Run.phase()==rts::CampaignPhase::BetweenMissions)
        {
            if (Pad.page!=gp::Page::Pause) Tap(gp::Menu);
            else if (Pad.row<2) Tap(gp::Next);
            else if (Pad.row==2) Tap(gp::Select);
            return;
        }
    }
    if (PadScenario==5)
    {
        if (SmokeStage!=10 || PadSmokeStep>2) return;
        if (!PadSmokeStep) { Tap(gp::All); return; }
        if (Picked.ids().size()!=1) return;
        if (PadSmokeStep==1) { Tap(gp::Focus); return; }
        const double Goal=*Picked.ids().begin()==1?500.:-500.;
        const double D=Goal-Rig.focus.y;
        if (FMath::Abs(D)<.45) Tap(gp::Order);
        else
        {
            const double Div=FMath::Max(110.,Rig.distance*FMath::Min(.10,static_cast<double>(Delta))*.9);
            Push(gp::PanX,static_cast<float>(FMath::Clamp(D/Div,-1.,1.)*.82+(D<0?-.18:.18)));
        }
        return;
    }
    if (MissionView.MissionId.IsEmpty())
    {
        if (PadScenario==4 || GetWorld()->GetTimeSeconds()<1.) return;
        const int TargetRow=PadScenario==6 ? 5 : PadScenario+1;
        if (!PadSmokeStep)
        {
            InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_Special_Right,IE_Pressed,1.f));
            PadWait=0;
            ++PadSmokeStep;
        }
        else if (PadSmokeStep==1 && Pad.page==gp::Page::Pause)
        {
            InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_Special_Right,IE_Released,0.f));
            Tap(gp::Next);
        }
        else if (PadScenario==1 && PadSmokeStep==2)
        {
            // Navigate through settings, change prompts, then swap Select and Order.
            Tap(gp::Select);
            PadSmokeStep=100;
        }
        else if (PadSmokeStep>=100)
        {
            switch (PadSmokeStep)
            {
            case 100: Tap(gp::Select); break;
            case 101: case 102: Tap(gp::Commands); break;
            case 103: case 104: Tap(gp::Select); break;
            case 105: Tap(gp::Order); break;
            case 106: case 107: Tap(gp::Back); break;
            case 108: case 109: Tap(gp::Next); break;
            case 110:
                if (Pad.page==gp::Page::Pause && Pad.row==2 && PadLabel(gp::Select)==TEXT("Square"))
                {
                    UE_LOG(LogTemp,Display,TEXT("Gamepad remap verified"));
                    Tap(gp::Order);
                }
                break;
            }
        }
        else if (Pad.page==gp::Page::Pause && PadSmokeStep<=TargetRow) Tap(gp::Next);
        else if (PadSmokeStep==TargetRow+1 && Pad.row==TargetRow) Tap(gp::Select);
        return;
    }
    if (!PadUnit(1) || !CanSelect(*PadUnit(1))) return;
    auto Aim=[&](double X,double Y)
    {
        const double DX=X-Rig.focus.x,DY=Y-Rig.focus.y;
        if (FMath::Max(FMath::Abs(DX),FMath::Abs(DY))<18.) return true;
        const double Div=FMath::Max(110.,Rig.distance*FMath::Min(.10,static_cast<double>(Delta))*.9);
        auto Analog=[&](double D){return static_cast<float>(FMath::Clamp(D/Div,-1.,1.)*.82+(D<0?-.18:.18));};
        Push(gp::PanX,Analog(DY));
        Push(gp::PanY,Analog(DX));
        return false;
    };
    auto Target=[&](uint64 Id,int Key)
    {
        if (const auto* Unit=PadUnit(Id))
        {
            const auto& At=Unit->transform.position;
            if (Aim(At.x,At.y) && Pad.hover==Id) Tap(Key);
        }
    };
    if (PadSmokeStep==0) { Target(1,gp::Select); return; }
    if (PadScenario==1 || PadScenario==6)
    {
        switch (PadSmokeStep)
        {
        case 1: if (Picked.ids().count(1)) Target(2,gp::Order); break;
        case 2: if (PadWait>=9.) Tap(gp::Commands); break;
        case 3: if (Pad.page==gp::Page::Wheel) Tap(gp::Select); break;
        case 4: if (Aim(450,-600)) Tap(gp::Select); break;
        case 5: if (bPreviewValid && PreviewWidth>0) Tap(gp::Select); break;
        case 6: if (PadUnit(4) && PadUnit(4)->production.product) Target(4,gp::Select); break;
        case 7: if (Pad.page==gp::Page::Wheel) Tap(gp::Select); break;
        }
    }
    else if (PadScenario==2)
    {
        if (PadSmokeStep==1 && Picked.ids().count(1)) Target(4,gp::Order);
        else if (PadSmokeStep==2) Target(2,gp::Select);
        else if (PadSmokeStep==3 && Picked.ids().count(2)) Target(5,gp::Order);
    }
    else if (PadSmokeStep<=3 && Picked.ids().count(1))
    {
        const double X=PadSmokeStep==1?-250:600;
        const double Y=PadSmokeStep==3?-400:400;
        if (MissionView.Variables.Contains(FString::Printf(TEXT("RouteStage=%d"),PadSmokeStep-1)) &&
            Aim(X,Y)) Tap(gp::Order);
    }
#endif
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSPadTest,"RTS.Foundation.Gamepad",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSPadTest::RunTest(const FString&)
{
    gp::Preferences Pref;
    Pref.bind(gp::Select,gp::Order);
    TestTrue(TEXT("Binding swap"),Pref.keys[gp::Order]==gp::Select && Pref.keys[gp::Select]==gp::Order);
    gp::Edges Input;
    Input.sample(1);
    TestTrue(TEXT("Initial press"),Input.hit(gp::Select));
    Input.sample(1);
    TestTrue(TEXT("Held without repeat"),!Input.hit(gp::Select));
    Input.reset();
    Input.sample(1);
    Input.sample(0);
    TestTrue(TEXT("No orphan release after disconnect"),!Input.released && !Input.blocked);
    TestTrue(TEXT("Threshold"),gp::analog(.1,.18)==0 && gp::analog(-1,.18)==-1);
    TestTrue(TEXT("Radius"),gp::radius(.2,.35)==0 && gp::radius(1.,.35)>100);
    return true;
}
#endif
