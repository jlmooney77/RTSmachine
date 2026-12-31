#include "RTSReplayViewer.h"
#include "RTSMatch.h"
#include "RTSAuthorityFiles.h"
#include "RTSVisuals.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"

namespace
{
struct FReplayPanel
{
    float Scale,Left,Top;
    FReplayPanel(float Width,float Height)
    {
        Scale=FMath::Max(.01f,FMath::Min(Width/920.f,Height/520.f));
        Left=(Width-824*Scale)*.5f;
        Top=Height-132*Scale;
    }
    static constexpr float X[]={16,102,200,286,405,467,530,593,656,726};
    static constexpr float Widths[]={80,92,80,80,56,57,57,57,57,82};
    static int Hit(float MouseX,float MouseY)
    {
        if (MouseY>=66 && MouseY<=100)
            for (int I=0;I<10;++I)
                if (MouseX>=X[I] && MouseX<X[I]+Widths[I]) return I;
        return INDEX_NONE;
    }
};
}

bool ARTSCommander::ProcessConsoleExec(const TCHAR* Cmd,FOutputDevice& Ar,UObject* Executor)
{
    if (LobbyView.Revision)
    {
        const TCHAR* LobbyCursor=Cmd;
        const FString CommandName=FParse::Token(LobbyCursor,false).ToLower();
        if (CommandName.StartsWith(TEXT("rts")) && CommandName!=TEXT("rtslobby") &&
            CommandName!=TEXT("rtsversion") && CommandName!=TEXT("rtsmatchinfo"))
        {
            SpatialMessage(TEXT("RTS lobby waiting for launch"));
            return true;
        }
    }
    if (ViewerSession)
    {
        const TCHAR* Cursor=Cmd;
        const FString Name=FParse::Token(Cursor,false).ToLower();
        if (Name.StartsWith(TEXT("rts")) && !Name.StartsWith(TEXT("rtsreplay")) &&
            Name!=TEXT("rtsaudio") && Name!=TEXT("rtsvolume") && Name!=TEXT("rtsmute") &&
            Name!=TEXT("rtseffects") && Name!=TEXT("rtseffectstats") &&
            Name!=TEXT("rtsanimation") && Name!=TEXT("rtsanimations") &&
            Name!=TEXT("rtsstatehash") && Name!=TEXT("rtscamera") &&
            Name!=TEXT("rtsfocus") && Name!=TEXT("rtsresetcamera"))
        {
            SpatialMessage(TEXT("RTS replay read-only. Use RTSReplayClose to return."));
            return true;
        }
    }
    return Super::ProcessConsoleExec(Cmd,Ar,Executor);
}

void ARTSCommander::RTSReplay() { OpenViewer(nullptr); }
void ARTSCommander::RTSReplayOpen(const FString& Slot) { OpenViewer(&Slot); }

void ARTSCommander::OpenViewer(const FString* Slot)
{
    if (ViewerSession) return SpatialMessage(TEXT("RTS replay already open"));
    if (GetNetMode()!=NM_Standalone) return SpatialMessage(TEXT("RTS replay requires standalone play"));
    auto* Match=SaveContext();
    if (!Match) return;
    if (Cinematic.active() || SequenceActor || bAwaitingStart || bStrategyOpen ||
        (Match->InputHistory && Match->InputHistory->active()))
        return SpatialMessage(TEXT("RTS replay unavailable. Finish setup and stop recording first."));
    rts::SimulationArchive::Bytes Bytes;
    if (Slot)
    {
        if (!RTSAuthorityFiles::ValidSlot(*Slot) ||
            !RTSAuthorityFiles::Read(RTSAuthorityFiles::HistoryPath(*Slot),Bytes,rts::CommandHistory::maxBytes))
            return SpatialMessage(TEXT("RTS replay file unavailable"));
    }
    else if (!Match->InputHistory || !Match->InputHistory->exportBytes(Bytes))
        return SpatialMessage(TEXT("RTS replay needs a completed recording"));

    auto Live=std::make_unique<rts::SimulationState>();
    CaptureState(*Match,*Live);
    auto Candidate=MakeShared<rts::ReplayViewer>();
    const int32 OwnerKey=GetPlayerState<APlayerState>()->GetPlayerId();
    if (!Candidate->open(std::move(Bytes),TCHAR_TO_UTF8(*Match->MatchMapKey()),*Live,OwnerKey))
        return SpatialMessage(TEXT("RTS replay rejected: check recording, map, content and seat"));
    ReplayMeshes=GetWorld()->SpawnActor<ARTSVisuals>();
    if (!ReplayMeshes) return SpatialMessage(TEXT("RTS replay visual setup failed"));
    if (Match->Rules)
        for (const auto& Type:Match->Rules->Types) ReplayMeshes->Configure(*Type);
    ViewerSession=Candidate;
    LiveRig=Rig;
    Match->ReplayOwner=this;
    if (Match->Presenter)
    {
        Match->Presenter->StopAudio();
        Match->Presenter->SetActorHiddenInGame(true);
    }
    bDraggingView=bPicking=bScrubbingReplay=false;
    ResetPad();
    SyncViewer();
    RTSReplayStatus();
}

