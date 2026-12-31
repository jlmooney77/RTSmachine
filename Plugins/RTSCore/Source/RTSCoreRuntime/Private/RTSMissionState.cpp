#include "RTSMissionState.h"
#include "RTSMatch.h"
#include "RTSCommandHistory.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Net/UnrealNetwork.h"
#include "Misc/CommandLine.h"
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
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSNoticeProbe")))
    {
        FString Markers;
        for (const auto& Row:MissionView.Rows)
            if (Row.bMarker && Row.Phase==1) Markers+=Row.Id+TEXT(",");
        UE_LOG(LogTemp,Display,TEXT("RTS notice view markers=[%s] message=%s"),*Markers,*Message);
    }
#endif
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
    const auto SummaryForTick=Mission.advanceTick(Simulation);
    auto LogRegions=[&](size_t Begin,size_t End)
    {
        const TCHAR* Causes[]={TEXT("spawn"),TEXT("travel"),TEXT("teleport"),TEXT("remove")};
        const auto& Crossings=Mission.regions().events();
        for (size_t I=Begin;I<End;++I)
        {
            const auto& Crossing=Crossings[I];
            const auto& Spec=Mission.definition().regions[Crossing.region];
            UE_LOG(LogTemp,Display,TEXT("Mission crossing %s %s entity=%llu tick=%llu cause=%s owner=%d type=%d"),
                UTF8_TO_TCHAR(Spec.id.c_str()),Crossing.entered?TEXT("enter"):TEXT("exit"),
                static_cast<unsigned long long>(Crossing.entity),static_cast<unsigned long long>(Crossing.tick),
                Causes[static_cast<int>(Crossing.cause)],Crossing.owner,Crossing.type);
        }
    };
    if (SummaryForTick.regions) LogRegions(0,SummaryForTick.beforeTriggers);
    if (!Mission.definition().objectives.empty())
    {
        for (size_t I=0;I<Mission.definition().objectives.size();++I)
            if (Mission.objective(I).changed==Mission.elapsed(Simulation.time()))
                UE_LOG(LogTemp,Display,TEXT("%s"),*ObjectiveLine(Mission,I));
    }
    if (Mission.state().empty() && Mission.definition().triggers.empty() && Mission.definition().outcomes.empty()) return;
    const auto Tick=Mission.elapsed(Simulation.time());
    for (const auto& Event:SummaryForTick.expired)
        UE_LOG(LogTemp,Display,TEXT("Mission expiration id=%s tick=%llu count=%llu"),
            UTF8_TO_TCHAR(Event.id.c_str()),static_cast<unsigned long long>(Event.tick),
            static_cast<unsigned long long>(Event.occurrence));
    if (SummaryForTick.triggers)
    {
        LogRegions(SummaryForTick.beforeTriggers,Mission.regions().events().size());
        // Triggers can change an objective and announce it in the same tick.
        // Publish the filtered view before local notice delivery instead of
        // waiting for the periodic timer refresh. Keep balance-only ticks cheap.
        if (Mission.definition().schema==2)
        {
            for (const auto& Message:Mission.actions().messages())
                if (!Message.text.empty())
                {
                    RefreshMissionViews();
                    ViewDelay=.25f;
                    break;
                }
        }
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
    if (SummaryForTick.finished)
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
    if (Match->InputHistory) Match->InputHistory->variable(TCHAR_TO_UTF8(*Id),TCHAR_TO_UTF8(*Text),bAdd);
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
    if (Match->InputHistory) Match->InputHistory->timer(TCHAR_TO_UTF8(*Id),Action,Ticks);
    RTSTimer(Id);
}

void ARTSCommander::RTSStartTimer(const FString& Id,int32 Ticks) { ChangeTimer(Id,rts::TimerAction::Start,Ticks); }
void ARTSCommander::RTSStopTimer(const FString& Id) { ChangeTimer(Id,rts::TimerAction::Stop); }
void ARTSCommander::RTSPauseTimer(const FString& Id) { ChangeTimer(Id,rts::TimerAction::Pause); }
void ARTSCommander::RTSResumeTimer(const FString& Id) { ChangeTimer(Id,rts::TimerAction::Resume); }
void ARTSCommander::RTSResetTimer(const FString& Id) { ChangeTimer(Id,rts::TimerAction::Reset); }

