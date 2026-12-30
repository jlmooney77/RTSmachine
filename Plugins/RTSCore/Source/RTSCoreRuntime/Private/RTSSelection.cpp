#include "RTSSelection.h"
#include "RTSMatch.h"
#include "RTSVisuals.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "TimerManager.h"
#include <limits>

namespace
{
rts::Vector3 SelectionVector(const FVector& V) { return {V.X,V.Y,V.Z}; }
FVector EntityPoint(const rts::Entity& E)
{
    const auto& P=E.transform.position;
    return FVector(P.x,P.y,P.z);
}
}

bool ARTSVisuals::HitParts(rts::Id Id,const FVector& Origin,const FVector& Direction,double& Closest) const
{
    const auto* Parts=Entries.Find(Id);
    if (!Parts) return false;
    // Keep the pick volume on the simulation pose even during recoil.
    const auto& Frame=Poses.FindChecked(Id);
    double Scale;
    Resolve(Frame.Key,Scale);
    auto Root=Frame.Transform;
    Root.SetScale3D(Root.GetScale3D()*Scale);
    bool Hit=false;
    for (const auto& Part:*Parts)
    {
        const UStaticMesh* Mesh=Part.Batch->GetStaticMesh();
        if (!Mesh || !Part.Batch->IsValidId(Part.Handle)) continue;
        const FTransform Pose=Part.Local*Root;
        const FBox Box=Mesh->GetBoundingBox();
        if (rts::rayBox(SelectionVector(Pose.InverseTransformPosition(Origin)),
                        SelectionVector(Pose.InverseTransformVector(Direction)),
                        {SelectionVector(Box.Min),SelectionVector(Box.Max)},Closest))
            Hit=true;
    }
    return Hit;
}

bool ARTSCommander::CanSelect(const rts::Entity& E) const
{
    const auto* PS=GetPlayerState<APlayerState>();
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!PS || PS->GetPlayerId()!=E.owner) return false;
    if (Match) return !Match->Unselectable.Contains(E.key);
    if (RemoteRules)
        for (const auto& Type:RemoteRules->Types)
            if (Type && Type->Key==E.key) return Type->bSelectable;
    return !RemoteRules;
}

void ARTSCommander::CommitPick(const FVector2D& Start,const FVector2D& End,bool Shift,bool SameType)
{
    const auto* Meshes=LocalMeshes();
    if (!Meshes) return;
    const auto& State=LocalEntities();
    const rts::SelectionRect Rect{Start.X,Start.Y,End.X,End.Y};
    rts::SelectionIds Hits;
    int32 Width=0,Height=0;
    GetViewportSize(Width,Height);
    auto Visible=[&](const rts::Entity& E,FVector2D& Pixel)
    {
        return ProjectWorldLocationToScreen(EntityPoint(E),Pixel,true) &&
            Pixel.X>=0 && Pixel.X<Width && Pixel.Y>=0 && Pixel.Y<Height;
    };
    if (Rect.drag())
    {
        for (const auto& Pair:State)
        {
            FVector2D Pixel;
            if (CanSelect(Pair.second) && Visible(Pair.second,Pixel) && Rect.contains(Pixel.X,Pixel.Y))
                Hits.insert(Pair.first);
        }
    }
    else
    {
        FVector Origin,Direction;
        if (!DeprojectScreenPositionToWorld(End.X,End.Y,Origin,Direction)) return;
        double Distance=std::numeric_limits<double>::max();
        rts::Id Best=0;
        for (const auto& Pair:State)
            if (CanSelect(Pair.second) && Meshes->HitParts(Pair.first,Origin,Direction,Distance))
                Best=Pair.first;
        if (Best)
        {
            Hits.insert(Best);
            if (SameType)
            {
                const int32 Key=State.at(Best).key;
                for (const auto& Pair:State)
                {
                    FVector2D Pixel;
                    if (Pair.second.key==Key && CanSelect(Pair.second) && Visible(Pair.second,Pixel))
                        Hits.insert(Pair.first);
                }
            }
        }
    }
    Picked.apply(Hits,!Shift ? rts::SelectionOp::Replace :
        (Rect.drag() || SameType ? rts::SelectionOp::Add : rts::SelectionOp::Toggle));
}

