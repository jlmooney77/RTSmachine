#include "RTSCommandHistory.h"
#include "RTSMatch.h"
#include "RTSAuthorityFiles.h"
#include "Misc/AutomationTest.h"

namespace
{
FString HistoryPath(const FString& Slot)
{
    return FPaths::ProjectSavedDir()/TEXT("CommandHistory")/(TEXT("history_")+Slot.ToLower()+TEXT(".rtsh"));
}

FString HistoryReport(const rts::HistoryResult& Result)
{
    if (Result.verified())
        return FString::Printf(TEXT("RTS history verified tick=%llu inputs=%llu hash=%016llX"),
            Result.tick,Result.orders,Result.actual);
    if (Result.status==rts::HistoryResult::Status::Diverged)
        return FString::Printf(TEXT("RTS history diverged tick=%llu stage=%s expected=%016llX actual=%016llX"),
            Result.tick,UTF8_TO_TCHAR(Result.stage),Result.expected,Result.actual);
    return TEXT("RTS history rejected: invalid or incompatible recording");
}
}

void ARTSMatch::BeforeHistoryTick()
{
    if (InputHistory) InputHistory->beforeTick(Simulation);
}

void ARTSMatch::FinishSimulationTick()
{
    AdvanceMissionState();
    if (!InputHistory || !InputHistory->active()) return;
    InputHistory->afterTick(Simulation,Mission);
    if (InputHistory->truncated())
        UE_LOG(LogTemp,Warning,TEXT("RTS history stopped at tick=%llu (capacity or discontinuity)"),InputHistory->lastTick());
}

void ARTSCommander::RTSHistoryStart()
{
    auto* Match=Diagnostics();
    if (!Match) return;
    if (Match->InputHistory && Match->InputHistory->active()) return SpatialMessage(TEXT("RTS history already recording"));
    auto Seed=std::make_unique<rts::SimulationState>();
    CaptureState(*Match,*Seed);
    auto Recorder=MakeShared<rts::CommandHistory>();
    if (!Recorder->begin(*Seed,TCHAR_TO_UTF8(*Match->MissionMap())))
        return SpatialMessage(TEXT("RTS history requires a running or paused match"));
    Match->InputHistory=Recorder;
    SpatialMessage(FString::Printf(TEXT("RTS history recording tick=%llu"),Recorder->startTick()));
}

void ARTSCommander::RTSHistoryStop()
{
    auto* Match=Diagnostics();
    if (!Match) return;
    if (Match->InputHistory) Match->InputHistory->stop();
    RTSHistory();
}

void ARTSCommander::RTSHistory()
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    const auto& Recorder=Match->InputHistory;
    if (!Recorder) return SpatialMessage(TEXT("RTS history empty"));
    SpatialMessage(FString::Printf(TEXT("RTS history %s start=%llu end=%llu inputs=%llu"),
        Recorder->active()?TEXT("active"):Recorder->truncated()?TEXT("limited"):TEXT("stopped"),
        Recorder->startTick(),Recorder->lastTick(),Recorder->inputs()));
    for (const auto& Row:Recorder->tail())
        SpatialMessage(FString(TEXT("RTS history input "))+UTF8_TO_TCHAR(Row.c_str()));
}

void ARTSCommander::RTSHistorySave(const FString& Slot)
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    if (!RTSAuthorityFiles::ValidSlot(Slot)) return SpatialMessage(TEXT("RTS invalid history slot"));
    rts::SimulationArchive::Bytes Bytes;
    if (!Match->InputHistory || !Match->InputHistory->exportBytes(Bytes))
        return SpatialMessage(TEXT("RTS history needs a completed tick"));
    if (!RTSAuthorityFiles::Write(HistoryPath(Slot),Bytes))
        return SpatialMessage(TEXT("RTS history write failed"));
    SpatialMessage(FString::Printf(TEXT("RTS history saved slot=%s bytes=%llu"),*Slot.ToLower(),uint64(Bytes.size())));
}

void ARTSCommander::RTSHistoryVerify() { VerifyHistory(nullptr); }
void ARTSCommander::RTSHistoryVerifyFile(const FString& Slot) { VerifyHistory(&Slot); }

void ARTSCommander::VerifyHistory(const FString* Slot)
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    rts::SimulationArchive::Bytes Bytes;
    if (Slot)
    {
        if (!RTSAuthorityFiles::ValidSlot(*Slot) ||
            !RTSAuthorityFiles::Read(HistoryPath(*Slot),Bytes,rts::CommandHistory::maxBytes))
            return SpatialMessage(TEXT("RTS history file unavailable"));
    }
    else if (!Match->InputHistory || !Match->InputHistory->exportBytes(Bytes))
        return SpatialMessage(TEXT("RTS history needs a completed tick"));
    auto Current=std::make_unique<rts::SimulationState>();
    CaptureState(*Match,*Current);
    SpatialMessage(HistoryReport(rts::CommandHistory::verifyBytes(Bytes,TCHAR_TO_UTF8(*Match->MissionMap()),
        rts::SimulationArchive::content(*Current))));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSCommandHistoryTest,"RTS.Foundation.CommandHistory",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSCommandHistoryTest::RunTest(const FString&)
{
    rts::SimulationState State;
    auto& Game=State.model;
    rts::CommandHistory Recorder;
    rts::SimulationArchive::Bytes Data;
    if (!Game.configure(20,{{1,0}}) || !Recorder.begin(State,"Map") ||
        !Game.submit({rts::Action::Spawn,1,1,0})) return false;
    Game.advance(.125,[&]{ Recorder.afterTick(Game,State.mission); },[&]{ Recorder.beforeTick(Game); });
    if (!Recorder.exportBytes(Data)) return false;
    const auto Signature=rts::SimulationArchive::content(State);
    const auto Result=rts::CommandHistory::verifyBytes(Data,"Map",Signature);
    TestTrue(TEXT("Reproduce both catch-up ticks"),Result.verified() && Result.tick==2 &&
        Result.orders==1 && Result.actual==Game.diagnosticHash());
    Data.pop_back();
    TestFalse(TEXT("Reject truncation"),rts::CommandHistory::verifyBytes(Data,"Map",Signature).verified());
    return true;
}
#endif
