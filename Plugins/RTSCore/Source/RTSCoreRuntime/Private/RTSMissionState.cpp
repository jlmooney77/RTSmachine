#include "RTSMissionState.h"
#include "RTSMatch.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"

namespace
{
FString ObjectiveLine(const rts::MissionRuntime& Runtime,size_t I)
{
    const auto& Spec=Runtime.definition().objectives[I];
    const auto& Progress=Runtime.objective(I);
    const TCHAR* Phases[]={TEXT("locked"),TEXT("active"),TEXT("completed"),TEXT("failed")};
    const TCHAR* Reason=Progress.blocked ? TEXT(" prerequisite") :
        Progress.phase==rts::ObjectivePhase::Failed ? TEXT(" timeout") : TEXT("");
    return FString::Printf(TEXT("Mission objective %s %s %d/%d %s tick=%llu%s slot=%s | %s"),
        UTF8_TO_TCHAR(Spec.id.c_str()),Phases[static_cast<int>(Progress.phase)],Progress.count,Spec.target,
        Spec.optional?TEXT("optional"):TEXT("required"),static_cast<unsigned long long>(Progress.changed),Reason,
        UTF8_TO_TCHAR(Spec.slot.c_str()),UTF8_TO_TCHAR(Spec.title.c_str()));
}
}

void ARTSCommander::RTSObjectives() { RTSObjective(TEXT("")); }
void ARTSCommander::RTSObjective(const FString& Id)
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    const auto& Runtime=Match->Mission;
    const auto& Specs=Runtime.definition().objectives;
    const auto Key=rts::missionKey(TCHAR_TO_UTF8(*Id));
    bool Found=false;
    for (size_t I=0;I<Specs.size();++I)
        if (Key.empty() || rts::missionKey(Specs[I].id)==Key)
        {
            SpatialMessage(ObjectiveLine(Runtime,I));
            Found=true;
        }
    if (!Found) SpatialMessage(TEXT("Mission objective unavailable"));
}

void ARTSCommander::RTSRegions() { RTSRegion(TEXT("")); }
void ARTSCommander::RTSRegion(const FString& Id)
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    const auto& Runtime=Match->Mission;
    const auto& Specs=Runtime.definition().regions;
    const auto Key=rts::missionKey(TCHAR_TO_UTF8(*Id));
    bool Found=false;
    for (size_t I=0;I<Specs.size();++I)
    {
        const auto& Spec=Specs[I];
        if (!Key.empty() && rts::missionKey(Spec.id)!=Key) continue;
        Found=true;
        const auto& State=Runtime.regions().at(I);
        FString Members;
        for (const auto Entity:State.members)
        {
            if (Members.Len()>200) { Members+=TEXT(" ..."); break; }
            Members+=FString::Printf(TEXT(" #%llu"),static_cast<unsigned long long>(Entity));
        }
        SpatialMessage(FString::Printf(TEXT("Mission region %s occupants=%d entries=%llu exits=%llu%s"),
            UTF8_TO_TCHAR(Spec.id.c_str()),static_cast<int32>(State.members.size()),
            static_cast<unsigned long long>(State.entries),static_cast<unsigned long long>(State.exits),*Members));
        if (!Key.empty())
        {
            const auto& A=Spec.box.lower;
            const auto& B=Spec.box.upper;
            SpatialMessage(FString::Printf(TEXT("Bounds (%g,%g,%g) to (%g,%g,%g) slot=%s type=%d"),
                A.x,A.y,A.z,B.x,B.y,B.z,Spec.slot.empty()?TEXT("*"):UTF8_TO_TCHAR(Spec.slot.c_str()),Spec.type));
        }
    }
    if (!Found) SpatialMessage(TEXT("Mission region unavailable"));
}

void ARTSCommander::RTSTriggers() { RTSTrigger(TEXT("")); }
void ARTSCommander::RTSTrigger(const FString& Id)
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    const auto& Runtime=Match->Mission;
    const auto& Specs=Runtime.definition().triggers;
    const auto Key=rts::missionKey(TCHAR_TO_UTF8(*Id));
    bool Found=false;
    for (size_t I=0;I<Specs.size();++I)
    {
        const auto& Spec=Specs[I];
        if (!Key.empty() && rts::missionKey(Spec.id)!=Key) continue;
        Found=true;
        const auto& Status=Runtime.triggers().at(I);
        SpatialMessage(FString::Printf(TEXT("Mission trigger %s fired=%llu pending=%llu skipped=%llu errors=%llu mode=%s delay=%d"),
            UTF8_TO_TCHAR(Spec.id.c_str()),static_cast<unsigned long long>(Status.fired),
            static_cast<unsigned long long>(Status.pending),static_cast<unsigned long long>(Status.skipped),
            static_cast<unsigned long long>(Status.errors),Spec.once?TEXT("once"):TEXT("repeat"),Spec.delay));
    }
    if (!Found) SpatialMessage(TEXT("Mission trigger unavailable"));
}

