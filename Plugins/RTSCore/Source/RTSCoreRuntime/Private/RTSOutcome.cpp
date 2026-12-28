#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "RTSPresentation.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"

void FRTSNetSnapshot::PublishOutcome(const rts::Model& Model)
{
    auto& Row=Items[0];
    const auto& State=Model.outcome();
    Row.StartedAt=State.started;
    Row.EndedAt=State.ended;
    Row.ObjectiveKey=State.objective;
    Row.WinnerId=State.winner;
    Row.CoWinnerId=State.coWinner;
    const auto& D=Model.diplomacy();
    const auto& Nav=Model.navigationRules();
    const auto& Pattern=Model.formationRules();
    Row.FormationName=Pattern.enabled() ? UTF8_TO_TCHAR(rts::shapeName(Pattern.shape)) : TEXT("");
    Row.SlotSpacing=Pattern.spacing;
    Row.ComputerName=UTF8_TO_TCHAR(Model.computerProfile().id.c_str());
    const auto& Mode=Model.gameMode();
    Row.ModeName=UTF8_TO_TCHAR(Mode.id.c_str());
    Row.ModeGoal.Reset();
    if (Mode.enabled())
    {
        if (Mode.kind==rts::VictoryMode::Hill)
            Row.ModeGoal=FString::Printf(TEXT("Hold %s or destroy the enemy HQ"),UTF8_TO_TCHAR(Mode.hill.c_str()));
        else if (Mode.kind==rts::VictoryMode::Elimination) Row.ModeGoal=TEXT("Eliminate all enemy units and buildings");
        else Row.ModeGoal=TEXT("Destroy the enemy headquarters");
    }
    Row.HoldPlayer=Model.score().player;
    Row.HoldProgress=Model.score().ticks;
    Row.HoldRequired=Mode.holdTicks;
    Row.AirType=Nav.airType;
    Row.FlightHeight=Nav.altitude;
    Row.Lanes.Reset();
    for (const auto* Layer:{&Nav.ground,&Nav.air})
        for (auto B:*Layer)
        {
            auto& Lane=Row.Lanes.AddDefaulted_GetRef();
            Lane.Lower={B.x0,B.y0};
            Lane.Upper={B.x1,B.y1};
            Lane.Height=Layer==&Nav.air ? Nav.altitude : 0;
        }
    Row.Territories.Reset();
    for (const auto& Zone:Model.territories())
    {
        auto& Z=Row.Territories.AddDefaulted_GetRef();
        const auto& Spec=Zone.spec;
        Z.Name=UTF8_TO_TCHAR(Spec.id.c_str());
        Z.Lower={Spec.box.lower.x,Spec.box.lower.y,Spec.box.lower.z};
        Z.Upper={Spec.box.upper.x,Spec.box.upper.y,Spec.box.upper.z};
        Z.Holder=Zone.owner;
        Z.Claimant=Zone.claimant;
        Z.Progress=Zone.progress;
        Z.Required=Spec.captureTicks;
        Z.bContested=Zone.contested;
        Z.Resource=Spec.resource;
        Z.Amount=Spec.amount;
        Z.Period=Spec.period;
    }
    Row.DiplomacyText.Reset();
    if (D.enabled())
    {
        static const TCHAR* Names[]={TEXT("Hostile"),TEXT("Neutral"),TEXT("Allied"),TEXT("JointVictory")};
        Row.DiplomacyText=FString::Printf(TEXT("Diplomacy %s West=%s(P%d):%d East=%s(P%d):%d shared=%d"),
            Names[D.agreement()],UTF8_TO_TCHAR(D.teams.west.c_str()),D.west,D.westOffer,
            UTF8_TO_TCHAR(D.teams.east.c_str()),D.east,D.eastOffer,D.teams.sharedVictory?1:0);
    }
    Row.OutcomeRule=UTF8_TO_TCHAR(State.rule.c_str());
    Row.Participants.Reset();
    Row.DefeatedPlayers.Reset();
    for (int Player:State.players) Row.Participants.Add(Player);
    for (int Player:State.defeated) Row.DefeatedPlayers.Add(Player);
    Row.ChangedAt=Model.time();
    MarkItemDirty(Row);
}