void ARTSCommander::SyncViewer()
{
    ReplayMeshes->SetAnimationTick(ViewerSession->tick());
    const auto& Reports=ViewerSession->entities();
    const int32 OwnerKey=GetPlayerState<APlayerState>()->GetPlayerId();
    for (auto It=ReplayIds.CreateIterator();It;++It)
        if (!Reports.count(*It))
        {
            ReplayMeshes->Sync(*It,nullptr,OwnerKey);
            It.RemoveCurrent();
        }
    for (const auto& Entry:Reports)
    {
        ReplayMeshes->Sync(Entry.first,&Entry.second,OwnerKey);
        ReplayIds.Add(Entry.first);
    }
}

void ARTSCommander::TickViewer(float Delta)
{
    if (!ViewerSession || !ViewerSession->advance(Delta)) return;
    SyncViewer();
    if (!ViewerSession->playing()) RTSReplayStatus();
}

void ARTSCommander::RTSReplayClose()
{
    if (!ViewerSession) return;
    if (auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>())
    {
        Match->ReplayOwner.Reset();
        if (Match->Presenter) Match->Presenter->SetActorHiddenInGame(false);
    }
    if (ReplayMeshes) ReplayMeshes->Destroy();
    ReplayMeshes=nullptr;
    ReplayIds.Reset();
    ViewerSession.Reset();
    Rig=LiveRig;
    bDraggingView=bScrubbingReplay=false;
    SpatialMessage(TEXT("RTS replay closed"));
}

void ARTSCommander::RTSReplayStatus()
{
    if (!ViewerSession) return SpatialMessage(TEXT("RTS replay inactive"));
    const auto& View=*ViewerSession;
    SpatialMessage(FString::Printf(TEXT("RTS replay %s tick=%llu range=%llu-%llu speed=%.2f seat=%s visible=%d"),
        View.playing()?TEXT("playing"):TEXT("paused"),View.tick(),View.start(),View.end(),View.multiplier(),
        UTF8_TO_TCHAR(View.perspective().c_str()),ReplayIds.Num()));
}

void ARTSCommander::RTSReplayPlay()
{
    if (ViewerSession && ViewerSession->play()) SyncViewer();
    RTSReplayStatus();
}
void ARTSCommander::RTSReplayPause()
{
    if (ViewerSession) ViewerSession->pause();
    RTSReplayStatus();
}
void ARTSCommander::RTSReplaySeek(int64 TargetTick)
{
    if (!ViewerSession) return RTSReplayStatus();
    if (TargetTick<0 || !ViewerSession->seek(uint64(TargetTick)))
        return SpatialMessage(TEXT("RTS replay tick outside recording"));
    ReplayMeshes->SetAnimationTick(ViewerSession->tick(),true);
    SyncViewer();
    RTSReplayStatus();
}
void ARTSCommander::RTSReplayStep(int32 Direction)
{
    if (!ViewerSession) return RTSReplayStatus();
    if (Direction!=1 && Direction!=-1) return SpatialMessage(TEXT("RTS replay step requires 1 or -1"));
    const auto Tick=ViewerSession->tick();
    if ((Direction<0 && Tick==ViewerSession->start()) || (Direction>0 && Tick==ViewerSession->end()))
        return RTSReplayPause();
    RTSReplaySeek(int64(Tick)+Direction);
}
void ARTSCommander::RTSReplaySpeed(double Rate)
{
    if (ViewerSession && !ViewerSession->setSpeed(Rate))
        return SpatialMessage(TEXT("RTS replay speed must be 0.25 to 4"));
    RTSReplayStatus();
}