void ARTSCommander::SelectionInput(bool Inside,const FVector2D& Cursor)
{
    if (!IsLocalController()) return;
    if (bReference && !CommandProfile() && Inside && ReferenceInput(Cursor)) return;
    const bool Shift=IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
    const bool Ctrl=IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl);
    if (Inside && !Ctrl && WasInputKeyJustPressed(EKeys::P)) RTSProduce();
    if (Inside && !Ctrl && WasInputKeyJustPressed(EKeys::V))
    {
        PreviewAtCursor(Cursor,Shift ? 4 : 11);
        return;
    }
    if (!Ctrl && WasInputKeyJustPressed(EKeys::B))
    {
        ConfirmPlacement();
        return;
    }
    if (WasInputKeyJustPressed(EKeys::X)) RTSStop();
    if (WasInputKeyJustPressed(EKeys::C))
    {
        RTSClearSelection();
        return;
    }
    if (WasInputKeyJustPressed(EKeys::F)) RTSFocusSelection();
    static const FKey Keys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
        EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    for (int32 Slot=0;Slot<10;++Slot)
    {
        if (!WasInputKeyJustPressed(Keys[Slot])) continue;
        if (Ctrl) RTSSaveGroup(Slot);
        else Picked.recall(Slot,Shift);
    }
    if (!Inside || IsInputKeyDown(EKeys::MiddleMouseButton))
    {
        bPicking=false;
        return;
    }
    if (WasInputKeyJustPressed(EKeys::RightMouseButton))
    {
        bPicking=false;
        OrderAtCursor(Cursor,Shift);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        PickStart=Cursor;
        bPicking=true;
    }
    if (!bPicking) return;
    PickEnd=Cursor;
    if (WasInputKeyJustReleased(EKeys::LeftMouseButton))
    {
        bPicking=false;
        CommitPick(PickStart,PickEnd,Shift,Ctrl);
    }
    else if (!IsInputKeyDown(EKeys::LeftMouseButton)) bPicking=false;
}

void ARTSCommander::RTSClearSelection()
{
    bPlacingFactory=false;
    PanelTool=rts::hud::Action::None;
    PreviewRequest=0;
    PreviewWidth=0;
    bPicking=false;
    Picked.apply({},rts::SelectionOp::Replace);
}

void ARTSCommander::RTSSelect(int32 EntityNumber)
{
    const auto& State=LocalEntities();
    const auto It=State.find(static_cast<rts::Id>(EntityNumber));
    if (EntityNumber<=0 || It==State.end() || !CanSelect(It->second))
    {
        ClientMessage(TEXT("No selectable owned entity with that ID."));
        return;
    }
    Picked.apply({It->first},rts::SelectionOp::Replace);
    RTSSelection();
}

void ARTSCommander::RTSAddSelection(int32 EntityNumber)
{
    const auto& State=LocalEntities();
    const auto It=State.find(static_cast<rts::Id>(EntityNumber));
    if (EntityNumber<=0 || It==State.end() || !CanSelect(It->second))
        return SpatialMessage(TEXT("No selectable owned entity with that ID."));
    Picked.apply({It->first},rts::SelectionOp::Add);
    RTSSelection();
}

void ARTSCommander::RTSSelection()
{
    FString Line=FString::Printf(TEXT("Selected %d"),static_cast<int32>(Picked.ids().size()));
    for (auto Id:Picked.ids()) Line+=FString::Printf(TEXT(" #%llu"),static_cast<unsigned long long>(Id));
    SpatialMessage(Line);
}

