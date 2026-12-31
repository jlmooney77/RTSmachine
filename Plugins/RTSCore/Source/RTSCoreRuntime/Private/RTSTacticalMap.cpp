#include "RTSTacticalMap.h"
#include "RTSMatch.h"
#include "RTSPresentationSubsystem.h"
#include "RTSSnapshot.h"
#include "RTSTerrainDefinition.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"

FString URTSTacticalMapDefinition::ValidateMap() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*TacticalId))) return TEXT("Invalid tactical map ID");
    if (Size<140 || Size>280) return TEXT("Tactical size must be 140 to 280");
    if (!bUseWorldBounds && (Lower.ContainsNaN() || Upper.ContainsNaN() ||
        Upper.X-Lower.X<1 || Upper.Y-Lower.Y<1)) return TEXT("Invalid tactical map extent");
    return {};
}

namespace {
rts::hud::TacticalMap MakeTactical(const rts::hud::Layout& Layout,const rts::CameraRig& Rig,
    const URTSTacticalMapDefinition& Def)
{
    return {Layout,double(Def.Size),Rig.limits(),{Def.Lower.X,Def.Lower.Y,0},
        {Def.Upper.X,Def.Upper.Y,0},Def.bUseWorldBounds};
}
}

bool ARTSCommander::TacticalInput(const FVector2D& Cursor,bool Left,bool Right)
{
    using A=rts::hud::Action;
    const auto* View=GetWorld()->GetSubsystem<URTSPresentationSubsystem>();
    if (!View || !View->TacticalMap || Pad.active) return false;
    int32 W,H;
    GetViewportSize(W,H);
    const auto Map=MakeTactical({double(W),double(H),CompactHUD(CommandProfile()->bCompact)},Rig,*View->TacticalMap);
    if (!Map.frame.contains(Cursor.X,Cursor.Y)) return false;
    bPicking=bDraggingView=false;
    if ((!Left && !Right) || PaintedPanel.locked) return true;
    const auto Current=CommandPanel();
    if (Current.locked) return true;
    if (Right && (PanelTool!=A::None || PreviewWidth>0)) return false; // panel cancellation
    rts::Vector3 Point;
    if (!Map.point(Cursor.X,Cursor.Y,Point)) return true;
    if (const auto* Surface=ARTSTerrainSurface::Find(GetWorld())) Point=Surface->Grid().project(Point);
    if (Left && PanelTool==A::None)
    {
        Rig.goTo(Point);
        return true;
    }
    if (PanelTool==A::Preview || PreviewWidth>0) return true;
    const auto Tool=PanelTool;
    PanelTool=A::None;
    const auto& Units=LocalEntities();
    for (const auto Id:Current.selection)
    {
        const auto It=Units.find(Id);
        if (It==Units.end() || !CanSelect(It->second)) return true;
    }
    for (int I=0;I<rts::hud::Layout::count;++I)
    {
        const A Action=Current.buttons[I].action;
        if ((Action!=A::Move && Action!=A::Rally) || (Tool!=A::None && Tool!=Action) ||
            !Current.allows(I,PaintedPanel)) continue;
        TacticalPing=FVector(Point.x,Point.y,Point.z);
        TacticalUntil=GetWorld()->GetTimeSeconds()+1.;
        if (Action==A::Rally) RTSRally(Point.x,Point.y,Point.z);
        else
        {
            const bool Queue=IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
            IssueOrder(Queue?rts::Action::AppendMove:rts::Action::Move,TacticalPing,true);
        }
        return true;
    }
    NotifyPlayer(TEXT("Select a mobile unit or producer"));
    return true;
}

