#include "RTSMatch.h"
#include "RTSTerrainDefinition.h"
#include "RTSVisuals.h"
#include "RTSSnapshot.h"
#include <limits>
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"
#include "TimerManager.h"

namespace
{
FVector MovementPoint(rts::Vector3 P) { return FVector(P.x,P.y,P.z); }

// Keep the zero-Z regression case out of MSVC constant-folding (C4723).
FORCENOINLINE bool PlanePoint(const FVector& Origin,const FVector& Ray,double Z,FVector& Goal)
{
    if (FMath::Abs(Ray.Z)<1.e-7) return false;
    const double T=(Z-Origin.Z)/Ray.Z;
    if (T<=0) return false;
    Goal=Origin+T*Ray;
    return !Goal.ContainsNaN();
}

bool CursorGround(UWorld* World,const FVector& Origin,const FVector& Direction,double Z,FVector& Goal)
{
    const auto* Surface=ARTSTerrainSurface::Find(World);
    if (!Surface) return PlanePoint(Origin,Direction,Z,Goal);
    rts::Vector3 Point;
    if (!Surface->Grid().hit({Origin.X,Origin.Y,Origin.Z},{Direction.X,Direction.Y,Direction.Z},Point)) return false;
    Goal=MovementPoint(Point);
    return true;
}
}

void ARTSCommander::PanelPoint(const FVector2D& Cursor,rts::hud::Action Tool)
{
    FVector Origin,Direction,Point;
    if (!DeprojectScreenPositionToWorld(Cursor.X,Cursor.Y,Origin,Direction) ||
        !CursorGround(GetWorld(),Origin,Direction,Rig.focus.z,Point))
        return NotifyPlayer(TEXT("Choose a point on the ground"));
    if (Tool==rts::hud::Action::Rally) RTSRally(Point.X,Point.Y,Point.Z);
    else IssueOrder(rts::Action::Move,Point,true);
}

void ARTSCommander::PreviewAtCursor(const FVector2D& Cursor,int32 TypeKey)
{
    FVector Origin,Direction,Point;
    if (DeprojectScreenPositionToWorld(Cursor.X,Cursor.Y,Origin,Direction) &&
        CursorGround(GetWorld(),Origin,Direction,Rig.focus.z,Point))
        RTSPreview(TypeKey,Point.X,Point.Y,Point.Z);
    else
        SpatialMessage(TEXT("No placement point on the focus plane."));
}

void ARTSCommander::OrderAtCursor(const FVector2D& Cursor,bool Append)
{
    if (Picked.ids().empty()) return;
    FVector Origin,Direction,Goal;
    if (!DeprojectScreenPositionToWorld(Cursor.X,Cursor.Y,Origin,Direction) ||
        !CursorGround(GetWorld(),Origin,Direction,Rig.focus.z,Goal))
    {
        ClientMessage(TEXT("No point on the focus plane under the cursor."));
        return;
    }
    if (Picked.ids().size()==1)
    {
        const auto& Entities=LocalEntities();
        auto Factory=Entities.find(*Picked.ids().begin());
        if (Factory!=Entities.end() && Factory->second.production.product)
            return RTSRally(Goal.X,Goal.Y,Goal.Z);
    }
    if (!Append)
    {
        if (auto* Meshes=LocalMeshes())
        {
            const auto* PS=GetPlayerState<APlayerState>();
            if (!PS) return;
            double Distance=std::numeric_limits<double>::max();
            uint64 SourceId=0;
            for (const auto& Pair:LocalEntities())
                if ((Pair.second.harvest.depositKey || Pair.second.harvest.storage || Pair.second.owner!=PS->GetPlayerId()) && Meshes->HitParts(Pair.first,Origin,Direction,Distance))
                    SourceId=Pair.first;
            if (SourceId)
            {
                const auto& Hit=LocalEntities().at(SourceId);
                if (!Hit.harvest.depositKey && Hit.owner!=PS->GetPlayerId())
                    return IssueOrder(rts::Action::Attack,FVector::ZeroVector,false,SourceId);
                const bool Storage=Hit.harvest.storage;
                IssueOrder(Storage ? rts::Action::Deliver : rts::Action::Gather,FVector::ZeroVector,false,SourceId);
                return;
            }
        }
    }
    IssueOrder(Append ? rts::Action::AppendMove : rts::Action::Move,Goal,true);
}

void ARTSCommander::RTSMove(double X,double Y,double Z)
{
    IssueOrder(rts::Action::Move,FVector(X,Y,Z),false);
}

void ARTSCommander::RTSQueueMove(double X,double Y,double Z)
{
    IssueOrder(rts::Action::AppendMove,FVector(X,Y,Z),false);
}

void ARTSCommander::RTSStop()
{
    IssueOrder(rts::Action::Stop,FVector::ZeroVector,true);
}