void ARTSCommander::RTSSaveGroup(int32 Slot)
{
    if (!Picked.save(static_cast<unsigned>(Slot))) ClientMessage(TEXT("Choose group 0 through 9."));
    else ClientMessage(FString::Printf(TEXT("Group %d saved (%d)"),Slot,static_cast<int32>(Picked.ids().size())));
}

void ARTSCommander::RTSRecallGroup(int32 Slot)
{
    if (!Picked.recall(static_cast<unsigned>(Slot))) ClientMessage(TEXT("Choose group 0 through 9."));
    else RTSSelection();
}

void ARTSCommander::RTSFocusSelection()
{
    const auto& State=LocalEntities();
    FVector Center=FVector::ZeroVector;
    int32 Count=0;
    for (auto Id:Picked.ids())
    {
        const auto It=State.find(Id);
        if (It!=State.end() && CanSelect(It->second))
            Center+=(EntityPoint(It->second)-Center)/static_cast<double>(++Count);
    }
    if (Count) Rig.goTo(SelectionVector(Center));
}

void ARTSDebugHUD::DrawSelection(const ARTSCommander& PC)
{
    const FLinearColor Gold(1.f,.78f,.12f);
    const auto& State=PC.LocalEntities();
    FVector Eye;
    FRotator ViewRotation;
    PC.GetPlayerViewPoint(Eye,ViewRotation);
    const FVector Forward=ViewRotation.Vector();
    for (auto Id:PC.Picked.ids())
    {
        const auto It=State.find(Id);
        if (It==State.end()) continue;
        const FVector Center=EntityPoint(It->second);
        if (((Center-Eye)|Forward)<=0) continue;
        const double Radius=PC.LocalMeshes() ? PC.LocalMeshes()->LabelRadius(It->second.key) : 168.;
        constexpr int32 Steps=48;
        FVector Points[Steps];
        bool Front[Steps];
        for (int32 I=0;I<Steps;++I)
        {
            const double Angle=I*2.*UE_DOUBLE_PI/Steps;
            const FVector Point=Center+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0);
            Front[I]=((Point-Eye)|Forward)>1.;
            Points[I]=Front[I] ? Project(Point) : FVector::ZeroVector;
        }
        // Complete the outline before drawing the gold stroke so joins stay continuous.
        for (int32 Pass=0;Pass<2;++Pass)
        {
            for (int32 I=0;I<Steps;++I)
            {
                const int32 J=(I+1)%Steps;
                if (!Front[I] || !Front[J]) continue;
                DrawLine(Points[I].X,Points[I].Y,Points[J].X,Points[J].Y,
                    Pass==0 ? FLinearColor::Black : Gold,Pass==0 ? 4.f : 2.f);
            }
        }
    }
    if (!PC.CommandProfile() && !PC.bReference && !PC.Pad.active && !PC.Picked.ids().empty())
    {
        const float X=FMath::Max(0.f,Canvas->ClipX-315.f);
        DrawRect(FLinearColor(.012f,.023f,.044f,.95f),X,16,300,38);
        DrawRect(Gold,X,16,4,38);
        DrawText(FString::Printf(TEXT("%d SELECTED    F Focus   C Clear   X Stop"),
            static_cast<int32>(PC.Picked.ids().size())),Gold,X+12,26,nullptr,1.f);
    }
    if (!PC.bPicking || FVector2D::Distance(PC.PickStart,PC.PickEnd)<5.) return;
    const float X=FMath::Min(PC.PickStart.X,PC.PickEnd.X);
    const float Y=FMath::Min(PC.PickStart.Y,PC.PickEnd.Y);
    const float W=FMath::Abs(PC.PickStart.X-PC.PickEnd.X);
    const float H=FMath::Abs(PC.PickStart.Y-PC.PickEnd.Y);
    DrawRect(FLinearColor(.15f,.8f,.68f,.12f),X,Y,W,H);
    const FLinearColor Mint(.15f,1.f,.8f);
    DrawRect(Mint,X,Y,W,1);
    DrawRect(Mint,X,Y+H,W,1);
    DrawRect(Mint,X,Y,1,H);
    DrawRect(Mint,X+W,Y,1,H);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSSelectionTest,"RTS.Foundation.Selection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSSelectionTest::RunTest(const FString& Parameters)
{
    rts::Selection S;
    S.apply({1,2},rts::SelectionOp::Replace);
    S.save(3);
    S.apply({2,3},rts::SelectionOp::Toggle);
    TestTrue(TEXT("Toggle"),S.ids()==rts::SelectionIds{1,3});
    S.forget(2);
    S.recall(3);
    TestTrue(TEXT("Group pruned"),S.ids()==rts::SelectionIds{1});
    const rts::SelectionRect Box{40,80,20,30};
    TestTrue(TEXT("Inclusive reverse drag"),Box.drag() && Box.contains(20,30) && !Box.contains(19,30));
    double T=1000;
    const rts::Bounds Bounds{{-5,-5,-5},{5,5,5}};
    TestTrue(TEXT("Nearest hit"),rts::rayBox({0,0,25},{0,0,-1},Bounds,T) &&
        rts::rayBox({0,0,10},{0,0,-1},Bounds,T) && T==5);
    return !HasAnyErrors();
}
#endif

