#include "RTSMatch.h"
#include "RTSEntityCatalog.h"
#include "RTSPresentationSubsystem.h"
#include "RTSSnapshot.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"

FString URTSHUDDefinition::ValidateHUD() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*HudId))) return TEXT("Invalid HUD ID");
    if (!FMath::IsFinite(Accent.GetLuminance()) || Accent.A!=1 || Accent.GetMin()<0 ||
        Accent.GetMax()>1 || Accent.GetLuminance()<.25f) return TEXT("Use a light opaque HUD accent");
    return ConstructionKey>0 ? FString() : TEXT("Construction type must be positive");
}

const URTSHUDDefinition* ARTSCommander::CommandProfile() const
{
    const auto* View=GetWorld()->GetSubsystem<URTSPresentationSubsystem>();
    return View ? View->CommandHUD.Get() : nullptr;
}

namespace RTSPanel
{
using Action=rts::hud::Action;

FString Caption(Action Value)
{
    switch (Value)
    {
    case Action::Previous: return TEXT("<  Previous");
    case Action::Next: return TEXT("Next  >");
    case Action::Target: return TEXT("Next target");
    case Action::Attack: return TEXT("Attack");
    case Action::Gather: return TEXT("Gather");
    case Action::Deliver: return TEXT("Deliver");
    case Action::Move: return TEXT("Move");
    case Action::Stop: return TEXT("Stop");
    case Action::Focus: return TEXT("Focus");
    case Action::Clear: return TEXT("Clear");
    case Action::Preview: return TEXT("Build");
    case Action::Confirm: return TEXT("Confirm site");
    case Action::Dismiss: return TEXT("Dismiss");
    case Action::CancelSite: return TEXT("Cancel site");
    case Action::Train: return TEXT("Train");
    case Action::Refund: return TEXT("Refund last");
    case Action::Rally: return TEXT("Set rally");
    case Action::ClearRally: return TEXT("Clear rally");
    default: return {};
    }
}

FString TypeName(int32 Key,const URTSmachineDefinition* Catalog)
{
    if (Catalog)
    {
        for (const auto& Type:Catalog->Types)
            if (Type && Type->Key==Key)
                if (const auto* Named=Cast<URTSCatalogEntity>(Type)) return Named->DisplayName.ToString();
    }
    else
    {
        switch (Key)
        {
        case 1: return TEXT("Vehicle");
        case 2: return TEXT("Beacon");
        case 3: return TEXT("Worker");
        case 4: return TEXT("Factory");
        case 5: return TEXT("Soldier");
        case 6: return TEXT("Metal");
        case 7: return TEXT("Energy");
        case 8: return TEXT("Depot");
        case 11: return TEXT("Outpost");
        case 12: return TEXT("Headquarters");
        }
    }
    return FString::Printf(TEXT("Type %d"),Key);
}
}

rts::hud::Panel ARTSCommander::CommandPanel() const
{
    const auto* Profile=CommandProfile();
    const auto* PS=GetPlayerState<APlayerState>();
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* Row=State ? State->View().Header() : nullptr;
    if (!Profile || !PS || !Row || Row->EndedAt || Row->DefeatedPlayers.Contains(PS->GetPlayerId()) ||
        (Row->StartedAt && !Row->Participants.Contains(PS->GetPlayerId())) ||
        bAwaitingStart || bReportOpen || bLibraryConfirm || bStrategyOpen || LobbyView.Revision ||
        ViewerSession || Cinematic.active() || Pad.page!=rts::pad::Page::Field ||
        MissionView.Status==TEXT("WAITING") || MissionView.Status==TEXT("FINISHED")) return {};
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto& Units=LocalEntities();
    const auto& Selection=Picked.ids();
    const auto Id=Selection.size()==1 ? *Selection.begin() : 0;
    const auto It=Units.find(Id);
    const rts::Definition* Type=nullptr;
    rts::Definition Custom{};
    if (It!=Units.end() && CanSelect(It->second))
    {
        const int Key=It->second.key;
        if (Match) Type=Match->Simulation.effectiveDefinition(PS->GetPlayerId(),Key);
        else if (RemoteRules)
        {
            for (const auto& Item:RemoteRules->Types)
                if (Item && Item->Key==Key) { Custom=Item->ToDefinition(); Type=&Custom; break; }
        }
        else
        {
            static const auto Native=rts::prototypeTypes();
            for (const auto& Item:Native) if (Item.key==Key) Type=&Item;
        }
    }
    const bool Preview=Id && Id==PreviewWorker && PreviewKey==Profile->ConstructionKey && PreviewWidth>0;
    auto Panel=rts::hud::describe(Units,Selection,Type,PanelWorker==Id ? PanelTarget : 0,true,
        Preview && bPreviewValid,Preview || PanelTool==rts::hud::Action::Preview,
        [this](const auto& Unit){return CanSelect(Unit);},
        [Match](int A,int B){return !Match || Match->Simulation.diplomacy().between(A,B)==rts::Relation::Hostile;});
    if (Panel.buttons[5].action==rts::hud::Action::Preview)
    {
        const int Key=Profile->ConstructionKey;
        if (Match)
        {
            const auto* Build=Match->Simulation.definition(Key);
            if (!Build || Build->buildWork<=0) Panel.buttons[5]={};
        }
        else if (RemoteRules && !RemoteRules->Types.ContainsByPredicate([Key](const auto& Item){
            return Item && Item->Key==Key && Item->ToDefinition().buildWork>0;})) Panel.buttons[5]={};
    }
    return Panel;
}