void ARTSDebugHUD::DrawTacticalMap(ARTSCommander& PC,const URTSHUDDefinition& Profile)
{
    const auto* View=GetWorld()->GetSubsystem<URTSPresentationSubsystem>();
    if (!View || !View->TacticalMap) return;
    const auto& Def=*View->TacticalMap;
    const int32 W=Canvas->ClipX,H=Canvas->ClipY;
    const rts::hud::Layout Layout(W,H,PC.CompactHUD(Profile.bCompact));
    const auto Map=MakeTactical(Layout,PC.Rig,Def);
    if (!Map.scale) return;
    const auto& Frame=Map.frame;
    const auto& Plot=Map.plot;
    const float S=Layout.scale;
    const auto Accent=PC.HighContrast()?FLinearColor(0,1,1):Profile.Accent;
    const FLinearColor Soft(.56f,.71f,.84f),Gold(1,.78f,.2f),White(1,1,1);
    DrawRect(FLinearColor(.007f,.015f,.034f,.98f),Frame.x,Frame.y,Frame.w,Frame.h);
    DrawRect(Accent,Frame.x,Frame.y,Frame.w,2*S);
    DrawText(TEXT("TACTICAL    /    +Y"),Accent,Frame.x+8*S,Frame.y+6*S,nullptr,S);
    DrawText(TEXT("L  View     R  Order"),Soft,Frame.x+8*S,Frame.y+Frame.h-20*S,nullptr,S);
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const int Viewer=PC.GetPlayerState<APlayerState>()->GetPlayerId();
    const auto* Sight=State->View().SightFor(Viewer);
    DrawRect(Sight?FLinearColor(.013f,.025f,.04f):FLinearColor(.035f,.088f,.119f),Plot.x,Plot.y,Plot.w,Plot.h);
    if (Sight)
    {
        constexpr int N=rts::SightView::width,Cell=rts::SightView::cell;
        for (int I=0;I<N*N && I<Sight->Ground.Num();++I)
        {
            if (!Sight->Ground[I]) continue;
            const double X=(I%N-N/2)*Cell,Y=(I/N-N/2)*Cell;
            const double L=std::max(Plot.x,Map.x(X)),R=std::min(Plot.x+Plot.w,Map.x(X+Cell));
            const double T=std::max(Plot.y,Map.y(Y+Cell)),B=std::min(Plot.y+Plot.h,Map.y(Y));
            if (R>L && B>T) DrawRect(Sight->Ground[I]==2?FLinearColor(.07f,.19f,.21f):FLinearColor(.03f,.064f,.095f),L,T,R-L,B-T);
        }
    }
    for (int I=1;I<4;++I)
    {
        const double X=Plot.x+Plot.w*I/4,Y=Plot.y+Plot.h*I/4;
        const FLinearColor Grid(.19f,.4f,.49f,.3f);
        DrawLine(X,Plot.y,X,Plot.y+Plot.h,Grid);
        DrawLine(Plot.x,Y,Plot.x+Plot.w,Y,Grid);
    }
    auto Ring=[&](double X,double Y,float Radius,FLinearColor Color)
    {
        const double R=Radius*S;
        DrawLine(X-R,Y,X,Y-R,Color,S*1.5);
        DrawLine(X,Y-R,X+R,Y,Color,S*1.5);
        DrawLine(X+R,Y,X,Y+R,Color,S*1.5);
        DrawLine(X,Y+R,X-R,Y,Color,S*1.5);
    };
    if (Sight && Def.bShowMemory)
        for (const auto& Contact:Sight->Memory)
            if (!Sight->Has(Contact.Id) && Map.shows(Contact.Point.X,Contact.Point.Y))
                Ring(Map.x(Contact.Point.X),Map.y(Contact.Point.Y),4,Soft);
    for (const auto& Line:PC.MissionView.Rows)
        if (Line.bMarker && Line.Phase==1 && Map.shows(Line.Position.X,Line.Position.Y))
            Ring(Map.x(Line.Position.X),Map.y(Line.Position.Y),8,Gold);
    int Live=0;
    for (const auto& Pair:PC.LocalEntities())
    {
        const auto& Unit=Pair.second;
        const auto& P=Unit.transform.position;
        if ((Sight && !Sight->Has(Pair.first)) || !Map.shows(P.x,P.y)) continue;
        ++Live;
        const double X=Map.x(P.x),Y=Map.y(P.y);
        if (PC.PaintedPanel.selection.count(Pair.first)) Ring(X,Y,7,White);
        if (PC.HighContrast() && Unit.owner!=Viewer && Unit.owner>0)
        {
            DrawLine(X-4*S,Y-4*S,X+4*S,Y+4*S,White,2*S);
            DrawLine(X-4*S,Y+4*S,X+4*S,Y-4*S,White,2*S);
            continue;
        }
        DrawRect(Unit.owner==Viewer?Accent:Unit.owner<=0?Soft:FLinearColor(1,.32f,.19f),X-3*S,Y-3*S,6*S,6*S);
    }
    const auto& Focus=PC.Rig.focus;
    if (Map.shows(Focus.x,Focus.y))
    {
        const double X=Map.x(Focus.x),Y=Map.y(Focus.y);
        const double Angle=FMath::DegreesToRadians(PC.Rig.yaw);
        for (double Offset:{-.48,.48})
            DrawLine(X,Y,X+FMath::Cos(Angle+Offset)*15*S,Y-FMath::Sin(Angle+Offset)*15*S,White,2*S);
        Ring(X,Y,4,White);
    }
    if (GetWorld()->GetTimeSeconds()<PC.TacticalUntil && Map.shows(PC.TacticalPing.X,PC.TacticalPing.Y))
        Ring(Map.x(PC.TacticalPing.X),Map.y(PC.TacticalPing.Y),11,Accent);
#if WITH_DEV_AUTOMATION_TESTS
    if (!FParse::Param(FCommandLine::Get(),TEXT("RTSTacticalSmoke")) || GetWorld()->GetTimeSeconds()<.5f) return;
    if (GetNetMode()==NM_Client)
    {
        if (Sight && Sight->Has(2) && PC.PanelStep==0 && Live>0)
        {
            UE_LOG(LogTemp,Display,TEXT("RTS tactical viewer=%d live=%d"),Viewer,Live);
            ++PC.PanelStep;
        }
        return;
    }
    if (PC.PanelStep==0)
    {
        const auto R=Layout.button(1);
        PC.PanelInput({Layout.left+(R.x+R.w*.5)*S,Layout.bottom+(R.y+R.h*.5)*S},true,false);
        ++PC.PanelStep;
        return;
    }
    // Wall time between local HUD draws includes stalls and the capture cost.
    // Start at the first order, after initial loading, and stop before sorting.
    const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("RTSPatrolTiming"));
    if (Measure && PC.PatrolSampleTime>0)
    {
        const double Now=FPlatformTime::Seconds();
        if (PC.PatrolIntervals.Num()<4096)
            PC.PatrolIntervals.Add((Now-PC.PatrolSampleTime)*1000.);
        PC.PatrolSampleTime=Now;
    }
    for (const auto& Line:PC.MissionView.Rows)
    {
        if (!Line.bMarker || Line.Phase!=1 || Line.Id==PC.LastSmokeMarker) continue;
        const FVector2D Pixel(std::round(Map.x(Line.Position.X)),std::round(Map.y(Line.Position.Y)));
        if (!PC.PanelInput(Pixel,true,false) || std::abs(Focus.x-Line.Position.X)*Map.scale>.501 ||
            std::abs(Focus.y-Line.Position.Y)*Map.scale>.501 || !PC.PanelInput(Pixel,false,true)) return;
        if (Measure && Line.Id==TEXT("Ridge"))
        {
            PC.PatrolIntervals.Reset(1024);
            PC.PatrolSampleTime=FPlatformTime::Seconds();
        }
        if (Measure && Line.Id==TEXT("Extraction") && !PC.PatrolIntervals.IsEmpty())
        {
            PC.PatrolSampleTime=0;
            PC.PatrolIntervals.Sort();
            const int32 N=PC.PatrolIntervals.Num();
            UE_LOG(LogTemp,Display,TEXT("RTS Patrol timing frames=%d p50_ms=%.3f p95_ms=%.3f max_ms=%.3f"),
                N,PC.PatrolIntervals[(N-1)/2],PC.PatrolIntervals[N-1-N/20],PC.PatrolIntervals.Last());
        }
        PC.LastSmokeMarker=Line.Id;
        UE_LOG(LogTemp,Display,TEXT("RTS tactical %s %dx%d checkpoint %s"),*Def.TacticalId,W,H,*Line.Id);
        return;
    }
#endif
}