void ARTSCommander::ClientMissionNotice_Implementation(const FString& Message)
{
    MissionNotice=Message;
    MissionNoticeUntil=GetWorld()->GetTimeSeconds()+5.;
    SpatialMessage(TEXT("Mission notice ")+Message);
}

void ARTSCommander::RTSGroups()
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    const auto& Groups=Match->Mission.actions().groups();
    if (Match->Mission.definition().groups.empty()) return SpatialMessage(TEXT("No mission groups"));
    for (const auto& Group:Match->Mission.definition().groups)
    {
        FString Members;
        const auto Found=Groups.find(rts::missionKey(Group.id));
        if (Found!=Groups.end())
            for (const auto Id:Found->second)
                if (Match->Simulation.state().count(Id))
                    Members+=FString::Printf(TEXT(" #%llu"),static_cast<unsigned long long>(Id));
        SpatialMessage(FString::Printf(TEXT("Mission group %s slot=%s live%s"),
            UTF8_TO_TCHAR(Group.id.c_str()),UTF8_TO_TCHAR(Group.slot.c_str()),Members.IsEmpty()?TEXT(" none"):*Members));
    }
}

void ARTSMatch::AdvanceMissionState()
{
    if (Mission.waiting()) return;
    const bool UpdatedRegions=!Mission.definition().regions.empty() && Mission.advanceRegions(Simulation);
    auto LogRegions=[&](size_t Begin)
    {
        const TCHAR* Causes[]={TEXT("spawn"),TEXT("travel"),TEXT("teleport"),TEXT("remove")};
        const auto& Crossings=Mission.regions().events();
        for (size_t I=Begin;I<Crossings.size();++I)
        {
            const auto& Crossing=Crossings[I];
            const auto& Spec=Mission.definition().regions[Crossing.region];
            UE_LOG(LogTemp,Display,TEXT("Mission crossing %s %s entity=%llu tick=%llu cause=%s owner=%d type=%d"),
                UTF8_TO_TCHAR(Spec.id.c_str()),Crossing.entered?TEXT("enter"):TEXT("exit"),
                static_cast<unsigned long long>(Crossing.entity),static_cast<unsigned long long>(Crossing.tick),
                Causes[static_cast<int>(Crossing.cause)],Crossing.owner,Crossing.type);
        }
    };
    if (UpdatedRegions) LogRegions(0);
    if (!Mission.definition().objectives.empty())
    {
        Mission.advanceObjectives(Simulation);
        for (size_t I=0;I<Mission.definition().objectives.size();++I)
            if (Mission.objective(I).changed==Mission.elapsed(Simulation.time()))
                UE_LOG(LogTemp,Display,TEXT("%s"),*ObjectiveLine(Mission,I));
    }
    if (Mission.state().empty() && Mission.definition().triggers.empty() && Mission.definition().outcomes.empty()) return;
    const auto Tick=Mission.elapsed(Simulation.time());
    const auto Expired=Mission.state().advance(Tick,Simulation.outcome().ended!=0);
    for (const auto& Event:Expired)
        UE_LOG(LogTemp,Display,TEXT("Mission expiration id=%s tick=%llu count=%llu"),
            UTF8_TO_TCHAR(Event.id.c_str()),static_cast<unsigned long long>(Event.tick),
            static_cast<unsigned long long>(Event.occurrence));
    const auto Before=Mission.regions().events().size();
    const bool Advanced=Mission.advanceTriggers(Simulation,Expired);
    const bool Finished=Mission.resolveMissionOutcome(Simulation,Expired);
    if (Advanced)
    {
        if (Mission.regions().events().size()>Before) LogRegions(Before);
        for (const auto& Message:Mission.actions().messages())
            for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
            {
                auto* PC=Cast<ARTSCommander>(It->Get());
                const auto* PS=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
                if (!PS || PS->GetPlayerId()!=Message.player) continue;
                if (Message.text.empty()) PC->ClientFunds(BalanceFor(Message.player),TEXT("Mission balance"));
                else PC->ClientMissionNotice(UTF8_TO_TCHAR(Message.text.c_str()));
            }
        for (const auto& Entry:Mission.triggers().trace())
        {
            const auto& Rule=Mission.definition().triggers[Entry.rule];
            UE_LOG(LogTemp,Display,TEXT("Mission trigger %s %s tick=%llu due=%llu source=%s"),
                UTF8_TO_TCHAR(Rule.id.c_str()),UTF8_TO_TCHAR(Entry.result.c_str()),
                static_cast<unsigned long long>(Entry.tick),static_cast<unsigned long long>(Entry.due),
                UTF8_TO_TCHAR(Rule.source.c_str()));
        }
    }
    if (Finished)
        UE_LOG(LogTemp,Display,TEXT("Mission outcome rule=%s tick=%llu"),
            UTF8_TO_TCHAR(Simulation.outcome().rule.c_str()),static_cast<unsigned long long>(Tick));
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