bool ARTSCommander::PanelInput(const FVector2D& Cursor,bool Left,bool Right)
{
    using A=rts::hud::Action;
    const auto* Profile=CommandProfile();
    if (!Profile) return false;
    int32 W,H;
    GetViewportSize(W,H);
    const rts::hud::Layout Layout(W,H,CompactHUD(Profile->bCompact));
    const int Slot=Layout.hit(Cursor.X,Cursor.Y);
    if (ToolSelection!=Picked.ids()) PanelTool=A::None;
    if (TacticalInput(Cursor,Left,Right)) return true;
    const int Rows=FMath::Clamp(MissionView.Rows.Num()-MissionPage*5,0,5);
    if (MissionPage>=0 && Rows>0 && Cursor.X>=Layout.left && Cursor.X<Layout.left+264*Layout.scale &&
        Cursor.Y>=Layout.top+61*Layout.scale && Cursor.Y<Layout.top+(93+Rows*40)*Layout.scale)
    {
        bPicking=false;
        return true;
    }
    if (Right && (PanelTool!=A::None || PreviewWidth>0))
    {
        PanelTool=A::None;
        PreviewRequest=0;
        PreviewWidth=0;
        bPicking=false;
        NotifyPlayer(TEXT("Cancelled"));
        return true;
    }
    if (Slot<0)
    {
        if (Cursor.Y>=Layout.top && Cursor.Y<Layout.top+52*Layout.scale &&
            Cursor.X>=Layout.left && Cursor.X<Layout.left+1088*Layout.scale)
        {
            bPicking=false;
            return true;
        }
        if (!Left || PanelTool==A::None) return false;
        const A Tool=PanelTool;
        PanelTool=A::None;
        bPicking=false;
        const auto Current=CommandPanel();
        for (const auto& Button:Current.buttons)
            if (Button.action==Tool)
            {
                if (Tool==A::Preview) PreviewAtCursor(Cursor,Profile->ConstructionKey);
                else PanelPoint(Cursor,Tool);
                return true;
            }
        NotifyPlayer(TEXT("Selection changed"));
        return true;
    }
    bPicking=false;
    if (!Left || Slot==rts::hud::Layout::count) return true;
    const auto Current=CommandPanel();
    if (!Current.allows(Slot,PaintedPanel)) return true;
    const auto Button=Current.buttons[Slot];
    PanelTool=A::None;
    Feedback.Reset();
    UE_LOG(LogTemp,Display,TEXT("RTS HUD action=%s unit=%llu target=%llu"),
        *RTSPanel::Caption(Button.action),static_cast<unsigned long long>(Button.subject),
        static_cast<unsigned long long>(Button.object));
    switch (Button.action)
    {
    case A::Previous: case A::Next:
        RTSClearSelection();
        Picked.apply({Button.object},rts::SelectionOp::Replace);
        PanelTarget=PanelWorker=0;
        break;
    case A::Target: PanelWorker=Button.subject; PanelTarget=Button.object; break;
    case A::Attack: IssueOrder(rts::Action::Attack,FVector::ZeroVector,false,Button.object); break;
    case A::Gather: IssueOrder(rts::Action::Gather,FVector::ZeroVector,false,Button.object); break;
    case A::Deliver: IssueOrder(rts::Action::Deliver,FVector::ZeroVector,false,Button.object); break;
    case A::Move: case A::Rally: case A::Preview:
        PreviewRequest=0;
        PreviewWidth=0;
        PanelTool=Button.action;
        ToolSelection=Picked.ids();
        break;
    case A::Dismiss: PreviewRequest=0; PreviewWidth=0; break;
    case A::Confirm: ConfirmPlacement(); break;
    case A::CancelSite:
        Picked.apply({Button.object},rts::SelectionOp::Replace);
        RTSCancelBuild();
        break;
    case A::Train: RTSProduce(); break;
    case A::Refund: RequestProduction(rts::Action::CancelProduction,Button.object); break;
    case A::ClearRally: RTSClearRally(); break;
    case A::Focus: RTSFocusSelection(); break;
    case A::Stop: RTSStop(); break;
    case A::Clear: RTSClearSelection(); break;
    default: break;
    }
    return true;
}