void ARTSCommander::ScheduleSelectionCheck()
{
#if WITH_DEV_AUTOMATION_TESTS
    if (!FParse::Param(FCommandLine::Get(),TEXT("RTSSelectionSmoke"))) return;
    FTimerHandle Check;
    GetWorld()->GetTimerManager().SetTimer(Check,FTimerDelegate::CreateWeakLambda(this,[this]()
    {
        // Fixture: a starter, a second vehicle and a beacon, all visible.
        const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
        if (!Match || Match->Simulation.state().size()!=3)
        {
            UE_LOG(LogTemp,Error,TEXT("Selection fixture missing"));
            return;
        }
        int32 Width=0,Height=0;
        GetViewportSize(Width,Height);
        const FVector2D Center(Width*.5,Height*.5);
        CommitPick(Center,Center,false,false);
        bool Ok=Picked.ids()==rts::SelectionIds{1};
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSDisplaySmoke")))
        {
            const auto& Focus=Rig.focus;
            FVector2D Aim;
            Ok=Ok && ProjectWorldLocationToScreen(FVector(Focus.x,Focus.y,Focus.z),Aim,true)
                && FVector2D::Distance(Aim,Center)<1.;
            for (const FVector2D& Pixel : {FVector2D(2,Center.Y),FVector2D(Width-2,Center.Y),
                FVector2D(Center.X,2),FVector2D(Center.X,Height-2)})
            {
                FVector Origin,Direction;
                FVector2D Back;
                Ok=Ok && DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Origin,Direction)
                    && Direction.Z < -0.001 && Origin.Z>Focus.z
                    && ProjectWorldLocationToScreen(Origin+Direction*((Focus.z-Origin.Z)/Direction.Z),Back,true)
                    && FVector2D::Distance(Back,Pixel)<1.;
            }
            UE_LOG(LogTemp,Display,TEXT("RTS actual viewport %dx%d"),Width,Height);
        }
        CommitPick(Center,Center,true,false);
        Ok=Ok && Picked.ids().empty();
        CommitPick({Width-1.,Height-1.},{1,1},false,false);
        Ok=Ok && Picked.ids()==rts::SelectionIds{1,2,3};
        CommitPick(Center,Center,false,true);
        Ok=Ok && Picked.ids()==rts::SelectionIds{1,2};
        if (Ok) { UE_LOG(LogTemp,Display,TEXT("RTS selection viewport checks passed")); }
        else { UE_LOG(LogTemp,Error,TEXT("RTS selection viewport checks failed")); }
        RTSSelection();
    }),1.f,false);
#endif
}