void ARTSCommander::RTSGather(int32 DepositId)
{
    if (DepositId<=0) return SpatialMessage(TEXT("Expected a positive deposit ID"));
    IssueOrder(rts::Action::Gather,FVector::ZeroVector,false,static_cast<uint64>(DepositId));
}

void ARTSCommander::RTSDeliver(int32 DepotId)
{
    if (DepotId<=0) return SpatialMessage(TEXT("Expected a positive depot ID"));
    IssueOrder(rts::Action::Deliver,FVector::ZeroVector,false,static_cast<uint64>(DepotId));
}

void ARTSCommander::RTSHarvest()
{
    for (const auto& Pair:LocalEntities())
    {
        const auto& H=Pair.second.harvest;
        if (H.storage)
            SpatialMessage(FString::Printf(TEXT("Depot #%llu owner=P%d"),
                static_cast<unsigned long long>(Pair.first),Pair.second.owner));
        else if (H.depositKey)
            SpatialMessage(FString::Printf(TEXT("Deposit #%llu resource=%d remaining=%d"),
                static_cast<unsigned long long>(Pair.first),H.depositKey,H.remaining));
        else if (H.cargo || H.source || Picked.ids().count(Pair.first))
            SpatialMessage(FString::Printf(TEXT("Worker #%llu resource=%d cargo=%d source=%llu destination=%llu"),
                static_cast<unsigned long long>(Pair.first),H.cargoKey,H.cargo,static_cast<unsigned long long>(H.source),
                static_cast<unsigned long long>(H.destination)));
    }
}

void ARTSCommander::RTSFormation(const FString& Pattern)
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* Row=State ? State->View().Header() : nullptr;
    if (!Row || !Row->SlotSpacing) return SpatialMessage(TEXT("Formations unavailable"));
    rts::Shape Choice;
    if (!rts::parseShape(TCHAR_TO_UTF8(*Pattern),Choice))
        return SpatialMessage(TEXT("Expected Default, Line, Wedge, Column or Free"));
    FormationChoice=static_cast<uint8>(Choice);
    const FString Name=FormationChoice ? FString(UTF8_TO_TCHAR(rts::shapeName(Choice))) : Row->FormationName;
    SpatialMessage(FString::Printf(TEXT("Formation mode=%s spacing=%d"),*Name,Row->SlotSpacing));
}

void ARTSCommander::IssueOrder(rts::Action Action,FVector Goal,bool KeepAltitude,uint64 SourceId)
{
    if (!IsLocalController()) return;
    if (Picked.ids().empty())
    {
        ClientMessage(TEXT("Select an owned entity first."));
        return;
    }
    TArray<uint64> Targets;
    for (auto Id:Picked.ids()) Targets.Add(Id);
    ServerOrder(++NextRequest,static_cast<uint8>(Action),Targets,Goal,KeepAltitude,SourceId,FormationChoice);
}

void ARTSCommander::ClientOrderResult_Implementation(uint64 Sequence,const FString& Status)
{
    if (!Sequence)
    {
        SpatialMessage(Status);
#if WITH_DEV_AUTOMATION_TESTS
        if (SmokeStage==3 && Status==TEXT("Snapshot match"))
        {
            SmokeStage=4;
            RTSRemove(2);
        }
#endif
        return;
    }
    if ((bReference || Pad.active || CommandProfile()) && !Status.StartsWith(TEXT("Submitted")) && Status!=TEXT("Accepted"))
    {
        FString Message=Status;
        if (Status.Contains(TEXT("result=34"))) Message=TEXT("Insufficient available resources");
        else if (Status.Contains(TEXT("result=33"))) Message=TEXT("Site occupied. Choose another location.");
        else if (Status.Contains(TEXT("result=9"))) Message=TEXT("Selected unit cannot perform this action");
        else if (Status.Contains(TEXT("result=42"))) Message=TEXT("Training queue full");
        NotifyPlayer(Message);
    }
    SpatialMessage(FString::Printf(TEXT("Order %llu: %s"),static_cast<unsigned long long>(Sequence),*Status));
}

