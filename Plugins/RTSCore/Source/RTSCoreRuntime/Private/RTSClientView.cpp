#include "RTSClientView.h"
#include "RTSTerrainDefinition.h"
#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "RTSVisuals.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

const std::map<rts::Id,rts::Entity>& ARTSCommander::LocalEntities() const
{
    if (auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>())
    {
        return Match->SightRules.mobile ? Match->LocalSight : Match->Simulation.state();
    }
    return Remote.visible;
}

ARTSVisuals* ARTSCommander::LocalMeshes() const
{
    if (auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>()) return Match->Presenter.Get();
    return RemoteMeshes.Get();
}

void ARTSCommander::ClearView()
{
    if (IsValid(RemoteMeshes)) RemoteMeshes->Destroy();
    RemoteMeshes=nullptr;
    Remote={};
    LastDelivery=0;
    ViewPlayer=-1;
}

void ARTSCommander::EndPlay(const EEndPlayReason::Type Reason)
{
    CloseLibraryUI();
    if (ViewerSession) RTSReplayClose();
    StopCinematic(rts::CameraState::Interrupted);
    ReleasePad();
    ClearView();
    Super::EndPlay(Reason);
}

void ARTSCommander::PlayerTick(float DeltaTime)
{
#if WITH_DEV_AUTOMATION_TESTS
    if (IsLocalController() && HasAuthority() && !bLibrarySmoke && LibraryUI &&
        FParse::Param(FCommandLine::Get(),TEXT("RTSRoomHost")))
    {
        const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
        const auto* Row=State?State->View().Header():nullptr;
        if (Row && Row->EndedAt) RoomExitSmoke();
    }
    if (IsLocalController() && LobbyView.Revision && !SmokeStage)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSRoomSmoke")))
        {
            if (LobbyView.Labels[0].Contains(TEXT("Open field")))
            {
                if (LobbyView.Permissions&(1<<rts::Lobby::Start)) ActivateLobby(rts::Lobby::Start);
                else if (!LobbyView.bReady && !LobbyView.East.Contains(TEXT("OPEN")))
                {
                    if (!HasAuthority()) SmokeStage=-2;
                    ActivateLobby(rts::Lobby::Ready);
                }
            }
        }
        if (!HasAuthority() && FParse::Param(FCommandLine::Get(),TEXT("RTSLobbyPeer")))
        {
            SmokeStage=1;
            RTSLobby(TEXT("Map"));
            RTSLobby(TEXT("Ready"));
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSLobbyLeader")) &&
            LobbyView.East.Contains(TEXT("/   READY")))
        {
            SmokeStage=1;
            RTSLobby(TEXT("Ready"));
            RTSLobby(TEXT("Start"));
        }
    }
#endif
    if (PadInjecting) InjectPad(DeltaTime);
    Super::PlayerTick(DeltaTime);
    TickCinematic(DeltaTime);
    if (HasAuthority() || !IsLocalController()) return;
    RefreshView(DeltaTime);