namespace
{
constexpr int32 MissionRowsPerPage=5;

FRTSMissionView MakeView(const rts::MissionRuntime& Runtime,int32 Player,uint64 Tick,bool Finished,bool Paused)
{
    FRTSMissionView View;
    View.MissionId=UTF8_TO_TCHAR(Runtime.definition().id.c_str());
    View.Status=Runtime.waiting() ? TEXT("WAITING") : Finished ? TEXT("FINISHED") : Paused ? TEXT("PAUSED") : TEXT("LIVE");
    Runtime.visitView(Player,[&](const rts::ObjectiveSpec& Spec,const rts::ObjectiveProgress& Progress,bool Marked)
    {
        const TCHAR* Names[]={TEXT("Locked"),TEXT("Active"),TEXT("Completed"),TEXT("Failed")};
        auto& Row=View.Rows.AddDefaulted_GetRef();
        Row.Id=UTF8_TO_TCHAR(Spec.id.c_str());
        Row.Label=FString(UTF8_TO_TCHAR(Spec.title.c_str())).Left(80);
        Row.Phase=static_cast<int32>(Progress.phase);
        Row.Detail=FString::Printf(TEXT("%s  %d/%d%s"),Progress.blocked ? TEXT("Blocked") : Names[Row.Phase],
            Progress.count,Spec.target,Spec.optional ? TEXT("  Optional") : TEXT(""));
        if (Spec.limit && Progress.phase==rts::ObjectivePhase::Active)
            Row.Detail+=FString::Printf(TEXT("  %llu ticks"),static_cast<unsigned long long>(Progress.started+Spec.limit-Tick));
        Row.bMarker=Marked;
        if (Marked) Row.Position=FVector(Spec.marker.x,Spec.marker.y,Spec.marker.z);
    },[&](const rts::StateField& Field,const rts::MissionValue* Value,const rts::Countdown* Clock)
    {
        const FString Id=UTF8_TO_TCHAR(Field.id.c_str());
        if (Value)
        {
            const auto Text=rts::valueText(*Value);
            View.Variables.Add(Id+TEXT("=")+UTF8_TO_TCHAR(Text.c_str()));
            // This callback only receives fields visible to the current player.
            const auto* Number=std::get_if<std::int32_t>(Value);
            if (!Finished && Number)
            {
                for (const auto& Area:Runtime.definition().regions)
                {
                    if (Area.markerVariable.empty() || Area.markerValue!=*Number ||
                        rts::missionKey(Area.markerVariable)!=rts::missionKey(Field.id)) continue;
                    const auto& A=Area.box.lower;
                    const auto& B=Area.box.upper;
                    auto& Gate=View.Rows.AddDefaulted_GetRef();
                    Gate.Id=UTF8_TO_TCHAR(Area.id.c_str());
                    Gate.Label=TEXT("Reach ")+Gate.Id;
                    Gate.Position=FVector(A.x+B.x,A.y+B.y,A.z+B.z)*.5;
                    Gate.Detail=FString::Printf(TEXT("Checkpoint  %.0f, %.0f, %.0f"),Gate.Position.X,Gate.Position.Y,Gate.Position.Z);
                    Gate.Phase=static_cast<int32>(rts::ObjectivePhase::Active);
                    Gate.bMarker=true;
                }
            }
            return;
        }
        const TCHAR* Phases[]={TEXT("Stopped"),TEXT("Running"),TEXT("Paused"),TEXT("Expired")};
        auto& Row=View.Rows.AddDefaulted_GetRef();
        Row.Id=Id;
        Row.Label=Id;
        Row.Detail=FString::Printf(TEXT("%s  %d ticks"),Phases[static_cast<int32>(Clock->phase)],Clock->remaining);
    });
    return View;
}
}

void ARTSCommander::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ARTSCommander,MissionView,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ARTSCommander,PrivateView,COND_OwnerOnly);
}

void ARTSMatch::RefreshMissionViews()
{
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* PC=Cast<ARTSCommander>(It->Get());
        const auto* PS=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
        if (!PS) continue;
        auto Next=MakeView(Mission,PS->GetPlayerId(),Mission.elapsed(Simulation.time()),Simulation.outcome().ended!=0,Simulation.isPaused());
        if (FRTSMissionView::StaticStruct()->CompareScriptStruct(&PC->MissionView,&Next,0)) continue;
        PC->MissionView=MoveTemp(Next);
        if (PC->IsLocalController()) PC->OnRep_MissionView();
        PC->ForceNetUpdate();
    }
}