void ARTSDebugHUD::DrawCommandPanel(ARTSCommander& PC,const URTSHUDDefinition& Profile)
{
    using A=rts::hud::Action;
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* Row=State ? State->View().Header() : nullptr;
    const auto* PS=PC.GetPlayerState<APlayerState>();
    if (!Row || !PS) return;
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* Catalog=Match ? Match->Rules.Get() : PC.RemoteRules.Get();
    const auto& Units=PC.LocalEntities();
    PC.PaintedPanel=PC.CommandPanel();
    const auto& Commands=PC.PaintedPanel;
    const rts::hud::Layout Layout(Canvas->ClipX,Canvas->ClipY,PC.CompactHUD(Profile.bCompact));
    const float S=Layout.scale,L=Layout.left,T=Layout.top,B=Layout.bottom;
    FLinearColor Ink(.007f,.015f,.034f,.97f),Tile(.039f,.078f,.13f),
        White(.94f,.97f,1),Soft(.56f,.71f,.84f),Alert(1,.41f,.24f),Accent=Profile.Accent;
    if (PC.HighContrast())
    {
        Ink=FLinearColor::Black;
        Tile=FLinearColor(.025f,.025f,.025f);
        Soft=White=FLinearColor::White;
        Accent=FLinearColor(0,1,1);
        Alert=FLinearColor::Yellow;
    }
    auto Box=[&](float X,float Y,float Width,float Height,FLinearColor Color)
    {
        DrawRect(Color,L+X*S,Y,Width*S,Height*S);
    };
    auto Text=[&](const FString& Value,float X,float Y,float Width,float Size,FLinearColor Color,bool Center=false)
    {
        if (Value.IsEmpty()) return;
        float TW=0,TH=0;
        auto* Font=GEngine->GetMediumFont();
        GetTextSize(Value,TW,TH,Font);
        const float Scale=S*FMath::Min(Size,Width/FMath::Max(1.f,TW));
        DrawText(Value,Color,L+X*S+(Center?(Width*S-TW*Scale)*.5f:0.f),Y-TH*Scale*.5f,Font,Scale);
    };
    auto Name=[&](rts::Id Id)
    {
        const auto It=Units.find(Id);
        if (It==Units.end()) return FString();
        return FString::Printf(TEXT("%s   #%llu"),*RTSPanel::TypeName(It->second.key,Catalog),
            static_cast<unsigned long long>(Id));
    };
    if (PC.Preferences.data[rts::prefs::Grid]) DrawCameraGrid(PC);
    DrawSelection(PC);
    if (PC.PreviewWidth>0 && PC.Picked.ids().count(PC.PreviewWorker))
    {
        const double R=PC.PreviewWidth;
        const FVector Corners[]={{-R,-R,0},{R,-R,0},{R,R,0},{-R,R,0}};
        for (int I=0;I<4;++I)
        {
            FVector2D Start,End;
            if (PC.ProjectWorldLocationToScreen(PC.PreviewPoint+Corners[I],Start,true) &&
                PC.ProjectWorldLocationToScreen(PC.PreviewPoint+Corners[(I+1)%4],End,true))
                DrawLine(Start.X,Start.Y,End.X,End.Y,PC.bPreviewValid?Accent:Alert,3*S);
        }
    }
    TArray<FVector2D,TInlineAllocator<8>> Badges;
    int Drawn=0;
    for (const auto& [Id,Unit]:Units)
    {
        const bool Selected=PC.Picked.ids().count(Id)!=0,Target=Commands.target==Id;
        if (!Selected && !Target && (!Profile.bWorldHealth || Drawn>=64)) continue;
        const auto& P=Unit.transform.position;
        FVector2D Pos;
        if (!PC.ProjectWorldLocationToScreen(FVector(P.x,P.y,P.z+160),Pos,true) ||
            Pos.X<28*S || Pos.X>Canvas->ClipX-28*S || Pos.Y<T+80*S || Pos.Y>B-8*S) continue;
        ++Drawn;
        const auto Tint=Unit.owner==PS->GetPlayerId()?Accent:Unit.harvest.depositKey?White:Alert;
        DrawRect(Ink,Pos.X-24*S,Pos.Y,48*S,6*S);
        DrawRect(Tint,Pos.X-23*S,Pos.Y+S,46*S*FMath::Clamp(float(Unit.health)/FMath::Max(1,Unit.maxHealth),0.f,1.f),4*S);
        if (Selected || Target)
        {
            Badges.Add(Pos);
            DrawRect(Ink,Pos.X-24*S,Pos.Y-19*S,48*S,19*S);
            Text(FString::Printf(TEXT("#%llu"),static_cast<unsigned long long>(Id)),(Pos.X-L)/S-24,Pos.Y-10*S,48,1,Tint,true);
        }
    }
    const auto& Mission=PC.MissionView;
    for (const auto& Line:Mission.Rows)
    {
        FVector2D Pixel;
        if (!Line.bMarker || Line.Phase!=1 || !PC.ProjectWorldLocationToScreen(Line.Position,Pixel,true)) continue;
        const float X=(Pixel.X-L)/S,Y=Pixel.Y;
        if (Y<T+110*S || Y>B-8*S || X<60 || X>1028) continue;
        // Separate objective labels from target IDs when both point to the same object.
        float LabelY=Y-49*S;
        for (const auto& Badge:Badges)
            if (FMath::Abs(Badge.X-Pixel.X)<83*S && LabelY<Badge.Y+8*S && LabelY+23*S>Badge.Y-21*S)
                LabelY=Badge.Y-46*S;
        Box(X-57,LabelY,114,23,Ink);
        Text(Line.Id,X-53,LabelY+11*S,106,1.1f,Accent,true);
        DrawLine(Pixel.X-10*S,Y-18*S,Pixel.X,Y-4*S,Accent,3*S);
        DrawLine(Pixel.X+10*S,Y-18*S,Pixel.X,Y-4*S,Accent,3*S);
    }
    Box(0,T,1088,52,Ink);
    Box(0,T,4,52,Accent);
    Text(FName::NameToDisplayString(Mission.MissionId.IsEmpty()?Profile.HudId:Mission.MissionId,false),17,T+26*S,268,1.38f,White);
    Text(Mission.Status.IsEmpty()?Row->ModeName:Mission.Status,296,T+26*S,126,1.07f,Accent);
    Text(PC.Funds,625,T+26*S,446,1.08f,Soft);
    if (PC.MissionPage>=0 && !Mission.Rows.IsEmpty())
    {
        constexpr int PageSize=5;
        const int Start=PC.MissionPage*PageSize;
        const int Count=FMath::Clamp(Mission.Rows.Num()-Start,0,PageSize);
        Box(0,T+61*S,264,32+Count*40,Ink);
        Text(TEXT("OBJECTIVES     [ O ]"),14,T+77*S,230,1,Accent);
        for (int I=0;I<Count;++I)
        {
            const auto& Line=Mission.Rows[Start+I];
            const float Y=T+(94+I*40)*S;
            const auto Tint=Line.Phase==2?Accent:Line.Phase==3?Alert:Soft;
            Box(12,Y,2,32,Tint);
            Text(Line.Label,22,Y+7*S,228,1.04f,White);
            Text(Line.Detail,22,Y+24*S,228,.96f,Tint);
        }
    }
    if (!PC.Pad.active && !Commands.locked) DrawTacticalMap(PC,Profile);
    if (Row->EndedAt)
    {
#if WITH_DEV_AUTOMATION_TESTS
        if (!SawFinal && FParse::Param(FCommandLine::Get(),TEXT("RTSHUDSmoke")))
        {
            SawFinal=true;
            UE_LOG(LogTemp,Display,TEXT("RTS HUD finished locked=%d %s"),Commands.locked,*State->View().OutcomeText(PS->GetPlayerId()));
        }
#endif
        Box(0,B,1088,88,Ink);
        Box(0,B,1088,3,Accent);
        Text(State->View().OutcomeText(PS->GetPlayerId()),20,B+44*S,1048,1.6f,White,true);
        return;
    }
    if (PC.Pad.active) { PC.PaintedPanel={}; return; }
    const auto Id=Commands.selection.size()==1?*Commands.selection.begin():0;
    const auto Selected=Units.find(Id);
    const auto Target=Units.find(Commands.target);
    Box(0,B,1088,131,Ink);
    Box(0,B,1088,2,Accent);
    Box(268,B+12*S,1,106,Tile);
    Box(586,B+12*S,1,106,Tile);
    Text(TEXT("SELECTION"),14,B+17*S,240,.97f,Accent);
    Text(TEXT("TARGET"),282,B+17*S,275,.97f,Accent);
    Text(TEXT("ORDERS"),600,B+17*S,100,.97f,Accent);
    if (Match && Selected!=Units.end())
    {
        const int32 Key=Commands.buttons[4].action==A::Train ? Selected->second.production.product :
            (Commands.buttons[5].action==A::Preview || Commands.buttons[5].action==A::Confirm) ? Profile.ConstructionKey : 0;
        if (Key)
            if (const auto* Price=Match->Simulation.economy().price(Key))
            {
                FString Cost=RTSPanel::TypeName(Key,Catalog);
                for (const auto& Pair:*Price)
                    Cost+=FString::Printf(TEXT("    %d %s"),Pair.second,*Match->ResourceNames.FindRef(Pair.first));
                Text(Cost,706,B+17*S,363,.96f,Soft);
            }
    }
    FString Title=Commands.selection.empty()?TEXT("Select a unit"):FString::Printf(TEXT("%d selected"),int32(Commands.selection.size()));
    FString Detail=Commands.selection.empty()?TEXT("Click a unit or use Next"):TEXT("Right-click to order");
    FString TargetName=TEXT("No target"),TargetInfo;
    if (Selected!=Units.end())
    {
        const auto& Unit=Selected->second;
        Title=Name(Id);
        Detail=FString::Printf(TEXT("Health  %d / %d"),Unit.health,Unit.maxHealth);
        if (Unit.harvest.cargo) Detail+=FString::Printf(TEXT("     Cargo  %d"),Unit.harvest.cargo);
        if (Unit.attackTarget && Units.count(Unit.attackTarget))
            Detail+=FString::Printf(TEXT("     Firing at #%llu"),static_cast<unsigned long long>(Unit.attackTarget));
        const auto& Q=Unit.production;
        if (Q.product)
        {
            TargetName=FString::Printf(TEXT("Queue  %d / %d"),int32(Q.orders.size()),int32(rts::Production::capacity));
            TargetInfo=Q.blocked?TEXT("Exit blocked"):FString::Printf(TEXT("%s    %d / %d"),
                *RTSPanel::TypeName(Q.product,Catalog),Q.done,Q.required);
        }
        if (Unit.site.builder)
        {
            TargetName=TEXT("Under construction");
            TargetInfo=FString::Printf(TEXT("Work  %d / %d"),Unit.site.done,Unit.site.required);
        }
    }
    if (Target!=Units.end())
    {
        const auto& Unit=Target->second;
        TargetName=Name(Commands.target);
        TargetInfo=Unit.harvest.depositKey?FString::Printf(TEXT("Remaining  %d"),Unit.harvest.remaining):
            FString::Printf(TEXT("Health  %d / %d"),Unit.health,Unit.maxHealth);
    }
    Text(Title,14,B+39*S,240,1.35f,White);
    Text(Detail,14,B+61*S,240,1,Soft);
    Text(TargetName,282,B+39*S,285,1.35f,White);
    Text(TargetInfo,282,B+61*S,285,1,Soft);
    float MX=0,MY=0;
    const int Hover=PC.GetMousePosition(MX,MY)?Layout.hit(MX,MY):-1;
    for (int I=0;I<Layout.count;++I)
    {
        const auto Action=Commands.buttons[I].action;
        if (Action==A::None) continue;
        const auto R=Layout.button(I);
        const bool Hot=Hover==I || I==3 || Action==A::Confirm || Action==A::Train;
        Box(R.x,B+R.y*S,R.w,R.h,Hot?Accent:Tile);
        FString Label=RTSPanel::Caption(Action);
        if (Action==A::Preview) Label+=TEXT(" ")+RTSPanel::TypeName(Profile.ConstructionKey,Catalog);
        Text(Label,R.x+5,B+(R.y+R.h*.5)*S,R.w-10,1.13f,Hot?Ink:White,true);
    }
    FString Note;
    if (PC.PanelTool!=A::None && PC.ToolSelection==Commands.selection)
        Note=RTSPanel::Caption(PC.PanelTool)+TEXT("    /    Click ground     â€¢     Right-click to cancel");
    else if (GetWorld()->GetTimeSeconds()<PC.FeedbackUntil) Note=PC.Feedback;
    else if (GetWorld()->GetTimeSeconds()<PC.MissionNoticeUntil) Note=PC.MissionNotice;
    if (!Note.IsEmpty())
    {
        Box(264,B-39*S,560,32,Ink);
        Text(Note,274,B-23*S,540,1.12f,Accent,true);
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSHUDSmoke"))) PC.PanelSmoke();
#endif
}

#if WITH_DEV_AUTOMATION_TESTS
void ARTSCommander::PanelSmoke()
{
    using A=rts::hud::Action;
    if (PaintedPanel.locked || GetWorld()->GetTimeSeconds()<.5f) return;
    int32 W,H;
    GetViewportSize(W,H);
    const rts::hud::Layout Layout(W,H,CompactHUD(CommandProfile()->bCompact));
    auto Click=[&](A Action)
    {
        for (int I=0;I<Layout.count;++I)
            if (PaintedPanel.buttons[I].action==Action)
            {
                const auto R=Layout.button(I);
                PanelInput({Layout.left+(R.x+R.w*.5)*Layout.scale,Layout.bottom+(R.y+R.h*.5)*Layout.scale},true,false);
                ++PanelStep;
                break;
            }
    };
    if (PanelStep==0)
    {
        UE_LOG(LogTemp,Display,TEXT("RTS HUD ready id=%s size=%dx%d"),*CommandProfile()->HudId,W,H);
        Click(A::Next);
        return;
    }
    if (MissionView.MissionId==TEXT("HoldTheLine"))
    {
        if (PanelStep==1 && PaintedPanel.target==4) Click(A::Attack);
        else if (PanelStep==2) Click(A::Next);
        else if (PanelStep==3) Click(A::Target);
        else if (PanelStep==4 && PaintedPanel.target==5) Click(A::Attack);
    }
    if (MissionView.MissionId==TEXT("OperationNorthernPass"))
    {
        for (const auto& Line:MissionView.Rows)
        {
            if (!Line.bMarker || Line.Phase!=1 || Line.Id==LastSmokeMarker) continue;
            if (PanelTool!=A::Move) { Click(A::Move); return; }
            FVector2D Pixel;
            if (ProjectWorldLocationToScreen(Line.Position,Pixel,true))
            {
                PanelInput(Pixel,true,false);
                LastSmokeMarker=Line.Id;
                UE_LOG(LogTemp,Display,TEXT("RTS HUD checkpoint %s"),*Line.Id);
            }
            return;
        }
    }
    if (MissionView.MissionId==TEXT("IndustrialExpansion"))
    {
        if (PanelStep==1) Click(A::Gather);
        else if (PanelStep==2 && GetWorld()->GetTimeSeconds()>10.) Click(A::Preview);
        else if (PanelStep==3)
        {
            FVector2D Pixel;
            if (ProjectWorldLocationToScreen(FVector(450,-600,0),Pixel,true))
            {
                PanelInput(Pixel,true,false);
                ++PanelStep;
            }
        }
        else if (PanelStep==4 && bPreviewValid) Click(A::Confirm);
        else if (PanelStep==5 && PadUnit(4) && PadUnit(4)->production.product) Click(A::Previous);
        else if (PanelStep==6) Click(A::Train);
    }
}
#endif