bool ARTSCommander::ViewerInput()
{
    auto& View=*ViewerSession;
    int32 Width=0,Height=0;
    GetViewportSize(Width,Height);
    const FReplayPanel Layout{float(Width),float(Height)};
    float MX=0,MY=0;
    const bool Cursor=GetMousePosition(MX,MY);
    const float X=(MX-Layout.Left)/Layout.Scale,Y=(MY-Layout.Top)/Layout.Scale;
    const bool Click=Cursor && WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if (Click && X>=12 && X<=812 && Y>=32 && Y<=62) bScrubbingReplay=true;
    if (bScrubbingReplay)
    {
        if (Cursor && View.scrub(FMath::Clamp((X-16.)/792.,0.,1.))) SyncViewer();
        bScrubbingReplay=IsInputKeyDown(EKeys::LeftMouseButton);
        return true;
    }
    const int Action=Click ? FReplayPanel::Hit(X,Y) : INDEX_NONE;
    auto Press=[this](FKey Key){ return WasInputKeyJustPressed(Key); };
    if (Action==9 || Press(EKeys::End) || Press(EKeys::Gamepad_FaceButton_Right)) { RTSReplayClose(); return true; }
    if (Action==1 || Press(EKeys::SpaceBar) || Press(EKeys::Gamepad_FaceButton_Bottom))
    {
        if (View.playing()) RTSReplayPause(); else RTSReplayPlay();
    }
    else if (Action==0 || Press(EKeys::Comma) || Press(EKeys::Gamepad_DPad_Left)) RTSReplayStep(-1);
    else if (Action==2 || Press(EKeys::Period) || Press(EKeys::Gamepad_DPad_Right)) RTSReplayStep(1);
    else if (Action==3 || Press(EKeys::BackSpace)) RTSReplaySeek(int64(View.start()));
    else if (Action>=4 && Action<=8) RTSReplaySpeed(.25*(1<<(Action-4)));
    else if (Press(EKeys::LeftBracket) || Press(EKeys::Gamepad_LeftShoulder))
        RTSReplaySpeed(FMath::Max(.25,View.multiplier()*.5));
    else if (Press(EKeys::RightBracket) || Press(EKeys::Gamepad_RightShoulder))
        RTSReplaySpeed(FMath::Min(4.,View.multiplier()*2));
    return Cursor && X>=0 && X<=824 && Y>=0 && Y<=114;
}