void ARTSCommander::RTSTerritory()
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* Row=State ? State->View().Header() : nullptr;
    if (!Row || Row->Territories.IsEmpty()) return SpatialMessage(TEXT("Territory unavailable"));
    for (const auto& Z:Row->Territories)
        SpatialMessage(FString::Printf(TEXT("Territory %s owner=%d claimant=%d progress=%d/%d contested=%d +%d %s/%d ticks %s to %s"),
            *Z.Name,Z.Holder,Z.Claimant,Z.Progress,Z.Required,Z.bContested?1:0,Z.Amount,
            Z.Resource==1 ? TEXT("Metal") : TEXT("Energy"),Z.Period,*Z.Lower.ToString(),*Z.Upper.ToString()));
}

FString FRTSNetSnapshot::OutcomeText(int32 LocalId) const
{
    const auto* Row=Header();
    if (!Row) return TEXT("Snapshot pending");
    if (!Row->StartedAt) return TEXT("Match not started");
    FString Mode;
    if (!Row->ModeName.IsEmpty()) Mode=TEXT(" mode=")+Row->ModeName;
    if (Row->HoldRequired)
        Mode+=FString::Printf(TEXT(" holder=%d hold=%d/%d"),Row->HoldPlayer,Row->HoldProgress,Row->HoldRequired);
    const bool Playing=Row->Participants.Contains(LocalId);
    const bool Lost=Row->DefeatedPlayers.Contains(LocalId);
    if (!Row->EndedAt)
        return FString::Printf(TEXT("%s | objective=%d remaining=%d"),
            Lost ? TEXT("Defeat") : Playing ? TEXT("Playing") : TEXT("Observing"),
            Row->ObjectiveKey,Row->Participants.Num()-Row->DefeatedPlayers.Num())+Mode;
    // Native elimination marks every participant defeated on simultaneous extinction.
    const bool Draw=Row->WinnerId<0 && (Row->OutcomeRule.IsEmpty() || Row->DefeatedPlayers.IsEmpty());
    const TCHAR* Status=Draw ? TEXT("Draw") :
        LocalId>=0 && (LocalId==Row->WinnerId || LocalId==Row->CoWinnerId) ? TEXT("Victory") : Playing ? TEXT("Defeat") : TEXT("Observer");
    const FString Winner=Row->CoWinnerId>=0 ? FString::Printf(TEXT("P%d+P%d"),Row->WinnerId,Row->CoWinnerId) :
        Row->WinnerId<0 ? TEXT("none") : FString::Printf(TEXT("P%d"),Row->WinnerId);
    return FString::Printf(TEXT("%s | Match ended winner=%s tick=%llu objective=%d"),Status,*Winner,
        static_cast<unsigned long long>(Row->EndedAt),Row->ObjectiveKey) +
        (Row->OutcomeRule.IsEmpty() ? FString() : FString(TEXT(" rule="))+Row->OutcomeRule)+Mode;
}

void ARTSCommander::RTSDiplomacy()
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* Row=State ? State->View().Header() : nullptr;
    SpatialMessage(Row && !Row->DiplomacyText.IsEmpty() ? Row->DiplomacyText : FString(TEXT("Diplomacy unavailable")));
}

void ARTSCommander::RTSTreaty(int32 Offer)
{
    ServerTreaty(++NextRequest,Offer);
}

void ARTSCommander::ServerTreaty_Implementation(uint64 Sequence,int32 Offer)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS || Sequence<=LastRequest) return ClientTechTree(TEXT("Invalid treaty request"));
    LastRequest=Sequence;
    if (!Match->Simulation.requestTreaty(PS->GetPlayerId(),Offer))
        ClientTechTree(TEXT("Treaty rejected"));
    else ClientTechTree(TEXT("Treaty queued"));
}

void ARTSCommander::RTSStartMatch(int32 ObjectiveKey)
{
    auto* Match=Diagnostics();
    if (!Match) return;
    SpatialMessage(Match->Simulation.startMatch(ObjectiveKey) ?
        TEXT("Match start requested for next tick") :
        TEXT("Start rejected: check objective, automatic start or existing match"));
}

void ARTSCommander::RTSOutcome()
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (State && PS) SpatialMessage(State->View().OutcomeText(PS->GetPlayerId()));
}