void ARTSCommander::ServerOrder_Implementation(uint64 Sequence,uint8 Kind,const TArray<uint64>& Targets,
    FVector Goal,bool KeepAltitude,uint64 SourceId,uint8 Pattern)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    const auto Action=static_cast<rts::Action>(Kind);
    if (!Match || !PS || Pattern>static_cast<uint8>(rts::Shape::Free) || (Action==rts::Action::Gather || Action==rts::Action::Deliver || Action==rts::Action::Attack)!=(SourceId!=0) || !rts::validOrder(Action,{Goal.X,Goal.Y,Goal.Z},Sequence,LastRequest,Targets.Num()))
    {
        ClientOrderResult(Sequence,TEXT("Invalid or stale request"));
        return;
    }
    LastRequest=Sequence;
    auto& Model=Match->Simulation;
    if (!Model.canPlay(PS->GetPlayerId()))
        return ClientOrderResult(Sequence,TEXT("Match finished or player eliminated"));
    if (Action==rts::Action::Attack && !Model.systems().combat)
        return ClientOrderResult(Sequence,TEXT("Combat disabled by manifest"));
    if (Model.queued()+static_cast<size_t>(Targets.Num())>rts::Model::commandLimit)
    {
        ClientOrderResult(Sequence,TEXT("Insufficient queue capacity"));
        return;
    }
    // Resolve all IDs before admission. No player, offsets or paths are trusted from the client.
    const auto& State=Model.state();
    FVector Center=FVector::ZeroVector;
    uint64 Previous=0;
    int32 Count=0;
    for (uint64 Id:Targets)
    {
        const auto It=State.find(Id);
        if (Id<=Previous || It==State.end() || !CanSelect(It->second))
        {
            ClientOrderResult(Sequence,TEXT("Forbidden or missing target"));
            return;
        }
        Previous=Id;
        Center+=(MovementPoint(It->second.transform.position)-Center)/static_cast<double>(++Count);
    }
    const auto Shape=static_cast<rts::Shape>(Pattern);
    if (Count>1 && Model.formationRules().enabled() && Shape!=rts::Shape::Free &&
        (Action==rts::Action::Move || Action==rts::Action::AppendMove))
    {
        rts::FormationOrder Order{PS->GetPlayerId(),{},{Goal.X,Goal.Y,Goal.Z},Shape,
            Action==rts::Action::AppendMove,Sequence};
        for (uint64 Id:Targets) Order.members.push_back(Id);
        if (!Model.submitFormation(std::move(Order)))
            return ClientOrderResult(Sequence,TEXT("Invalid formation goal or group size (2-64)"));
        return ClientOrderResult(Sequence,FString::Printf(TEXT("Submitted formation for %d units."),Count));
    }
    for (uint64 Id:Targets)
    {
        const FVector Offset=MovementPoint(State.at(Id).transform.position)-Center;
        const rts::Vector3 Target{Goal.X+Offset.X,Goal.Y+Offset.Y,Goal.Z};
        Model.submit({Action,PS->GetPlayerId(),0,Id,{Target,{}},KeepAltitude,Sequence,SourceId});
    }
    ClientOrderResult(Sequence,FString::Printf(TEXT("Submitted %d orders for the next tick."),Count));
}

void ARTSCommander::RTSNavigation()
{
    bShowNavigation=!bShowNavigation;
    ClientMessage(bShowNavigation ? TEXT("Routes and barriers on") : TEXT("Routes and barriers off"));
}

void ARTSCommander::RTSRoutes()
{
    const auto* Match=Diagnostics();
    if (!Match) return;
    const auto& Model=Match->Simulation;
    SpatialMessage(FString::Printf(TEXT("Navigation: %d barriers, %d selected"),
        static_cast<int32>(Model.barriers().size()),static_cast<int32>(Picked.ids().size())));
    const auto& Lanes=Model.navigationRules();
    if (Lanes.enabled())
        SpatialMessage(FString::Printf(TEXT("Navigation air=K%d altitude=%d ground=%d air=%d spacing=%d yield=%d"),
            Lanes.airType,Lanes.altitude,int32(Lanes.ground.size()),int32(Lanes.air.size()),Lanes.spacing,Lanes.yieldTicks));
    for (auto Id:Picked.ids())
    {
        const auto* Path=Model.route(Id);
        FString Line=FString::Printf(TEXT("#%llu"),static_cast<unsigned long long>(Id));
        if (!Path) Line+=TEXT(" idle");
        else for (const auto& P:*Path)
            Line+=FString::Printf(TEXT(" %s(%.1f %.1f %.1f)"),P.destination?TEXT("goal"):TEXT("via"),
                P.position.x,P.position.y,P.position.z);
        SpatialMessage(Line);
    }
}