void ARTSCommander::OnRep_MissionView()
{
    if (MissionPage*MissionRowsPerPage>=MissionView.Rows.Num()) MissionPage=0;
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSMissionViewSmoke"))) RTSMissionView();
#endif
}

void ARTSCommander::RTSMissionView()
{
    SpatialMessage(FString::Printf(TEXT("Mission view %s %s rows=%d"),*MissionView.MissionId,*MissionView.Status,MissionView.Rows.Num()));
    for (const auto& Row:MissionView.Rows)
        SpatialMessage(FString::Printf(TEXT("View row %s %s marker=%d"),*Row.Id,*Row.Detail,Row.bMarker?1:0));
    for (const auto& Value:MissionView.Variables) SpatialMessage(TEXT("View field ")+Value);
}

void ARTSCommander::RTSMissionPanel()
{
    const int32 Pages=FMath::DivideAndRoundUp(MissionView.Rows.Num(),MissionRowsPerPage);
    MissionPage=MissionPage+1<Pages ? MissionPage+1 : -1;
}

void ARTSDebugHUD::DrawMission(const ARTSCommander& PC)
{
    const auto& View=PC.MissionView;
    const int32 First=PC.MissionPage*MissionRowsPerPage;
    if (First<0 || View.MissionId.IsEmpty() || (View.Rows.IsEmpty() && View.Status!=TEXT("WAITING"))) return;
    const int32 Count=FMath::Clamp(View.Rows.Num()-First,0,MissionRowsPerPage);
    const float W=FMath::Min(Canvas->ClipX*.31f,370.f);
    const float S=FMath::Min(1.f,Canvas->ClipY/800.f);
    const float X=Canvas->ClipX-W-16,Y=104;
    const FLinearColor Ink(.012f,.027f,.048f,.94f),Mint(.38f,1.f,.81f),Gold(1.f,.77f,.29f);
    auto Label=[&](const FString& Text,float Top,FLinearColor Color,float Scale)
    {
        float Width=0,Height=0;
        GetTextSize(Text,Width,Height);
        DrawText(Text,Color,X+14,Top,nullptr,FMath::Min(S*Scale,(W-30)/FMath::Max(Width,1.f)));
    };
    DrawRect(Ink,X,Y,W,(40+Count*46)*S);
    DrawRect(Mint,X,Y,W,2);
    FString Heading=View.MissionId+TEXT("   /   ")+View.Status;
    if (View.Rows.Num()>MissionRowsPerPage)
        Heading+=FString::Printf(TEXT("   %d/%d"),PC.MissionPage+1,FMath::DivideAndRoundUp(View.Rows.Num(),MissionRowsPerPage));
    Heading+=PC.Pad.active ? FString::Printf(TEXT("   [%s]"),*PC.PadLabel(rts::pad::Panel)) : FString(TEXT("   [O]"));
    Label(Heading,Y+9*S,Mint,1.2f);
    for (int32 I=0;I<Count;++I)
    {
        const auto& Row=View.Rows[First+I];
        const float Top=Y+(37+46*I)*S;
        const FLinearColor Color=Row.Phase==1 ? Gold : Row.Phase==2 ? Mint :
            Row.Phase==3 ? FLinearColor(1,.39f,.35f) : FLinearColor(.61f,.72f,.84f);
        DrawRect(Color,X+6,Top+2,2,32*S);
        Label(Row.Label,Top,FLinearColor::White,1.15f);
        Label(Row.Detail,Top+18*S,Color,1.f);
        FVector2D P;
        if (!Row.bMarker || !PC.ProjectWorldLocationToScreen(Row.Position,P,true) ||
            P.X<14 || P.Y<52 || P.X>Canvas->ClipX-14 || P.Y>Canvas->ClipY-14 ||
            (P.X>X-14 && P.Y>Y-14 && P.Y<Y+(40+Count*46)*S+52)) continue;
        DrawLine(P.X-10,P.Y-20,P.X,P.Y-8,Gold,3);
        DrawLine(P.X,P.Y-8,P.X+10,P.Y-20,Gold,3);
        float Width=0,Height=0;
        GetTextSize(Row.Id,Width,Height);
        const float Scale=FMath::Min(1.f,160.f/FMath::Max(1.f,Width));
        const float Left=FMath::Clamp(float(P.X)-Width*Scale*.5f,5.f,Canvas->ClipX-Width*Scale-5);
        DrawRect(Ink,Left-4,P.Y-45,Width*Scale+8,20);
        DrawText(Row.Id,Gold,Left,P.Y-43,nullptr,Scale);
    }
}
