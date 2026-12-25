#include "RTSMatch.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"

void ARTSMatch::AdvanceMissionState()
{
    if (Mission.state().empty() || Mission.waiting()) return;
    const auto Tick=Mission.elapsed(Simulation.time());
    for (const auto& Event:Mission.state().advance(Tick,Simulation.outcome().ended!=0))
        UE_LOG(LogTemp,Display,TEXT("Mission expiration id=%s tick=%llu count=%llu"),
            UTF8_TO_TCHAR(Event.id.c_str()),static_cast<unsigned long long>(Event.tick),
            static_cast<unsigned long long>(Event.occurrence));
}

void ARTSCommander::RTSVariables() { ServerMissionQuery(false,TEXT("")); }
void ARTSCommander::RTSVariable(const FString& Id) { ServerMissionQuery(false,Id); }
void ARTSCommander::RTSTimers() { ServerMissionQuery(true,TEXT("")); }
void ARTSCommander::RTSTimer(const FString& Id) { ServerMissionQuery(true,Id); }

void ARTSCommander::ServerMissionQuery_Implementation(bool bTimers,const FString& Id)
{
#if !UE_BUILD_SHIPPING
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS || Id.Len()>64) return;
    const auto& Runtime=Match->Mission;
    const auto& Seats=Runtime.definition().slots;
    std::string Seat;
    for (size_t I=0;I<Seats.size();++I)
        if (!Seats[I].passive && Runtime.owner(I)>=0 && Runtime.owner(I)==PS->GetPlayerId()) Seat=Seats[I].id;
    TArray<FString> Rows;
    Runtime.state().visit(bTimers,TCHAR_TO_UTF8(*Id),Seat,IsLocalController(),
        [&](const rts::StateField& Field,const rts::MissionValue* Value,const rts::Countdown* Clock)
    {
        const FString Name=UTF8_TO_TCHAR(Field.id.c_str());
        if (Value)
        {
            const auto Text=rts::valueText(*Value);
            FString Line=FString::Printf(TEXT("Mission variable %s=%s"),*Name,UTF8_TO_TCHAR(Text.c_str()));
            if (const auto* Entity=std::get_if<rts::EntityRef>(Value))
                Line+=FString::Printf(TEXT(" entity=%llu"),static_cast<unsigned long long>(Runtime.resolve(Entity->key)));
            if (const auto* PlayerRef=std::get_if<rts::PlayerRef>(Value))
                for (size_t I=0;I<Seats.size();++I)
                    if (rts::missionKey(Seats[I].id)==PlayerRef->key)
                        Line+=FString::Printf(TEXT(" player=%d"),Runtime.owner(I));
            Rows.Add(Line);
        }
        else
        {
            const TCHAR* Phases[]={TEXT("stopped"),TEXT("running"),TEXT("paused"),TEXT("expired")};
            Rows.Add(FString::Printf(TEXT("Mission timer %s %s remaining=%d period=%d fires=%llu"),
                *Name,Phases[static_cast<int>(Clock->phase)],Clock->remaining,Clock->period,
                static_cast<unsigned long long>(Clock->fires)));
        }
    });
    if (Rows.IsEmpty()) Rows.Add(TEXT("Mission field unavailable"));
    ClientMissionReport(Rows);
#endif
}

void ARTSCommander::ClientMissionReport_Implementation(const TArray<FString>& Rows)
{
    for (const auto& Row:Rows) SpatialMessage(Row);
}

void ARTSCommander::ChangeVariable(const FString& Id,const FString& Text,bool bAdd)
{
    auto* Match=Diagnostics();
    if (!Match) return;
    if (Match->Mission.waiting() || !Match->Mission.state().set(TCHAR_TO_UTF8(*Id),TCHAR_TO_UTF8(*Text),bAdd))
        return SpatialMessage(TEXT("Mission variable change rejected"));
    RTSVariable(Id);
}

void ARTSCommander::RTSSetVariable(const FString& Id,const FString& Value) { ChangeVariable(Id,Value,false); }
void ARTSCommander::RTSAddVariable(const FString& Id,const FString& Delta) { ChangeVariable(Id,Delta,true); }

void ARTSCommander::ChangeTimer(const FString& Id,rts::TimerAction Action,int32 Ticks)
{
    auto* Match=Diagnostics();
    if (!Match) return;
    if (Match->Mission.waiting() || !Match->Mission.state().control(TCHAR_TO_UTF8(*Id),Action,Ticks))
        return SpatialMessage(TEXT("Mission timer change rejected"));
    RTSTimer(Id);
}

void ARTSCommander::RTSStartTimer(const FString& Id,int32 Ticks) { ChangeTimer(Id,rts::TimerAction::Start,Ticks); }
void ARTSCommander::RTSStopTimer(const FString& Id) { ChangeTimer(Id,rts::TimerAction::Stop); }
void ARTSCommander::RTSPauseTimer(const FString& Id) { ChangeTimer(Id,rts::TimerAction::Pause); }
void ARTSCommander::RTSResumeTimer(const FString& Id) { ChangeTimer(Id,rts::TimerAction::Resume); }
void ARTSCommander::RTSResetTimer(const FString& Id) { ChangeTimer(Id,rts::TimerAction::Reset); }
