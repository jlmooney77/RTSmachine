#include "RTSMatch.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"

namespace
{
FRTSCampaignReport MakeReport(const rts::MissionBrief& Brief,const rts::CampaignRuntime& Run,
                              int32 PlayerId,bool HasDefeats)
{
    FRTSCampaignReport Report;
    Report.Mission=UTF8_TO_TCHAR(Run.current().c_str());
    Report.Title=UTF8_TO_TCHAR(Brief.title.c_str());
    Report.Orders=UTF8_TO_TCHAR(Brief.orders.c_str());
    Report.CampaignState=UTF8_TO_TCHAR(rts::campaignPhaseName(Run.phase()));
    Report.Tick=Run.endTick();
    if (!Report.Tick) return Report;
    Report.Rule=UTF8_TO_TCHAR(Run.rule().c_str());
    Report.Next=UTF8_TO_TCHAR(Run.next().c_str());
    Report.SelectedChoice=UTF8_TO_TCHAR(Run.history().back().choice.c_str());
    for (const auto* Link:Run.options())
    {
        Report.ChoiceIds.Add(UTF8_TO_TCHAR(Link->choice.c_str()));
        Report.ChoiceLabels.Add(FString(UTF8_TO_TCHAR(Link->label.c_str()))+TEXT("  /  ")+UTF8_TO_TCHAR(Link->target.c_str()));
    }
    switch (rts::briefResult(PlayerId,Run.winnerId(),HasDefeats))
    {
        case rts::BriefResult::Victory:
            Report.Result=TEXT("Victory");
            Report.Summary=UTF8_TO_TCHAR(Brief.victory.c_str());
            break;
        case rts::BriefResult::Defeat:
            Report.Result=TEXT("Defeat");
            Report.Summary=UTF8_TO_TCHAR(Brief.defeat.c_str());
            break;
        case rts::BriefResult::Draw:
            Report.Result=TEXT("Draw");
            Report.Summary=UTF8_TO_TCHAR(Brief.draw.c_str());
            break;
    }
    return Report;
}
}

void ARTSCommander::PreviewDecision()
{
    const auto& Run=ResumeDecision.GetValue();
    const auto* Brief=Run.definition().briefing(Run.current());
    if (!Brief) return;
    auto Report=MakeReport(*Brief,Run,Run.winnerId(),false);
    // Historical player IDs and the current world cannot supply a saved player's live status.
    Report.Result=TEXT("Saved decision");
    Report.Summary=TEXT("Select a route to resume this checkpoint.");
    ClientCampaignReport(Report);
    RTSCampaignChoices();
}

void ARTSMatch::SendBriefing(ARTSCommander& PC)
{
    const auto& Run=GetGameInstance()->GetSubsystem<URTSCampaignSubsystem>()->GetCampaign();
    const auto* Brief=Run.definition().briefing(Run.current());
    if (!Brief || Run.phase()!=rts::CampaignPhase::Active) return;
    if (GetNetMode()==NM_Standalone) Simulation.setPaused(true);
    PC.ClientCampaignReport(MakeReport(*Brief,Run,-1,false));
}

void ARTSMatch::PublishDebriefs(const rts::CampaignRuntime& Run)
{
    const auto* Brief=Run.definition().briefing(Run.current());
    if (!Brief) return;
    const bool Aborted=Run.phase()==rts::CampaignPhase::Aborted;
    if (!Aborted && !Run.endTick()) return;
    RefreshMissionViews();
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* PC=Cast<ARTSCommander>(It->Get());
        const auto* PS=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
        if (!PS || PC->CampaignSeat.IsEmpty()) continue;
        if (Aborted)
        {
            if (PC->bAwaitingStart) Simulation.setPaused(false);
            PC->ClientCampaignReport(FRTSCampaignReport{});
        }
        else PC->ClientCampaignReport(MakeReport(*Brief,Run,PS->GetPlayerId(),!Simulation.outcome().defeated.empty()));
    }
}

void ARTSCommander::ClientCampaignReport_Implementation(const FRTSCampaignReport& Report)
{
    MissionReport=Report;
    ChoiceIndex=0;
    if (Report.ChoiceIds.Num() || !Report.SelectedChoice.IsEmpty())
        UE_LOG(LogTemp,Display,TEXT("Decision mission=%s options=%d selected=%s next=%s"),
            *Report.Mission,Report.ChoiceIds.Num(),*Report.SelectedChoice,*Report.Next);
    bReportOpen=!Report.Mission.IsEmpty();
    bAwaitingStart=bReportOpen && !Report.Tick && GetNetMode()==NM_Standalone;
    if (!bReportOpen) return;
    if (Report.Tick)
    {
        UE_LOG(LogTemp,Display,TEXT("Debrief mission=%s result=%s rule=%s tick=%llu campaign=%s next=%s summary=%s"),
            *Report.Mission,*Report.Result,*Report.Rule,static_cast<unsigned long long>(Report.Tick),
            *Report.CampaignState,Report.Next.IsEmpty()?TEXT("none"):*Report.Next,*Report.Summary);
    }
    else
    {
        UE_LOG(LogTemp,Display,TEXT("Briefing mission=%s wait=%d orders=%s"),*Report.Mission,int32(bAwaitingStart),*Report.Orders);
    }
}