void ARTSDebugHUD::DrawReplay(const ARTSCommander& PC)
{
    if (PC.Preferences.data[rts::prefs::Grid]) DrawCameraGrid(PC);
    const auto& View=*PC.ViewerSession;
    const FReplayPanel Layout(Canvas->ClipX,Canvas->ClipY);
    const float S=Layout.Scale,L=Layout.Left,T=Layout.Top;
    const FLinearColor Ink(.006f,.016f,.035f,.96f),Panel(.032f,.075f,.116f),Mint(.17f,.90f,.72f),
        White(.88f,.95f,1),Muted(.47f,.66f,.80f),Gold(1,.68f,.26f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C){ DrawRect(C,L+X*S,T+Y*S,W*S,H*S); };
    auto Label=[&](const FString& Text,float X,float Y,float W,float Size,FLinearColor C)
    {
        float TW=0,TH=0;
        GetTextSize(Text,TW,TH);
        const float FontScale=FMath::Min(Size,W/FMath::Max(TW,1.f));
        DrawText(Text,C,L+(X+(W-TW*FontScale)*.5f)*S,T+(Y-TH*FontScale*.5f)*S,nullptr,FontScale*S);
    };
    Box(0,0,824,114,Ink);
    Box(0,0,4,114,Mint);
    Label(TEXT("REPLAY"),16,20,64,1.25f,Mint);
    Label(UTF8_TO_TCHAR(View.perspective().c_str()),88,20,108,1.08f,White);
    Label(FString::Printf(TEXT("TICK  %llu / %llu"),View.tick(),View.end()),204,20,158,1.02f,White);
    const double TicksPerSecond=FMath::Max(1,View.rate());
    Label(FString::Printf(TEXT("%.2fs / %.2fs"),double(View.tick()-View.start())/TicksPerSecond,
        double(View.end()-View.start())/TicksPerSecond),370,20,158,1.03f,Muted);
    Label(FString::Printf(TEXT("%d VISIBLE"),PC.ReplayIds.Num()),537,20,97,.96f,Muted);
    Label(FString::Printf(TEXT("%s   %.2fx"),View.playing()?TEXT("PLAYING"):View.tick()==View.end()?TEXT("END"):TEXT("PAUSED"),
        View.multiplier()),649,20,159,1.05f,Gold);
    const float Progress=float(View.fraction())*792;
    Box(16,44,792,5,Panel);
    Box(16,44,Progress,5,Mint);
    for (int I=0;I<=20;++I) Box(16+I*39.6f,51,1,I%5?3:7,Muted);
    Box(13+Progress,39,6,15,White);
    const TCHAR* Titles[]={TEXT("<  Tick"),View.playing()?TEXT("Pause"):TEXT("Play"),TEXT("Tick  >"),
        TEXT("Restart"),TEXT("0.25x"),TEXT("0.5x"),TEXT("1x"),TEXT("2x"),TEXT("4x"),TEXT("Close")};
    float MX=0,MY=0;
    const int Hover=PC.GetMousePosition(MX,MY)?Layout.Hit((MX-L)/S,(MY-T)/S):INDEX_NONE;
    for (int I=0;I<10;++I)
    {
        const bool Active=I==1 || (I>=4 && I<=8 && View.multiplier()==.25*(1<<(I-4)));
        Box(Layout.X[I],66,Layout.Widths[I],34,Active?Mint:Panel);
        if (I==Hover) Box(Layout.X[I],66,Layout.Widths[I],2,White);
        Label(Titles[I],Layout.X[I]+4,83,Layout.Widths[I]-8,1.03f,Active?Ink:White);
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSReplayViewerTest,"RTS.Foundation.ReplayViewer",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSReplayViewerTest::RunTest(const FString&)
{
    rts::SimulationState State;
    rts::CommandHistory Log;
    rts::SimulationArchive::Bytes Bytes;
    if (!State.participants.assign(1,"West") || !State.model.configure(20,{{1,0}}) ||
        !Log.begin(State,"Entry") || !State.model.submit({rts::Action::Spawn,1,1,0})) return false;
    State.model.advance(.125,[&]{ Log.afterTick(State.model,State.mission); },[&]{ Log.beforeTick(State.model); });
    rts::ReplayViewer View;
    if (!Log.exportBytes(Bytes) || !View.open(Bytes,"Entry",State,1)) return false;
    TestTrue(TEXT("Start paused at seed"),View.tick()==0 && View.entities().empty() && !View.playing());
    TestTrue(TEXT("Advance to end"),View.play() && View.advance(.2) && View.tick()==2 &&
        !View.playing() && View.entities().size()==1);
    TestTrue(TEXT("Rewind"),View.seek(0) && View.entities().empty() && State.model.time()==2);
    TestTrue(TEXT("Click targets"),FReplayPanel::Hit(119,75)==1 && FReplayPanel::Hit(780,76)==9 &&
        FReplayPanel::Hit(5,66)==INDEX_NONE);
    return true;
}
#endif