#if WITH_DEV_AUTOMATION_TESTS
    if (!SmokeStage && FParse::Param(FCommandLine::Get(),TEXT("RTSReconnectSmoke")) &&
        bSessionVerified && ViewPlayer==1 && Remote.visible.count(4) && !Remote.visible.count(12) &&
        PrivateView.SightFor(ViewPlayer) && !LocalFaction.IsEmpty() && !Funds.IsEmpty())
    {
        const auto& Unit=Remote.visible.at(4);
        if (Unit.owner!=ViewPlayer) return;
        if (!bReconnected)
        {
            RTSBuy(5);
            RTSSelect(4);
            RTSMove(-600,-2050,0);
            SmokeStage=1;
        }
        else if (NextRequest==1 && NextTrade==1 && Unit.transform.position.x==-600)
        {
            RTSIntelligence();
            RTSNetCompare();
            SpatialMessage(TEXT("RTS recovered West position, faction, funds and request counters"));
            RTSRefund(5);
            RTSSelect(4);
            RTSMove(0,-2050,0);
            SmokeStage=2;
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSFormationSmoke")) &&
        Remote.visible.count(10) && Remote.visible.count(11) && Remote.visible.count(12))
    {
        const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
        const auto* Row=State ? State->View().Header() : nullptr;
        if (!SmokeStage && Row && Row->FormationName==TEXT("Line") && Row->SlotSpacing==300)
        {
            RTSSelect(10);
            RTSAddSelection(11);
            RTSAddSelection(12);
            RTSFormation(TEXT("Wedge"));
            RTSMove(0,-900,0);
            SmokeStage=1;
        }
        else if (SmokeStage==1 && Remote.active.empty())
        {
            const auto A=Remote.visible.at(10).transform.position;
            const auto B=Remote.visible.at(11).transform.position;
            const auto C=Remote.visible.at(12).transform.position;
            if (A.x==0 && A.y==-1100 && B.x==300 && B.y==-800 && C.x==-300 && C.y==-800)
            {
                SpatialMessage(TEXT("Remote wedge reformed"));
                RTSNetCompare();
                SmokeStage=2;
            }
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSLaneSmoke")) && Remote.visible.count(10) && Remote.visible.count(12))
    {
        const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
        const auto* Row=State ? State->View().Header() : nullptr;
        if (!SmokeStage && Row && Row->AirType==5 && Row->FlightHeight==600 && Row->Lanes.Num()==2)
        {
            Picked.apply({10,12},rts::SelectionOp::Replace);
            RTSMove(0,-1100,0);
            SmokeStage=1;
        }
        else if (SmokeStage==1 && Remote.active.empty())
        {
            const auto A=Remote.visible.at(10).transform.position,B=Remote.visible.at(12).transform.position;
            if (A.y==-1550 && A.z==0 && B.y==-650 && B.z==600)
            {
                SpatialMessage(TEXT("Navigation mixed group arrived"));
                RTSNetCompare();
                SmokeStage=2;
            }
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSTerritorySmoke")) && Remote.visible.count(12) &&
        PrivateView.Header() && !PrivateView.Header()->Territories.IsEmpty())
    {
        const auto& Zone=PrivateView.Header()->Territories[0];
        if (!SmokeStage)
        {
            RTSTerritory();
            RTSSelect(12);
            RTSMove(0,0,0);
            SmokeStage=1;
        }
        else if (SmokeStage==1 && Zone.Holder==ViewPlayer && Remote.active.empty() &&
            (!PrivateView.Header()->HoldRequired || PrivateView.Header()->EndedAt))
        {
            RTSTerritory();
            RTSOutcome();
            RTSNetCompare();
            SmokeStage=2;
        }
    }
    if (!SmokeStage && FParse::Param(FCommandLine::Get(),TEXT("RTSObserverSmoke")) &&
        GetPlayerState<APlayerState>() && GetWorld()->GetGameState<ARTSSnapshotState>() &&
        PrivateView.Header() && PrivateView.Header()->StartedAt)
    {
        if (!PrivateView.Header()->ComputerName.IsEmpty())
            SpatialMessage(TEXT("Observer East AI=")+PrivateView.Header()->ComputerName);
        RTSIntelligence();
        RTSNetCompare();
        SmokeStage=1;
    }
    if (!SmokeStage && FParse::Param(FCommandLine::Get(),TEXT("RTSEffectSmoke")) &&
        Remote.visible.count(2) && Remote.visible.at(2).health<Remote.visible.at(2).maxHealth)
    {
        RTSVisibility(1);
        RTSEffectStats();
        RTSAudio();
        SmokeStage=1;
    }
    if (!SmokeStage && FParse::Param(FCommandLine::Get(),TEXT("RTSTerrainSmoke")) &&
        Remote.visible.count(2) && ARTSTerrainSurface::Find(GetWorld()))
    {
        RTSTerrain(0,0);
        RTSVisibility(1);
        SpatialMessage(FString::Printf(TEXT("Terrain client entities=%d"),int32(Remote.visible.size())));
        SmokeStage=1;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSVisibilitySmoke")) && Remote.visible.count(12))
    {
        const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
        const auto* Sight=State ? State->View().SightFor(ViewPlayer) : nullptr;
        if (Sight && !SmokeStage && !Remote.visible.count(4))
        {
            RTSVisibility(4);
            RTSSelect(12);
            RTSCast(TEXT("VenomDart"),4);
            RTSMove(0,-900,0);
            SmokeStage=1;
        }
        else if (Sight && SmokeStage==1 && Remote.visible.count(4))
        {
            RTSVisibility(4);
            RTSMove(0,2050,0);
            SmokeStage=2;
        }
        else if (Sight && SmokeStage==2 && !Remote.visible.count(4))
        {
            RTSVisibility(4);
            SmokeStage=3;
        }
        else if (Sight && SmokeStage==3 && Sight->Memory.IsEmpty() &&
            Remote.active.empty() && Remote.visible.at(12).transform.position.y==2050)
        {
            RTSVisibility(4);
            RTSIntelligence();
            RTSNetReset();
            RTSNetCompare();
            SmokeStage=4;
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSDiplomacySmoke")) && Remote.visible.count(12))
    {
        const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
        const auto* Row=State ? State->View().Header() : nullptr;
        if (Row && !SmokeStage && Row->DiplomacyText.Contains(TEXT("Hostile West=Dawn")))
        {
            RTSDiplomacy();
            RTSTreaty(4);
            RTSTreaty(3);
            SmokeStage=1;
        }
        else if (Row && SmokeStage==1 && Row->CoWinnerId>=0)
        {
            RTSDiplomacy();
            RTSOutcome();
            SmokeStage=2;
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSStatusSmoke")) && Remote.visible.count(4) && Remote.visible.count(12))
    {
        const auto& West=Remote.visible.at(4);
        if (!SmokeStage)
        {
            SmokeStage=1;
            RTSSelect(12);
            RTSCast(TEXT("VenomDart"),4);
        }
        else if (SmokeStage==1 && !West.statuses.empty())
        {
            SmokeStage=2;
            RTSStatus(4);
        }
        else if (SmokeStage==2 && West.statuses.empty() && West.health==135)
        {
            SmokeStage=3;
            RTSStatus(4);
            RTSHealth(4);
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSAbilitySmoke")) && Remote.visible.count(4) && Remote.visible.count(12))
    {
        if (!SmokeStage)
        {
            SmokeStage=1;
            ServerAbility(++NextRequest,4,TEXT("ArcShot"),12);
            RTSSelect(12);
            RTSCast(TEXT("ArcShot"),4);
            RTSCancelCast();
            RTSCast(TEXT("ArcShot"),4);
        }
        else if (SmokeStage==1 && Remote.visible.at(4).health==75)
        {
            SmokeStage=2;
            RTSHealth(4);
            RTSHealth(12);
            RTSAbilities();
            RTSCast(TEXT("ArcShot"),4);
        }
    }
    if (!SmokeStage && FParse::Param(FCommandLine::Get(),TEXT("RTSUpgradeSmoke")) &&
        Remote.visible.count(4) && Remote.visible.count(12) &&
        Remote.visible.at(4).maxHealth==150 && Remote.visible.at(12).maxHealth==180)
    {
        SmokeStage=1;
        RTSHealth(4);
        RTSHealth(12);
        RTSAttributes(5);
    }
    if (!SmokeStage && Remote.visible.size()==2 && FParse::Param(FCommandLine::Get(),TEXT("RTSStateSmoke")))
    {
        SmokeStage=1;
        RTSVariables();
        RTSTimers();
        RTSVariable(TEXT("Reserve"));
        RTSTimer(TEXT("WestClock"));
        RTSSetVariable(TEXT("Supplies"),TEXT("999"));
        RTSVariable(TEXT("Supplies"));
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSPassSmoke")) &&
        MissionView.MissionId==TEXT("OperationNorthernPass") && Remote.visible.count(1))
    {
        const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
        const auto* Header=State ? State->View().Header() : nullptr;
        if (SmokeStage==0 && Header && Header->StartedAt && !Header->EndedAt && CanSelect(Remote.visible.at(1)))
        {
            if (!PadInjecting)
            {
                RTSSelect(1);
                RTSMove(-250,400,0);
                RTSQueueMove(600,400,0);
                RTSQueueMove(600,-400,0);
            }
            SmokeStage=1;
        }
        if (SmokeStage<2 && Header && Header->EndedAt && MissionView.Status==TEXT("FINISHED") &&
            MissionView.Variables.Contains(TEXT("RouteStage=3")) && Remote.active.empty())
        {
            SpatialMessage(TEXT("Pass route complete"));
            RTSOutcome();
            RTSNetCompare();
            SmokeStage=2;
        }
    }
    if (bReference && FParse::Param(FCommandLine::Get(),TEXT("RTSReferenceSmoke")))
    {
        if (SmokeStage==-2 && !LobbyView.Revision) SmokeStage=0;
        CheckReference();
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSOutcomeSmoke"))) CheckOutcome();
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSMultiplayerSmoke"))) CheckMultiplayer();
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSDedicatedSmoke")) &&
        Remote.visible.size()==2 && Remote.visible.count(1) && Remote.visible.count(2))
    {
        const auto& A=Remote.visible.at(1);
        const auto& B=Remote.visible.at(2);
        if (A.owner==B.owner || CanSelect(A)==CanSelect(B)) return;
        const int32 Mine=CanSelect(A)?1:2;
        if (SmokeStage==0 && A.transform.position.x==0 && B.transform.position.x==-480)
        {
            if (!PadInjecting)
            {
                RTSSelect(Mine);
                if (Picked.ids().size()!=1) return;
            }
            ServerOrder(++NextRequest,static_cast<uint8>(rts::Action::Move),
                {static_cast<uint64>(3-Mine)},FVector(50,0,0),false,0);
            if (!PadInjecting) RTSMove(Mine==1?0:-480,Mine==1?500:-500,0);
            SpatialMessage(FString::Printf(TEXT("Dedicated owned starter %d"),Mine));
            SmokeStage=10;
        }
        if (SmokeStage==10 && Remote.active.empty() &&
            A.transform.position.y==500 && B.transform.position.y==-500)
        {
            SpatialMessage(TEXT("Dedicated moves converged"));
            RTSNetCompare();
            SmokeStage=11;
        }
    }
#endif
}

void ARTSCommander::RefreshView(float DeltaTime)
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!State || !PS || !State->View().Received) return;
    const auto& View=State->View();
    if (ViewPlayer!=PS->GetPlayerId() || !IsValid(RemoteMeshes))
    {
        ClearView();
        RemoteMeshes=GetWorld()->SpawnActor<ARTSVisuals>();
        if (!RemoteMeshes) return;
        ViewPlayer=PS->GetPlayerId();
        if (RemoteRules)
            for (const auto& Type:RemoteRules->Types)
                if (Type) RemoteMeshes->Configure(*Type);
    }
    if (RemoteRules) RemoteMeshes->AdvanceRemote(DeltaTime*RemoteRules->Hertz);
    // GameState and the owner-only array each start at delivery one. Include
    // the source so a public header cannot mask the first private snapshot.
    const uint64 Delivery=(View.Received<<1) | (&View==&PrivateView ? 1ULL : 0ULL);
    if (LastDelivery!=Delivery)
    {
        LastDelivery=Delivery;
        const auto* Sight=View.SightFor(ViewPlayer);
        TSet<uint64> Live;
        for (const auto& Row:View.Items)
        {
            if (!Row.EntityId || (Sight && !Sight->Has(Row.EntityId))) continue;
            Live.Add(Row.EntityId);
            const auto& P=Row.Position;
            const auto& Q=Row.Orientation;
            rts::Entity E{Row.PlayerId,Row.TypeKey,0,0,{{P.X,P.Y,P.Z},{Q.X,Q.Y,Q.Z,Q.W}},Row.Discontinuity,
                {Row.DepositKey,Row.Remaining,Row.CargoKey,Row.Cargo,Row.SourceId,Row.DestinationId,Row.bStorage},
                {Row.BuilderId,Row.WorkDone,Row.WorkRequired}};
            auto& Queue=E.production;
            for (uint64 Order:Row.ProductionOrders) Queue.orders.push_back(Order);
            E.attackTarget=Row.AttackTarget;
            E.nextFire=Row.NextFire;
            E.health=Row.Health;
            E.maxHealth=Row.MaxHealth;
            for (const auto& Status:Row.Statuses)
            {
                rts::StatusEffect Effect;
                Effect.id=TCHAR_TO_UTF8(*Status.Id);
                Effect.speedPercent=Status.SpeedPercent;
                Effect.protection=Status.Protection;
                Effect.harmful=Status.bHarmful;
                E.statuses.push_back({Effect,Status.Stacks,Status.Expires,0});
            }
            Queue.product=Row.Product;
            Queue.done=Row.TrainingDone;
            Queue.required=Row.TrainingRequired;
            Queue.blocked=Row.bExitBlocked;
            Queue.hasRally=Row.bHasRally;
            Queue.rally={Row.RallyPoint.X,Row.RallyPoint.Y,Row.RallyPoint.Z};
            if (Remote.receive(Row.EntityId,Row.ChangedAt,E) && !Remote.active.count(Row.EntityId))
                RemoteMeshes->Sync(Row.EntityId,&E,ViewPlayer);
            if (!CanSelect(E)) Picked.forget(Row.EntityId);
        }
        for (auto It=Remote.visible.begin();It!=Remote.visible.end();)
        {
            const auto Id=(It++)->first;
            if (Live.Contains(Id)) continue;
            RemoteMeshes->Sync(Id,nullptr,ViewPlayer);
            Remote.forget(Id);
            Picked.forget(Id);
        }
    }
    Remote.advance(DeltaTime,[this](rts::Id Id,const rts::Entity& E){
        RemoteMeshes->Sync(Id,&E,ViewPlayer);
    });
}

void ARTSCommander::RTSVisibility(int32 EntityNumber)
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* PS=GetPlayerState<APlayerState>();
    const auto* Sight=State && PS ? State->View().SightFor(PS->GetPlayerId()) : nullptr;
    if (!Sight || EntityNumber<=0) return SpatialMessage(TEXT("Visibility unavailable"));
    const uint64 Id=static_cast<uint64>(EntityNumber);
    const auto* Last=Sight->Memory.FindByPredicate([Id](const auto& Item){return Item.Id==Id;});
    if (Last)
        return SpatialMessage(FString::Printf(TEXT("Visibility #%d remembered K%d at %.0f %.0f %.0f tick=%llu"),
            EntityNumber,Last->Key,Last->Point.X,Last->Point.Y,Last->Point.Z,static_cast<unsigned long long>(Last->Seen)));
    SpatialMessage(FString::Printf(TEXT("Visibility #%d %s"),EntityNumber,
        Sight->Has(Id) ? TEXT("visible") : TEXT("hidden")));
}

void ARTSCommander::RTSNetOverlay()
{
    bNetOverlay=!bNetOverlay;
}

void ARTSCommander::RTSNetReset()
{
    if (HasAuthority()) { SpatialMessage(TEXT("Only clients have a remote view.")); return; }
    Picked={};
    ClearView();
    RefreshView(0);
    SpatialMessage(TEXT("Rebuilt local presentation from received records."));
}

uint32 FRTSNetSnapshot::Digest() const
{
    // Order-independent diagnostic fingerprint of the wire records.
    uint32 Sum=0;
    for (const auto& Row:Items)
    {
        uint32 H=GetTypeHash(Row.EntityId);
        auto Mix=[&](auto Value){ H=HashCombineFast(H,GetTypeHash(Value)); };
        if (!Row.EntityId)
        {
            Mix(Row.StartedAt); Mix(Row.EndedAt); Mix(Row.ObjectiveKey); Mix(Row.WinnerId); Mix(Row.CoWinnerId);
            for (TCHAR Letter:Row.ModeName) Mix(static_cast<uint32>(Letter));
            for (TCHAR Letter:Row.ModeGoal) Mix(static_cast<uint32>(Letter));
            Mix(Row.HoldPlayer); Mix(Row.HoldProgress); Mix(Row.HoldRequired);
            for (TCHAR Letter:Row.ComputerName) Mix(static_cast<uint32>(Letter));
            Mix(Row.SlotSpacing);
            for (TCHAR Letter:Row.FormationName) Mix(static_cast<uint32>(Letter));
            Mix(Row.AirType); Mix(Row.FlightHeight);
            for (const auto& Lane:Row.Lanes)
            {
                Mix(Lane.Lower.X); Mix(Lane.Lower.Y); Mix(Lane.Upper.X); Mix(Lane.Upper.Y); Mix(Lane.Height);
            }
            for (const auto& Z:Row.Territories)
            {
                for (TCHAR Letter:Z.Name) Mix(static_cast<uint32>(Letter));
                Mix(Z.Lower); Mix(Z.Upper); Mix(Z.Holder); Mix(Z.Claimant); Mix(Z.Progress);
                Mix(Z.Required); Mix(int32(Z.bContested)); Mix(Z.Resource); Mix(Z.Amount); Mix(Z.Period);
            }
            for (TCHAR Letter:Row.DiplomacyText) Mix(static_cast<uint32>(Letter));
            for (TCHAR Letter:Row.OutcomeRule) Mix(static_cast<uint32>(Letter));
            for (const auto& Vision:Row.Sight)
            {
                Mix(Vision.Viewer);
                for (auto Id:Vision.Live) Mix(Id);
                for (auto Cell:Vision.Ground) Mix(Cell);
                for (const auto& Last:Vision.Memory)
                {
                    Mix(Last.Id); Mix(Last.Seen); Mix(Last.Key);
                    Mix(Last.Point.X); Mix(Last.Point.Y); Mix(Last.Point.Z);
                }
            }
            Mix(Row.Participants.Num());
            for (int32 Player:Row.Participants) Mix(Player);
            Mix(Row.DefeatedPlayers.Num());
            for (int32 Player:Row.DefeatedPlayers) Mix(Player);
        }
        Mix(Row.DepositKey); Mix(Row.Remaining); Mix(Row.CargoKey); Mix(Row.Cargo); Mix(Row.SourceId); Mix(Row.DestinationId); Mix(Row.bStorage);
        Mix(Row.BuilderId); Mix(Row.WorkDone); Mix(Row.WorkRequired);
        Mix(Row.AttackTarget); Mix(Row.NextFire);
        Mix(Row.Health); Mix(Row.MaxHealth);
        for (const auto& Status:Row.Statuses)
        {
            for (TCHAR Letter:Status.Id) Mix(static_cast<uint32>(Letter));
            Mix(Status.Stacks); Mix(Status.Expires); Mix(Status.SpeedPercent);
            Mix(Status.Protection); Mix(Status.bHarmful);
        }
        Mix(Row.Product); Mix(Row.TrainingDone); Mix(Row.TrainingRequired);
        Mix(Row.bExitBlocked); Mix(Row.bHasRally); Mix(Row.ProductionOrders.Num());
        for (uint64 Order:Row.ProductionOrders) Mix(Order);
        for (double Value:{Row.RallyPoint.X,Row.RallyPoint.Y,Row.RallyPoint.Z}) Mix(Value==0. ? 0. : Value);
        Mix(Row.PlayerId); Mix(Row.TypeKey); Mix(Row.ChangedAt); Mix(Row.Discontinuity);
        const auto& P=Row.Position;
        const auto& Q=Row.Orientation;
        for (double Value:{P.X,P.Y,P.Z}) Mix(Value==0. ? 0. : Value);
        // FQuat::NetSerialize sends XYZ after forcing W non-negative. W is reconstructed.
        // Round away tiny normalization differences near 180 degrees.
        const double Scale=Q.W<0 ? -1.e7 : 1.e7;
        for (double Value:{Q.X,Q.Y,Q.Z}) Mix(FMath::RoundToInt(Value*Scale));
        Sum+=H;
    }
    return Sum;
}

void ARTSCommander::RTSNetCompare()
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* Marker=State ? State->View().Header() : nullptr;
    if (!Marker) { SpatialMessage(TEXT("Snapshot pending")); return; }
    ServerCheckView(Marker->ChangedAt,State->View().Digest());
}

void ARTSCommander::ServerCheckView_Implementation(uint64 Tick,uint32 Digest)
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    if (!State || GetWorld()->GetTimeSeconds()<NextCheck) return;
    NextCheck=GetWorld()->GetTimeSeconds()+.5;
    const auto& View=PrivateView.Header() ? PrivateView : State->View();
    if (!View.Header()) return;
    const TCHAR* Result=Tick!=View.Header()->ChangedAt ? TEXT("Different ticks, retry when idle") :
        (Digest==View.Digest() ? TEXT("Snapshot match") : TEXT("Snapshot mismatch"));
    ClientOrderResult(0,Result);
}

#if WITH_DEV_AUTOMATION_TESTS
// Only run against the explicit two-process fixture.
void ARTSCommander::CheckMultiplayer()
{
    if (!RemoteMeshes) return;
    const auto& Entities=Remote.visible;
    if (SmokeStage==0 && Entities.count(1) && Entities.count(2) && CanSelect(Entities.at(2)) && RemoteMeshes->Count()==5 && Entities.count(5) && Entities.count(3) && Entities.count(4))
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSEconomySmoke")))
        {
            RTSBuy(5);
            RTSBuy(5);
        }
        RTSSelect(1);
        if (!Picked.ids().empty()) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSVisualSmoke")))
        {
            FVector2D Pixel;
            const auto& P=Entities.at(2).transform.position;
            if (!ProjectWorldLocationToScreen(FVector(P.x,P.y,P.z),Pixel,true)) return;
            CommitPick(Pixel,Pixel,false,false);
            if (Picked.ids()!=rts::SelectionIds{2}) return;
            SpatialMessage(TEXT("Remote viewport pick passed"));
        }
        else RTSSelect(2);
        RTSSaveGroup(4);
        RTSClearSelection();
        RTSRecallGroup(4);
        if (Picked.ids()!=rts::SelectionIds{2}) return;
        SpatialMessage(TEXT("Remote presentation and owned selection passed"));
        ServerOrder(++NextRequest,static_cast<uint8>(rts::Action::Move),{1},FVector(99,0,0),false,0);
        ServerOrder(NextRequest,static_cast<uint8>(rts::Action::Move),{2},FVector(99,0,0),false,0);
        RTSMove(999999,0,0);
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSVisualSmoke")))
        {
            FVector2D Goal;
            if (!ProjectWorldLocationToScreen(FVector(0,900,0),Goal,true)) return;
            OrderAtCursor(Goal,false);
        }
        else RTSMove(0,1000,0);
        SmokeStage=1;
    }
    else if (SmokeStage==1 && Entities.count(2) && Entities.at(2).transform.position.y>30)
    {
        RTSStop();
        RTSMove(0,300,0);
        RTSQueueMove(0,450,100);
        SmokeStage=2;
    }
    else if (SmokeStage==2 && Entities.count(2) && Entities.count(1) && Remote.active.empty() &&
        Entities.at(2).transform.position.z==100 && Entities.at(2).transform.position.y==450 &&
        Entities.at(1).transform.position.x==600)
    {
        SpatialMessage(TEXT("Independent movement converged"));
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSVisualSmoke")))
        {
            FVector2D Pixel;
            if (!ProjectWorldLocationToScreen(FVector(600,450,150),Pixel,true)) return;
            OrderAtCursor(Pixel,false);
        }
        else RTSGather(3);
        SmokeStage=6;
    }
    else if (SmokeStage==6 && Entities.count(2) && Entities.count(3) &&
        Entities.at(2).harvest.cargo==32 && Entities.at(2).harvest.cargoKey==2 &&
        Entities.at(2).harvest.destination==4 && !Entities.at(3).harvest.remaining)
    {
        SpatialMessage(TEXT("Remote harvest converged"));
        SmokeStage=7;
    }
    else if (SmokeStage==7 && Entities.count(2) && !Entities.at(2).harvest.destination &&
        !Entities.at(2).harvest.cargo && Funds.Contains(TEXT("Energy 182/1000 (100 held)")) && Remote.active.empty())
    {
        SpatialMessage(TEXT("Remote delivery converged"));
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSVisualSmoke")))
        {
            FVector2D Pixel;
            if (!ProjectWorldLocationToScreen(FVector(-300,900,0),Pixel,true)) return;
            PreviewAtCursor(Pixel,11);
        }
        else RTSPreview(11,-300,900,0);
        SmokeStage=9;
    }
    else if (SmokeStage==9 && PreviewWidth>0 && bPreviewValid)
    {
        ConfirmPlacement();
        SmokeStage=8;
    }
    else if (SmokeStage==8 && Entities.count(6) && Entities.at(6).site.complete() &&
        Funds.Contains(TEXT("Metal 100/2000 (300 held)")) && Funds.Contains(TEXT("Energy 132/1000 (100 held)")) &&
        Remote.active.empty())
    {
        SpatialMessage(TEXT("Remote construction converged"));
        RTSRefund(5);
        RTSClearSelection();
        RTSSelect(5);
        RTSRally(500,-600,0);
        RTSProduce();
        RTSClearSelection();
        SmokeStage=12;
    }
    else if (SmokeStage==12 && Entities.count(5) && Entities.at(5).production.hasRally &&
        !Entities.at(5).production.orders.empty() && Entities.at(5).production.done>0)
    {
        SmokeStage=13;
    }
    else if (SmokeStage==13 && Entities.count(7) && Entities.at(7).key==5 &&
        Entities.at(7).owner==Entities.at(5).owner && Entities.at(5).production.orders.empty() &&
        Entities.at(7).transform.position.x==500 && Entities.at(7).transform.position.y==-600 &&
        Funds.Contains(TEXT("Metal 100/2000 (0 held)")) && Funds.Contains(TEXT("Energy 132/1000 (0 held)")) &&
        Remote.active.empty())
    {
        if (Entities.at(7).health!=105 || Entities.at(7).maxHealth!=150) return;
        RTSHealth(7);
        RTSSelect(7);
        if (Picked.ids()!=rts::SelectionIds{7}) return;
        RTSSaveGroup(5);
        SpatialMessage(TEXT("Remote production converged"));
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSVisualSmoke")))
        {
            FVector2D Pixel;
            if (!ProjectWorldLocationToScreen(FVector(600,0,80),Pixel,true)) return;
            OrderAtCursor(Pixel,false);
        }
        else RTSAttack(1);
        SmokeStage=14;
    }
    else if (SmokeStage==14 && Entities.count(1) && Entities.count(7) &&
        Entities.at(7).attackTarget==1 && Entities.at(7).nextFire && Entities.at(1).health<80)
    {
        SpatialMessage(TEXT("Remote attack replicated"));
        SmokeStage=15;
    }
    else if (SmokeStage==15 && !Entities.count(1) && Entities.count(7) &&
        !Entities.at(7).attackTarget && Remote.active.empty())
    {
        SpatialMessage(TEXT("Remote combat converged"));
        RTSNetCompare();
        SmokeStage=3;
    }
    else if (SmokeStage==4 && !Entities.count(2) && !Entities.count(7) && RemoteMeshes->Count()==4)
    {
        if (!Picked.ids().empty()) return;
        RTSRecallGroup(5);
        if (!Picked.ids().empty()) return;
        SpatialMessage(TEXT("Remote lethal damage cleanup passed"));
        RTSRecallGroup(4);
        if (Picked.ids().empty()) SpatialMessage(TEXT("Remote removal and group cleanup passed"));
        SmokeStage=5;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSClientViewTest,"RTS.Foundation.ClientView",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSClientViewTest::RunTest(const FString& Parameters)
{
    rts::ClientView View;
    rts::Entity E{7,1,0,0};
    View.receive(1,1,E);
    E.transform.position.x=100;
    View.receive(1,2,E);
    View.advance(.05,[](auto,const auto&){});
    TestTrue(TEXT("Halfway"),View.visible.at(1).transform.position.x==50);
    E.discontinuity=3;
    E.transform.position.x=-500;
    View.receive(1,3,E);
    TestTrue(TEXT("Teleport snaps"),View.active.empty() && View.visible.at(1).transform.position.x==-500);
    TestFalse(TEXT("No stale updates"),View.receive(1,2,E));
    FRTSNetSnapshot Wire;
    auto& Row=Wire.Items.AddDefaulted_GetRef();
    Row.EntityId=1;
    Row.Orientation=FQuat(.5,.5,.5,-.5);
    const uint32 Expected=Wire.Digest();
    Row.Orientation=FQuat(-.5,-.5,-.5,.5000000000000001);
    TestTrue(TEXT("Wire sign and reconstructed W"),Wire.Digest()==Expected);
    Row.Orientation=FQuat::Identity;
    TestTrue(TEXT("Different heading detected"),Wire.Digest()!=Expected);
    TestFalse(TEXT("Reject invalid order"),rts::validOrder(rts::Action::Destroy,{},2,1,1));
    return true;
}
#endif
