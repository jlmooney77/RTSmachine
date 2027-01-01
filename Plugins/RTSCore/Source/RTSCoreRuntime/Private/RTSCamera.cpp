#include "RTSMatch.h"
#include "Camera/CameraActor.h"
#include "Engine/Canvas.h"
#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogRTSCamera,Log,All);

ARTSCommander::ARTSCommander()
{
    PlayerCameraManagerClass=ARTSCameraManager::StaticClass();
    bShowMouseCursor=true;
}

void ARTSCommander::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    SetInputMode(Mode);
    LoadPreferences();
    InitPad();
    InitLibraryExit();
    ScheduleSelectionCheck();
    ScheduleMovementCheck();
}

void ARTSCommander::ClientCameraSetup_Implementation(FVector Lower,FVector Upper,FVector Start,URTSmachineDefinition* Definition)
{
    StopCinematic(rts::CameraState::Interrupted);
    ResetSharedCamera();
    OpeningSequence.clear();
    OpeningAsset.Reset();
    OpeningDialogue.clear();
    Cinematic={};
    ResumeDecision.Reset();
    MissionReport={};
    bReportOpen=bAwaitingStart=false;
    if (!HasAuthority()) { RemoteRules=Definition; ClearView(); }
    const rts::Vector3 Point{Start.X,Start.Y,Start.Z};
    if (Rig.configure({{Lower.X,Lower.Y,Lower.Z},{Upper.X,Upper.Y,Upper.Z}},Point))
    {
        HomePoint=Rig.focus;
        if (Definition && GetWorld()->GetOutermost()->GetName().StartsWith(TEXT("/Game/Levels/")))
            UE_LOG(LogRTSCamera,Display,TEXT("RTS view level=%s home=(%.0f,%.0f,%.0f) client=%d"),
                *GetWorld()->GetOutermost()->GetName(),Start.X,Start.Y,Start.Z,!HasAuthority());
    }
}

void ARTSCameraManager::UpdateViewTargetInternal(FTViewTarget& OutVT,float DeltaTime)
{
    const auto* PC=Cast<ARTSCommander>(GetOwningPlayerController());
    if (!PC || !PC->IsLocalController())
    {
        Super::UpdateViewTargetInternal(OutVT,DeltaTime);
        return;
    }
    if (IsValid(PC->SequenceCamera))
    {
        PC->SequenceCamera->CalcCamera(DeltaTime,OutVT.POV);
        return;
    }
    const auto& View=PC->Cinematic.view(PC->Rig);
    const auto Eye=View.eye();
    OutVT.POV.Location=FVector(Eye.x,Eye.y,Eye.z);
    OutVT.POV.Rotation=FRotator(View.pitch,View.yaw,0);
    OutVT.POV.FOV=static_cast<float>(PC->Cinematic.fov());
}