void ARTSCommander::RTSBriefing()
{
    if (MissionReport.Mission.IsEmpty()) return SpatialMessage(TEXT("No mission briefing"));
    bReportOpen=true;
    SpatialMessage(MissionReport.Title+TEXT(" | ")+MissionReport.Orders);
}

void ARTSCommander::RTSDebrief()
{
    if (!MissionReport.Tick) return SpatialMessage(TEXT("No mission debrief"));
    bReportOpen=true;
    SpatialMessage(FString::Printf(TEXT("%s | %s | %s | tick %llu | %s | next %s"),
        *MissionReport.Result,*MissionReport.Summary,*MissionReport.Rule,
        static_cast<unsigned long long>(MissionReport.Tick),*MissionReport.CampaignState,
        MissionReport.Next.IsEmpty()?TEXT("none"):*MissionReport.Next));
}

void ARTSCommander::RTSBeginMission()
{
    if (!bAwaitingStart || GetNetMode()!=NM_Standalone)
        return SpatialMessage(TEXT("No pending standalone briefing"));
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match) return;
    bAwaitingStart=bReportOpen=false;
    ResetPad();
    Match->Simulation.setPaused(false);
    SpatialMessage(TEXT("Mission underway ")+MissionReport.Mission);
}

void ARTSCommander::RTSReportPanel()
{
    if (MissionReport.Mission.IsEmpty()) return SpatialMessage(TEXT("No mission briefing"));
    if (ResumeDecision.IsSet())
    {
        ResumeDecision.Reset();
        MissionReport={};
        bReportOpen=false;
    }
    else if (!bAwaitingStart) bReportOpen=!bReportOpen;
}

bool ARTSCommander::ReportInput()
{
    if (MissionReport.Mission.IsEmpty() || Pad.page!=rts::pad::Page::Field) return false;
    const bool Accept=WasInputKeyJustPressed(EKeys::Enter) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom);
    if (bAwaitingStart)
    {
        if (Accept) RTSBeginMission();
        return true;
    }
    if (WasInputKeyJustPressed(EKeys::I))
    {
        RTSReportPanel();
        return true;
    }
    if (!bReportOpen) return false;
    if (HasAuthority() && MissionReport.ChoiceIds.Num())
    {
        const int32 Count=MissionReport.ChoiceIds.Num();
        if (WasInputKeyJustPressed(EKeys::Up) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))
            ChoiceIndex=(ChoiceIndex+Count-1)%Count;
        else if (WasInputKeyJustPressed(EKeys::Down) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down))
            ChoiceIndex=(ChoiceIndex+1)%Count;
        else if (Accept)
        {
            const FString Id=MissionReport.ChoiceIds[ChoiceIndex];
            RTSCampaignChoose(Id);
        }
        else if (WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)) RTSReportPanel();
        return true;
    }
    if (Accept && MissionReport.Tick && !MissionReport.Next.IsEmpty() && HasAuthority())
    {
        RTSCampaignNext();
        return true;
    }
    if (WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
    {
        bReportOpen=false;
        ResetPad();
        return true;
    }
    return false;
}