void ARTSDebugHUD::DrawNavigation(const ARTSCommander& PC,const ARTSMatch& Match)
{
    const auto& Model=Match.Simulation;
    FVector Eye;
    FRotator View;
    PC.GetPlayerViewPoint(Eye,View);
    const FVector Forward=View.Vector();
    const FLinearColor Danger(1.f,.25f,.12f), Cyan(.08f,.85f,1.f), Gold(1.f,.78f,.12f);
    auto Segment=[&](FVector A,FVector B,FLinearColor Color,float Thickness)
    {
        const double DA=(A-Eye)|Forward,DB=(B-Eye)|Forward;
        constexpr double NearPlane=20.;
        if (DA<=NearPlane && DB<=NearPlane) return;
        if (DA<NearPlane) A+=(B-A)*((NearPlane-DA)/(DB-DA));
        else if (DB<NearPlane) B+=(A-B)*((NearPlane-DB)/(DA-DB));
        const FVector P=Project(A),Q=Project(B);
        DrawLine(P.X,P.Y,Q.X,Q.Y,Color,Thickness);
    };
    for (const auto& B:Model.barriers())
    {
        const double Z=PC.Rig.focus.z;
        const FVector Corners[]={{B.x0,B.y0,Z},{B.x0,B.y1,Z},{B.x1,B.y1,Z},{B.x1,B.y0,Z}};
        for (int32 I=0;I<4;++I) Segment(Corners[I],Corners[(I+1)%4],Danger,3);
        Segment(Corners[0],Corners[2],Danger,1);
        Segment(Corners[1],Corners[3],Danger,1);
    }
    for (auto Id:PC.Picked.ids())
    {
        const auto* Path=Model.route(Id);
        if (!Path) continue;
        FVector Previous=MovementPoint(Model.state().at(Id).transform.position);
        for (const auto& Point:*Path)
        {
            const FVector Target=MovementPoint(Point.position);
            Segment(Previous,Target,Cyan,2);
            if (((Target-Eye)|Forward)>20.)
            {
                const FVector P=Project(Target);
                const float Size=Point.destination?6.f:3.f;
                DrawRect(Point.destination?Gold:Cyan,P.X-Size,P.Y-Size,Size*2,Size*2);
                if (Point.destination) DrawRect(FLinearColor::Black,P.X-3,P.Y-3,6,6);
            }
            Previous=Target;
        }
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSMovementTest,"RTS.Foundation.Movement",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSMovementTest::RunTest(const FString& Parameters)
{
    FVector Point;
    TestTrue(TEXT("Elevated focus plane"),PlanePoint({0,0,500},{1,0,-1},100,Point) &&
        Point.Equals(FVector(400,0,100)));
    TestFalse(TEXT("Parallel ray"),PlanePoint({0,0,500},{1,0,0},100,Point));
    rts::Model Model;
    Model.configure(20,{{1,0}}, {},{{-250,300,250,650}},160);
    Model.setPaused(true);
    Model.submit({rts::Action::Spawn,7,1,0});
    Model.submit({rts::Action::Move,7,0,1,{{0,1000,0},{}}});
    Model.step();
    const auto* Path=Model.route(1);
    TestTrue(TEXT("Detour"),Path && Path->size()>1);
    const auto P=Model.state().at(1).transform.position;
    TestTrue(TEXT("One tick"),FMath::IsNearlyEqual(rts::pathLength({},P),25.,1.e-7));
    for (int I=0;I<80;++I) Model.step();
    TestTrue(TEXT("Arrival"),!Model.route(1) && Model.state().at(1).transform.position.y==1000);
    return !HasAnyErrors();
}
#endif

void ARTSCommander::ScheduleMovementCheck()
{
#if WITH_DEV_AUTOMATION_TESTS
    if (!FParse::Param(FCommandLine::Get(),TEXT("RTSMovementSmoke"))) return;
    FTimerHandle Check;
    GetWorld()->GetTimerManager().SetTimer(Check,FTimerDelegate::CreateWeakLambda(this,[this]()
    {
        auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
        if (!Match || !Match->Simulation.isPaused() || Picked.ids()!=rts::SelectionIds{1}) return;
        FVector2D Pixel;
        if (!ProjectWorldLocationToScreen(FVector(0,1050,0),Pixel,true)) return;
        const FVector2D FirstPixel=Pixel;
        OrderAtCursor(Pixel,false);
        if (!ProjectWorldLocationToScreen(FVector(520,1100,0),Pixel,true)) return;
        OrderAtCursor(Pixel,true);
        RTSStep();
        const auto* Path=Match->Simulation.route(1);
        // Deprojection uses whole viewport pixels. Check both axes at screen precision.
        auto HitsPixel=[&](const rts::RoutePoint& P,const FVector2D& Expected)
        {
            FVector2D Actual;
            return P.destination && ProjectWorldLocationToScreen(MovementPoint(P.position),Actual,true) &&
                FMath::Abs(Actual.X-Expected.X)<=1.01 && FMath::Abs(Actual.Y-Expected.Y)<=1.01;
        };
        if (Path && Path->size()==4 && HitsPixel(Path->at(2),FirstPixel) && HitsPixel(Path->back(),Pixel) &&
            FMath::Abs(Path->front().position.x)>410.)
        {
            UE_LOG(LogTemp,Display,TEXT("RTS movement viewport checks passed"));
        }
        RTSRoutes();
    }),.75f,false);
#endif
}