void ARTSCommander::PostProcessInput(float DeltaTime,bool bGamePaused)
{
    Super::PostProcessInput(DeltaTime,bGamePaused);
    const auto* Local=GetLocalPlayer();
    const auto* Client=Local ? Local->ViewportClient.Get() : nullptr;
    if (!PadInjecting && (!Client || !Client->Viewport || bGamePaused || !Client->Viewport->HasFocus() ||
        !Client->Viewport->IsForegroundWindow() ||
        (Client->ViewportConsole && Client->ViewportConsole->ConsoleActive())))
    {
        ResetPad();
        bDraggingView=false;
        bPicking=false;
        return;
    }
    if (SettingsInput()) return;
    if (LibraryUI && (WasInputKeyJustPressed(EKeys::F10) ||
        (IsInputKeyDown(EKeys::Gamepad_Special_Left) && WasInputKeyJustPressed(EKeys::Gamepad_Special_Right))))
    {
        ConfirmLibraryExit();
        return;
    }
    if (LobbyView.Revision) return LobbyInput();
    if (Cinematic.active())
    {
        if (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
            RTSCinematicSkip();
        return;
    }
    if (ViewerSession)
    {
        if (ViewerInput()) return;
    }
    else if (ReportInput() || StrategyInput() || ProcessPad(DeltaTime)) return;
    if (!ViewerSession && DynamicHUD())
    {
        const int Direction=WasInputKeyJustPressed(EKeys::RightBracket)-WasInputKeyJustPressed(EKeys::LeftBracket);
        if (Direction) { CycleResources(Direction); return; }
    }
    if (!ViewerSession && !MissionView.MissionId.IsEmpty() && WasInputKeyJustPressed(EKeys::O)) RTSMissionPanel();
    if (WasInputKeyJustPressed(EKeys::Home))
    {
        bPicking=false;
        RTSResetCamera();
        return;
    }
    rts::CameraInput Input;
    Input.forward=(IsInputKeyDown(EKeys::W)||IsInputKeyDown(EKeys::Up))-
                  (IsInputKeyDown(EKeys::S)||IsInputKeyDown(EKeys::Down));
    Input.right=(IsInputKeyDown(EKeys::D)||IsInputKeyDown(EKeys::Right))-
                (IsInputKeyDown(EKeys::A)||IsInputKeyDown(EKeys::Left));
    Input.turn=IsInputKeyDown(EKeys::E)-IsInputKeyDown(EKeys::Q);
    Input.tilt=IsInputKeyDown(EKeys::PageUp)-IsInputKeyDown(EKeys::PageDown);
    Input.fast=IsInputKeyDown(EKeys::LeftShift)||IsInputKeyDown(EKeys::RightShift);
    Input.wheel=GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if (Input.wheel==0)
        Input.wheel=WasInputKeyJustPressed(EKeys::MouseScrollUp)-WasInputKeyJustPressed(EKeys::MouseScrollDown);
    int32 Width=0,Height=0;
    GetViewportSize(Width,Height);
    FVector2D Cursor;
    const bool Inside=GetMousePosition(Cursor.X,Cursor.Y) && Cursor.X>=0 && Cursor.Y>=0 &&
        Cursor.X<Width && Cursor.Y<Height;
    if (!ViewerSession && Inside && CommandProfile() &&
        PanelInput(Cursor,WasInputKeyJustPressed(EKeys::LeftMouseButton),WasInputKeyJustPressed(EKeys::RightMouseButton)))
        return;
    if (Preferences.data[rts::prefs::Invert]) Input.wheel=-Input.wheel;
    if (!ViewerSession) SelectionInput(Inside,Cursor);
    else
    {
        Input.right+=rts::pad::analog(GetInputAnalogKeyState(EKeys::Gamepad_LeftX),.2);
        Input.forward+=rts::pad::analog(GetInputAnalogKeyState(EKeys::Gamepad_LeftY),.2);
        Input.turn+=rts::pad::analog(GetInputAnalogKeyState(EKeys::Gamepad_RightX),.2);
        Input.wheel+=rts::pad::analog(GetInputAnalogKeyState(EKeys::Gamepad_RightY),.2)*DeltaTime*6;
    }
    if (Inside && IsInputKeyDown(EKeys::MiddleMouseButton))
    {
        if (bDraggingView)
        {
            Input.dragX=(Cursor.X-LastCursor.X)/Width;
            Input.dragY=(Cursor.Y-LastCursor.Y)/Height;
        }
        LastCursor=Cursor;
        bDraggingView=true;
    }
    else
    {
        bDraggingView=false;
        if (Inside && Preferences.data[rts::prefs::Edge] && !bPicking)
        {
            if (!Input.right) Input.right=rts::CameraRig::edge(Cursor.X,Width);
            if (!Input.forward) Input.forward=-rts::CameraRig::edge(Cursor.Y,Height);
        }
    }
    Rig.update(Input,DeltaTime*Preferences.data[rts::prefs::Speed]*.01);
}

void ARTSCommander::ClientOpeningCamera_Implementation(const TArray<FRTSCinematicShot>& Shots,const FString& SequenceId,
    const TArray<FRTSDialogueCue>& Lines,FGuid Token)
{
    rts::CameraSequence Sequence;
    for (const auto& Cut:Shots) Sequence.push_back(Cut.ToShot());
    if (!rts::validSequence(Sequence)) return;
    StopCinematic(rts::CameraState::Interrupted);
    OpeningDialogue.clear();
    for (const auto& Cue:Lines) OpeningDialogue.push_back(Cue.ToCue());
    OpeningAsset=SequenceId;
    OpeningSequence=std::move(Sequence);
    ResetSharedCamera();
    PlaybackToken=Token;
    for (const auto& Shot:OpeningSequence) PlaybackDuration+=Shot.seconds;
    PlayOpening();
    if (Token.IsValid() && Cinematic.active())
    {
        UE_LOG(LogTemp,Display,TEXT("Shared opening prepared token=%s"),*Token.ToString());
        ServerPlaybackReady(Token);
    }
}

void ARTSCommander::ClientEndOpening_Implementation()
{
    if (PlaybackToken.IsValid()) StopCinematic(rts::CameraState::Interrupted);
    ResetSharedCamera();
    // Keep legacy single-shot previews independent of mission outcomes.
    if (bDialoguePlaying || SequenceActor || !OpeningAsset.IsEmpty() || Cinematic.count()>1) StopCinematic(rts::CameraState::Interrupted);
    OpeningSequence.clear();
    OpeningAsset.Reset();
    OpeningDialogue.clear();
}

void ARTSCommander::RTSCinematicPlay()
{
    if (PlaybackToken.IsValid()) return SpatialMessage(TEXT("Shared opening controlled by server"));
    PlayOpening();
}

void ARTSCommander::PlayOpening()
{
    if (OpeningSequence.empty()) return SpatialMessage(TEXT("No cinematic opening available"));
    if (Cinematic.active()) return SpatialMessage(TEXT("Camera shot rejected"));
    bDialoguePlaying=!OpeningDialogue.empty();
    if (!OpeningAsset.IsEmpty())
    {
        if (PlaySequence(OpeningAsset)) return;
        SpatialMessage(TEXT("Sequencer fallback id=")+OpeningAsset);
    }
    StartCinematic(OpeningSequence);
    if (!Cinematic.active()) ClearDialogue();
}

void ARTSCommander::RTSCinematicStatus()
{
    if (PlaybackToken.IsValid()) SpatialMessage(PlaybackPrompt());
    if (SequenceActor) SpatialMessage(TEXT("Sequencer playback active"));
    SpatialMessage(FString::Printf(TEXT("Cinematic state=%s shot=%d/%d"),
        UTF8_TO_TCHAR(rts::cameraStateName(Cinematic.status())),int32(Cinematic.number()),int32(Cinematic.count())));
}

void ARTSCommander::RTSCinematicCancel()
{
    if (PlaybackToken.IsValid()) return RTSCinematicSkip();
    StopCinematic(rts::CameraState::Cancelled);
}

void ARTSCommander::StopCinematic(rts::CameraState Reason)
{
    bool Visible=false;
    if (Cinematic.release(Rig,Visible,Reason)) RestoreCamera(Visible);
}

void ARTSCommander::TickCinematic(float DeltaTime)
{
    if (!Cinematic.active()) return;
    if (PlaybackToken.IsValid()) return TickSharedCamera(DeltaTime);
    if (SequenceTimeout>0) return TickSequence(DeltaTime);
    if (bDialoguePlaying) UpdateDialogue(DialogueTime+DeltaTime);
    const auto Before=Cinematic.number();
    bool Visible=false;
    if (Cinematic.advance(DeltaTime,Rig,Visible)) RestoreCamera(Visible);
    else if (Before!=Cinematic.number()) RTSCinematicStatus();
}

void ARTSCommander::RTSCameraShot(double Seconds,double Yaw,double Pitch,double Distance,double Lens)
{
    StartCinematic({{Seconds,Yaw,Pitch,Distance,Lens}});
}

void ARTSCommander::StartCinematic(const rts::CameraSequence& Shots)
{
    if (!IsLocalController() || !Cinematic.play(Rig,bShowMouseCursor,Shots))
        return SpatialMessage(TEXT("Camera shot rejected"));
    if (bDialoguePlaying && !PlaybackToken.IsValid()) UpdateDialogue(0);
    if (Shots.size()>1) RTSCinematicStatus();
    ResetPad();
    bShowMouseCursor=false;
    bDraggingView=bPicking=false;
    UE_LOG(LogRTSCamera,Display,TEXT("Camera shot acquired seconds=%.2f yaw=%.1f pitch=%.1f range=%.1f fov=%.1f"),
        Shots.front().seconds,Shots.front().yaw,Shots.front().pitch,Shots.front().distance,Shots.front().fov);
}

void ARTSCommander::RestoreCamera(bool Visible)
{
    ClearDialogue();
    ReleaseSequence();
    if (Cinematic.count()>1) RTSCinematicStatus();
    bShowMouseCursor=Visible;
    bDraggingView=bPicking=false;
    ResetPad();
    UE_LOG(LogRTSCamera,Display,TEXT("Camera shot released focus=%.1f,%.1f,%.1f cursor=%d"),
        Rig.focus.x,Rig.focus.y,Rig.focus.z,int32(Visible));
}

void ARTSCommander::RTSCameraReturn()
{
    RTSCinematicCancel();
}

void ARTSCommander::RTSCamera()
{
    if (PlaybackToken.IsValid()) return SpatialMessage(PlaybackPrompt());
    if (Cinematic.active()) return SpatialMessage(TEXT("Camera shot active | Space or gamepad bottom button to return"));
    const auto& F=Rig.focus;
    const auto Eye=Rig.eye();
    const FString Line=FString::Printf(TEXT("Focus %.1f %.1f %.1f | Eye %.1f %.1f %.1f | Yaw %.1f Pitch %.1f Range %.1f | Edge %s Grid %s"),
        F.x,F.y,F.z,Eye.x,Eye.y,Eye.z,Rig.yaw,Rig.pitch,Rig.distance,
        Preferences.data[rts::prefs::Edge]?TEXT("on"):TEXT("off"),Preferences.data[rts::prefs::Grid]?TEXT("on"):TEXT("off"));
    ClientMessage(Line);
    UE_LOG(LogRTSCamera,Display,TEXT("%s"),*Line);
}

void ARTSCommander::RTSFocus(double X,double Y,double Z)
{
    if (Cinematic.active()) return;
    if (!Rig.goTo({X,Y,Z}))
    {
        ClientMessage(TEXT("Focus outside world bounds."));
        UE_LOG(LogRTSCamera,Display,TEXT("Focus outside world bounds."));
        return;
    }
    RTSCamera();
}

void ARTSCommander::RTSResetCamera()
{
    if (Cinematic.active()) return;
    Rig.reset(HomePoint);
    if (bReference) Rig.distance=3400;
    bDraggingView=false;
    RTSCamera();
}

void ARTSCommander::RTSEdgeScroll()
{
    if (Cinematic.active()) return;
    Preferences.data[rts::prefs::Edge]=!Preferences.data[rts::prefs::Edge];
    SavePreferences();
    RTSCamera();
}

void ARTSCommander::RTSGrid()
{
    if (Cinematic.active()) return;
    Preferences.data[rts::prefs::Grid]=!Preferences.data[rts::prefs::Grid];
    SavePreferences();
    RTSCamera();
}

void ARTSDebugHUD::DrawCameraGrid(const ARTSCommander& PC)
{
    const auto& View=PC.Rig;
    const auto& F=View.focus;
    const auto& B=View.limits();
    FVector Eye;
    FRotator Rot;
    PC.GetPlayerViewPoint(Eye,Rot);
    const FVector Forward=Rot.Vector();
    const double Step=View.distance<1000 ? 100 : (View.distance<5000 ? 500 : 1000);
    const double Span=Step*32;
    const double MinX=FMath::Max(B.lower.x,F.x-Span), MaxX=FMath::Min(B.upper.x,F.x+Span);
    const double MinY=FMath::Max(B.lower.y,F.y-Span), MaxY=FMath::Min(B.upper.y,F.y+Span);
    const bool InGame=PC.CommandProfile()!=nullptr;
    const FLinearColor Minor(.11f,.21f,.30f,InGame?.10f:.52f),Major(.16f,.37f,.47f,InGame?.16f:.78f);
    auto Segment=[&](FVector A,FVector End,double Index,FLinearColor Axis)
    {
        const double DA=(A-Eye)|Forward, DB=(End-Eye)|Forward;
        const double NearDepth=View.distance*.10;
        if (DA<=NearDepth && DB<=NearDepth) return;
        if (DA<NearDepth) A+=(End-A)*((NearDepth-DA)/(DB-DA));
        else if (DB<NearDepth) End+=(A-End)*((NearDepth-DB)/(DA-DB));
        const FVector P=Project(A), Q=Project(End);
        DrawLine(P.X,P.Y,Q.X,Q.Y,Index==0 && !InGame?Axis:(std::fmod(Index,5.0)!=0?Minor:Major),Index==0?2.f:1.f);
    };
    const double X0=std::floor(F.x/Step), Y0=std::floor(F.y/Step);
    for (int32 I=-32;I<=32;++I)
    {
        const double X=(X0+I)*Step, Y=(Y0+I)*Step;
        if (X>=MinX && X<=MaxX)
            Segment({X,MinY,F.z},{X,MaxY,F.z},X0+I,FLinearColor(.1f,.84f,.62f));
        if (Y>=MinY && Y<=MaxY)
            Segment({MinX,Y,F.z},{MaxX,Y,F.z},Y0+I,FLinearColor(1.f,.36f,.16f));
    }
    if (InGame || PC.bReference || PC.ViewerSession) return;
    const float CX=Canvas->ClipX*.5f,CY=Canvas->ClipY*.5f;
    DrawLine(CX-6,CY,CX+6,CY,FLinearColor::White,1.5f);
    DrawLine(CX,CY-6,CX,CY+6,FLinearColor::White,1.5f);
    const FString Caption=FString::Printf(TEXT("XYZ %.0f  %.0f  %.0f cm    |    Grid %.0f cm    |    Yaw %.0f    Pitch %.0f    Range %.0f"),
        F.x,F.y,F.z,Step,View.yaw,View.pitch,View.distance);
    DrawRect(FLinearColor(.01f,.02f,.04f,.88f),12,Canvas->ClipY-40,530,30);
    DrawText(Caption,FLinearColor::White,22,Canvas->ClipY-33);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSCameraTest,"RTS.Foundation.Camera",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSCameraTest::RunTest(const FString& Parameters)
{
    rts::CameraRig Rig;
    Rig.goTo({10,20,300});
    rts::CameraInput Input;
    Input.turn=1;
    for (int32 I=0;I<10;++I) Rig.update(Input,.1);
    const auto Eye=Rig.eye();
    const FVector Aim=FVector(Eye.x,Eye.y,Eye.z)+FRotator(Rig.pitch,Rig.yaw,0).Vector()*Rig.distance;
    TestTrue(TEXT("Unreal eye aims at the focus"),Aim.Equals(FVector(10,20,300),.001));
    Input={};
    Input.forward=1;
    Rig.update(Input,.1);
    TestTrue(TEXT("Forward after yaw"),Rig.focus.y>20 && FMath::IsNearlyEqual(Rig.focus.x,10.0));
    TestFalse(TEXT("Invalid focus"),Rig.goTo({0,0,100001}));
    return !HasAnyErrors();
}
#endif
