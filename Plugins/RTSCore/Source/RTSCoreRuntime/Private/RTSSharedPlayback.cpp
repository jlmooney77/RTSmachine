#include "RTSSharedPlayback.h"
#include "RTSMatch.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

void ARTSMatch::StartShared(const rts::OpeningCamera& Opening)
{
    FinishShared(rts::CameraState::Interrupted);
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (auto* PC=Cast<ARTSCommander>(It->Get()); IsValid(PC) && PC->Player && !PC->CampaignSeat.IsEmpty())
            Viewers.Add(PC);
    double Duration=0;
    for (const auto& Shot:Opening.shots) Duration+=Shot.seconds;
    if (!Shared.begin(Viewers.Num(),GetWorld()->GetTimeSeconds(),Duration))
    {
        Viewers.Reset();
        return;
    }
    SharedToken=FGuid::NewGuid();
    UE_LOG(LogTemp,Display,TEXT("Shared opening authority token=%s players=%d duration=%.2f"),
        *SharedToken.ToString(),Viewers.Num(),Duration);
}

void ARTSCommander::ServerPlaybackReady_Implementation(FGuid Token)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match || !Token.IsValid() || Match->SharedToken!=Token) return;
    const int32 Seat=Match->Viewers.IndexOfByPredicate([this](const auto& PC){return PC.Get()==this;});
    if (Match->Shared.prepare(Seat,GetWorld()->GetTimeSeconds()) && Match->Shared.start()>=0)
        Match->SendClock();
}

void ARTSCommander::ServerSkipVote_Implementation(FGuid Token)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match || !Token.IsValid() || Match->SharedToken!=Token) return;
    const int32 Seat=Match->Viewers.IndexOfByPredicate([this](const auto& PC){return PC.Get()==this;});
    if (!Match->Shared.vote(Seat,GetWorld()->GetTimeSeconds()))
    {
        // A client clock can be slightly ahead of the server. Permit a retry.
        if (Seat!=INDEX_NONE && Match->Shared.start()>GetWorld()->GetTimeSeconds())
            ClientPlaybackClock(Token,Match->Shared.start(),Match->Shared.voted(),Match->Viewers.Num());
        return;
    }
    Match->SendClock();
}

void ARTSMatch::SendClock()
{
    for (const auto& Viewer:Viewers)
        if (auto* PC=Viewer.Get()) PC->ClientPlaybackClock(SharedToken,Shared.start(),Shared.voted(),Viewers.Num());
}

void ARTSMatch::TickShared()
{
    for (const auto& Viewer:Viewers)
        if (!Viewer.IsValid() || !Viewer->Player)
            return FinishShared(rts::CameraState::Interrupted);
    const auto State=Shared.status(GetWorld()->GetTimeSeconds());
    if (State!=rts::CameraState::Playing) FinishShared(State);
}

void ARTSMatch::FinishShared(rts::CameraState Reason)
{
    if (!SharedToken.IsValid()) return;
    for (const auto& Viewer:Viewers)
        if (auto* PC=Viewer.Get()) PC->ClientPlaybackEnd(SharedToken,static_cast<uint8>(Reason));
    SharedToken.Invalidate();
    Shared={};
    Viewers.Reset();
}

void ARTSCommander::ResetSharedCamera()
{
    PlaybackToken.Invalidate();
    PlaybackStart=-1;
    PlaybackElapsed=PlaybackDuration=PlaybackWait=0;
    PlaybackVotes=PlaybackTotal=0;
    bVoted=false;
}