void ARTSDebugHUD::DrawReport(const ARTSCommander& PC)
{
    const auto& R=PC.MissionReport;
    const bool Final=R.Tick!=0;
    const bool Center=PC.bAwaitingStart || Final;
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    if (W<200 || H<160) return;
    const float S=FMath::Min(W/(Center?920.f:1240.f),H/760.f);
    const float Width=(Center?650.f:410.f)*S;
    const float X=Center?(W-Width)*.5f:W-Width-18*S;
    const float Inner=Width-54*S;
    const FLinearColor Gold(1.f,.74f,.29f),White=FLinearColor::White,Muted(.64f,.76f,.85f);
    const FLinearColor Accent=R.Result==TEXT("Defeat") ? FLinearColor(1,.44f,.32f) : FLinearColor(.32f,.91f,.84f);
    struct FLine { FString Text; float Top,Scale; FLinearColor Color; };
    TArray<FLine> Lines;
    float Top=22*S;
    auto Measure=[this](const FString& Text)
    {
        float A=0,B=0;
        GetTextSize(Text,A,B);
        return FMath::Max(A,1.f);
    };
    auto Add=[&](const FString& Text,float Size,FLinearColor Color)
    {
        Lines.Add(FLine{Text,Top,FMath::Min(Size*S,Inner/Measure(Text)),Color});
        Top+=Size*18*S;
    };
    auto Paragraph=[&](const FString& Text)
    {
        TArray<FString> Words;
        Text.ParseIntoArrayWS(Words);
        FString Row;
        for (const auto& Word:Words)
        {
            const FString Candidate=Row.IsEmpty()?Word:Row+TEXT(" ")+Word;
            if (!Row.IsEmpty() && Measure(Candidate)*1.32f*S>Inner)
            {
                Add(Row,1.32f,White);
                Row=Word;
            }
            else Row=Candidate;
        }
        if (!Row.IsEmpty()) Add(Row,1.32f,White);
    };
    Add(FString(Final?TEXT("MISSION DEBRIEF    /    "):TEXT("MISSION BRIEFING    /    "))+R.Mission,1.05f,Accent);
    Top+=6*S;
    Add(Final?R.Result+TEXT("   /   ")+R.Title:R.Title,2.f,White);
    Top+=12*S;
    Paragraph(Final?R.Summary:R.Orders);
    if (Final)
    {
        Top+=10*S;
        Add(FString::Printf(TEXT("Rule   %s     /     Tick   %llu"),*R.Rule,static_cast<unsigned long long>(R.Tick)),1.15f,Muted);
    }
    // MissionView has already been filtered for this controller on the server.
    if (!PC.ResumeDecision.IsSet() && PC.MissionView.MissionId==R.Mission && !PC.MissionView.Rows.IsEmpty())
    {
        Top+=15*S;
        Add(TEXT("MISSION STATUS"),1.f,Gold);
        const auto& Rows=PC.MissionView.Rows;
        for (int32 I=0;I<FMath::Min(5,Rows.Num());++I)
            Add(Rows[I].Label+TEXT("    /    ")+Rows[I].Detail,1.15f,Muted);
        if (Rows.Num()>5) Add(TEXT("More details in the objectives panel"),1.f,Muted);
    }
    Top+=16*S;
    if (Final)
    {
        if (R.ChoiceIds.Num())
        {
            Add(PC.HasAuthority()?TEXT("CHOOSE A ROUTE"):TEXT("WAITING FOR HOST"),1.15f,Gold);
            for (int32 I=0;I<R.ChoiceIds.Num();++I)
            {
                const bool Highlight=PC.HasAuthority() && I==PC.ChoiceIndex;
                Add(FString(Highlight?TEXT(">  "):TEXT("    "))+R.ChoiceLabels[I],1.3f,Highlight?Accent:White);
            }
            if (PC.HasAuthority()) Add(TEXT("Up / Down    Select     |     Enter or A / Cross    Confirm"),1.1f,White);
        }
        else
        {
            if (!R.SelectedChoice.IsEmpty()) Add(TEXT("Decision   /   ")+R.SelectedChoice,1.15f,Gold);
            Add(R.Next.IsEmpty()?TEXT("Campaign   /   ")+R.CampaignState:TEXT("Next mission   /   ")+R.Next,1.3f,Accent);
            if (!PC.HasAuthority()) Add(TEXT("Host controls progression"),1.1f,White);
            else if (!R.Next.IsEmpty()) Add(TEXT("Enter or A / Cross   Continue     |     RTSCampaignRetry   Retry"),1.1f,White);
            else Add(TEXT("RTSCampaignRetry   Retry mission"),1.1f,White);
        }
    }
    if (PC.bAwaitingStart) Add(TEXT("Enter or A / Cross    Begin mission"),1.25f,Accent);
    else Add(TEXT("I or B / Circle    Close report"),1.f,Muted);
    const float BoxHeight=Top+20*S;
    const float Y=Center?(H-BoxHeight)*.5f:105*S;
    if (Center) DrawRect(FLinearColor(0,0,0,.42f),0,0,W,H);
    DrawRect(FLinearColor(.009f,.025f,.043f,.96f),X,Y,Width,BoxHeight);
    DrawRect(Accent,X,Y,Width,3*S);
    for (const auto& Line:Lines) DrawText(Line.Text,Line.Color,X+27*S,Y+Line.Top,nullptr,Line.Scale);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSBriefingTest,"RTS.Foundation.Briefing",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSBriefingTest::RunTest(const FString&)
{
    rts::CampaignDefinition Definition{1,"Test","Test","","Alpha",{"Alpha","Beta"}};
    rts::MissionBrief Brief{"Alpha","First contact","Hold","Won","Lost","Draw"};
    Definition.briefings.push_back(Brief);
    rts::CampaignRuntime Run;
    if (!TestTrue(TEXT("Start"),Run.load(Definition,[](const std::string&){return std::string();}).empty() &&
                  Run.start("Alpha"))) return false;
    const auto Orders=MakeReport(Brief,Run,1,false);
    TestTrue(TEXT("Orders without spoilers"),Orders.Orders==TEXT("Hold") && Orders.Summary.IsEmpty() &&
             Orders.Result.IsEmpty() && Orders.Next.IsEmpty() && !Orders.Tick);
    TestTrue(TEXT("Finish"),Run.finish("Alpha","Captured",5,1,1));
    const auto Host=MakeReport(Brief,Run,1,true);
    const auto Peer=MakeReport(Brief,Run,2,true);
    TestTrue(TEXT("Winner"),Host.Result==TEXT("Victory") && Host.Summary==TEXT("Won"));
    TestTrue(TEXT("Opponent"),Peer.Result==TEXT("Defeat") && Peer.Summary==TEXT("Lost"));
    TestTrue(TEXT("Same route"),Host.Next==TEXT("Beta") && Host.Next==Peer.Next && Peer.Tick==5);
    return true;
}
#endif