#if WITH_DEV_AUTOMATION_TESTS
void ARTSCommander::CheckOutcome()
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* Row=State ? State->View().Header() : nullptr;
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Row || !Row->StartedAt || !PS) return;
    // Integration games must see a shared opening before conceding each mission.
    // The normal outcome smoke still exercises interruption during playback.
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSWaitForOpening")))
    {
        if (PlaybackToken.IsValid())
        {
            SmokeStage=-1;
            return;
        }
        if (SmokeStage==0) return;
    }
    if ((SmokeStage==0 || SmokeStage==-1) && !Row->EndedAt && Remote.visible.count(2) && CanSelect(Remote.visible.at(2)))
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCampaignSmoke")))
        {
            // Wait for the campaign replica before testing authority on the connected client.
            if (State->CampaignStatus().IsEmpty()) return;
            RTSCampaignLoad(TEXT("NorthernFront"));
            RTSCampaignSave(TEXT("Client"));
            RTSCampaignResume(TEXT("Auto"));
            RTSCampaignChoose(TEXT("Ridge"));
            RTSCampaignNext();
            RTSCampaignRetry();
            RTSCampaignAbort();
            RTSCampaignStart(TEXT("NorthernFront"));
        }
        RTSRemove(2);
        SmokeStage=1;
    }
    else if (SmokeStage==1 && Row->EndedAt && !Remote.visible.count(2) && Remote.visible.count(1) &&
        Row->WinnerId==Remote.visible.at(1).owner && Row->DefeatedPlayers.Contains(PS->GetPlayerId()))
    {
        RTSOutcome();
        RTSNetCompare();
        ServerOrder(++NextRequest,static_cast<uint8>(rts::Action::Move),{2},FVector::ZeroVector,false,0);
        SmokeStage=2;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSOutcomeTest,"RTS.Foundation.Outcome",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSOutcomeTest::RunTest(const FString& Parameters)
{
    rts::Model Model;
    if (!TestTrue(TEXT("Configure"),Model.configure(20,rts::prototypeTypes(),{},{},0,2))) return false;
    Model.setPaused(true);
    Model.submit({rts::Action::Spawn,1,1,0});
    Model.submit({rts::Action::Spawn,2,1,0});
    Model.step();
    FRTSNetSnapshot View;
    View.Seed(Model);
    Model.drain();
    Model.damage(2,100);
    Model.step();
    rts::presentChanges(Model,Model.drain(),[&](rts::Id Id,const rts::Entity* Entity)
    {
        View.Apply(Model.time(),Id,Entity);
    });
    View.PublishOutcome(Model);
    TestTrue(TEXT("Local perspectives"),View.OutcomeText(1).StartsWith(TEXT("Victory")) &&
        View.OutcomeText(2).StartsWith(TEXT("Defeat")) && View.OutcomeText(3).StartsWith(TEXT("Observer")));
    FRTSNetSnapshot Late;
    Late.Seed(Model);
    TestTrue(TEXT("Late join receives terminal header"),Late.Header()->EndedAt==2 &&
        Late.Header()->WinnerId==1 && Late.Header()->DefeatedPlayers.Contains(2));
    const auto Digest=Late.Digest();
    Late.Items[0].WinnerId=2;
    TestTrue(TEXT("Comparison includes outcome"),Late.Digest()!=Digest);
    auto& Header=Late.Items[0];
    Header.WinnerId=-1;
    Header.DefeatedPlayers=Header.Participants;
    TestTrue(TEXT("Simultaneous elimination is a draw"),Late.OutcomeText(1).StartsWith(TEXT("Draw")));
    const auto BeforeRule=Late.Digest();
    Header.OutcomeRule=TEXT("Timeout");
    TestTrue(TEXT("Authored defeat has no winner"),Late.OutcomeText(1).StartsWith(TEXT("Defeat")) &&
        Late.OutcomeText(-1).StartsWith(TEXT("Observer")) && Late.Digest()!=BeforeRule);
    Header.DefeatedPlayers.Reset();
    TestTrue(TEXT("Authored draw"),Late.OutcomeText(1).StartsWith(TEXT("Draw")));
    return !HasAnyErrors();
}
#endif