void ARTSCommander::ClientPlaybackClock_Implementation(FGuid Token,double Start,int32 Votes,int32 Total)
{
    if (!Token.IsValid() || Token!=PlaybackToken) return;
    if (PlaybackStart<0)
    {
        const auto* State=GetWorld()->GetGameState();
        const auto* PS=GetPlayerState<APlayerState>();
        const double Local=GetWorld()->GetTimeSeconds();
        PlaybackStart=HasAuthority()?Start:rts::SharedPlayback::localStart(Local,
            State?State->GetServerWorldTimeSeconds():Start-rts::SharedPlayback::lead,
            Start,PS?PS->GetPingInMilliseconds():0.);
    }
    else if (Votes==PlaybackVotes) bVoted=false;
    PlaybackVotes=Votes;
    PlaybackTotal=Total;
    UE_LOG(LogTemp,Display,TEXT("Shared opening clock token=%s start=%.3f votes=%d/%d"),
        *Token.ToString(),Start,Votes,Total);
}

void ARTSCommander::ClientPlaybackEnd_Implementation(FGuid Token,uint8 Reason)
{
    if (!Token.IsValid() || Token!=PlaybackToken) return;
    const auto State=static_cast<rts::CameraState>(Reason);
    UE_LOG(LogTemp,Display,TEXT("Shared opening end token=%s state=%s elapsed=%.3f"),
        *Token.ToString(),UTF8_TO_TCHAR(rts::cameraStateName(State)),PlaybackElapsed);
    StopCinematic(State);
    ResetSharedCamera();
    OpeningSequence.clear();
    OpeningAsset.Reset();
    OpeningDialogue.clear();
}

FString ARTSCommander::PlaybackPrompt() const
{
    if (!PlaybackToken.IsValid()) return TEXT("Space / A / Cross   Return to command");
    if (PlaybackElapsed<=0) return TEXT("Waiting for commanders");
    return FString::Printf(TEXT("%s   |   Skip votes %d/%d"),
        bVoted?TEXT("Vote submitted"):TEXT("Space / A / Cross   Vote to skip"),PlaybackVotes,PlaybackTotal);
}

void ARTSCommander::RTSCinematicSkip()
{
    if (!PlaybackToken.IsValid()) return StopCinematic(rts::CameraState::Skipped);
    if (bVoted || PlaybackElapsed<=0) return;
    bVoted=true;
    ServerSkipVote(PlaybackToken);
}

void ARTSCommander::TickSharedCamera(float DeltaTime)
{
    PlaybackWait+=DeltaTime;
    if (PlaybackWait>PlaybackDuration+12)
        return ClientPlaybackEnd(PlaybackToken,static_cast<uint8>(rts::CameraState::Interrupted));
    if (PlaybackStart<0) return;
    // Hold the last frame until the server sends the terminal event.
    const double Previous=PlaybackElapsed;
    PlaybackElapsed=FMath::Clamp(GetWorld()->GetTimeSeconds()-PlaybackStart,Previous,PlaybackDuration-.0001);
    if (PlaybackElapsed<=Previous) return;
    if (bDialoguePlaying) UpdateDialogue(PlaybackElapsed);
    if (SequenceTimeout>0) TickSequence(DeltaTime);
    else
    {
        const auto Before=Cinematic.number();
        bool Visible=false;
        if (Cinematic.advance(PlaybackElapsed-Previous,Rig,Visible)) RestoreCamera(Visible);
        else if (Before!=Cinematic.number()) RTSCinematicStatus();
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (PlaybackElapsed>1 && !bVoted && FParse::Param(FCommandLine::Get(),TEXT("RTSVoteSmoke")))
        RTSCinematicSkip();
#endif
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSSharedPlaybackTest,"RTS.Foundation.SharedPlayback",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSSharedPlaybackTest::RunTest(const FString&)
{
    rts::SharedPlayback Group;
    TestTrue(TEXT("First player waits"),Group.begin(2,1,6) && Group.prepare(0,2) && Group.start()<0);
    TestTrue(TEXT("Second schedules"),Group.prepare(1,3) && Group.start()>3);
    TestTrue(TEXT("One vote per seat"),Group.vote(1,4) && !Group.vote(1,5) && !Group.vote(2,5));
    TestTrue(TEXT("Both required"),Group.status(5)==rts::CameraState::Playing &&
             Group.vote(0,5) && Group.status(5)==rts::CameraState::Skipped);
    return true;
}
#endif
