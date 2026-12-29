#include "RTSReference.h"
#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"

void ARTSMatch::SetupCommandPanel(APlayerController* Controller,FVector Home)
{
    const auto& Bank=Simulation.economy();
    auto Price=[&](int32 Key)
    {
        const auto& Cost=*Bank.price(Key);
        return FString::Printf(TEXT("%d M   %d E"),Cost.at(1),Cost.at(2));
    };
    if (auto* PC=Cast<ARTSCommander>(Controller)) PC->ClientReference(Home,Price(4),Price(5));
}

void ARTSMatch::JoinReference(APlayerController* Controller,int32 Player)
{
    const bool Spectator=NativeJoinIndex>=2;
    const int32 Index=bProfilesRequired ? Player-1 : NativeJoinIndex;
    const int32 Side=Spectator ? 0 : Index==0 ? -1 : 1;
    auto* PC=Cast<ARTSCommander>(Controller);
    SetupCommandPanel(Controller,FVector(20,Side*rts::baseY,0));
    if (Spectator) return;
    if (!OpenReferenceSeat(Index,Player,PC)) return;
    RuntimePlayers.assign(Player,Side<0 ? "West" : "East");
    if (PC) PC->ClientFunds(BalanceFor(Player),TEXT("Base online"));
    ++NativeJoinIndex;
    if (NativeJoinIndex==1)
    {
        FirstOwner=Player;
        if (!bPractice && !EastAI.enabled()) return;
        Player=MAX_int32;
        if (!OpenReferenceSeat(1,Player,nullptr)) return;
        RuntimePlayers.assign(Player,"East");
        NativeJoinIndex=2;
    }
    // A reserved East participant can authenticate before West.
    if (bProfilesRequired && Player==1) std::swap(FirstOwner,Player);
    if (!TeamRules.west.empty() && !Simulation.bindTeams(TeamRules,FirstOwner,Player,bPractice))
    {
        UE_LOG(LogTemp,Error,TEXT("Invalid team assignment"));
        return;
    }
    if (SightRules.mobile && !Simulation.bindSight(SightRules,FirstOwner,Player))
    {
        UE_LOG(LogTemp,Error,TEXT("Invalid visibility assignment"));
        return;
    }
    if (!TerritoryRules.empty() && !Simulation.bindTerritories(TerritoryRules,FirstOwner,Player))
    {
        UE_LOG(LogTemp,Error,TEXT("Invalid territory assignment"));
        return;
    }
    if (VictoryRules.enabled() && !Simulation.bindGameMode(VictoryRules))
    {
        UE_LOG(LogTemp,Error,TEXT("Invalid game mode assignment"));
        return;
    }
    if (EastAI.enabled())
    {
        if (!Simulation.bindAI(EastAI,Player))
        {
            UE_LOG(LogTemp,Error,TEXT("Invalid AI assignment"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("AI assigned East profile=%s"),UTF8_TO_TCHAR(EastAI.id.c_str()));
    }
    const bool Deployed=FactionSeats.IsEmpty() ? rts::deployBases(Simulation,FirstOwner,Player) :
        rts::deployBases(Simulation,FirstOwner,Player,FactionSeats[0].Data.starters,FactionSeats[1].Data.starters);
    if (!Deployed)
        UE_LOG(LogTemp,Error,TEXT("Reference deployment failed"));
}

void ARTSCommander::ClientReference_Implementation(FVector Home,const FString& FactoryPrice,const FString& UnitPrice)
{
    bReference=true;
    BuildPrice=FactoryPrice;
    TrainPrice=UnitPrice;
    HomePoint={Home.X,Home.Y,Home.Z};
    Rig.reset(HomePoint);
    Rig.distance=3400;
#if WITH_DEV_AUTOMATION_TESTS
    if (Home.Y<0 && FParse::Param(FCommandLine::Get(),TEXT("RTSReferenceSmoke")))
        Rig.goTo({0,1400,0});
#endif
    bShowNavigation=false;
}

void ARTSCommander::NotifyPlayer(const FString& Message)
{
    Feedback=Message;
    FeedbackUntil=GetWorld()->GetTimeSeconds()+3.5;
}

bool ARTSCommander::ReferenceInput(const FVector2D& Cursor)
{
    int32 W=0,H=0;
    GetViewportSize(W,H);
    const int Slot=rts::CommandLayout(W,H).hit(Cursor.X,Cursor.Y);
    if (PreviewRequest && (Picked.ids().size()!=1 || !Picked.ids().count(PreviewWorker)))
    {
        PreviewRequest=0;
        PreviewWidth=0;
    }
    const bool Left=WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const bool Right=WasInputKeyJustPressed(EKeys::RightMouseButton);
    if (Slot>=0 && (Left || Right || WasInputKeyJustReleased(EKeys::LeftMouseButton)))
    {
        bPicking=false;
        if (Left && Slot) ReferenceAction(Slot);
        return true;
    }
    if (bPlacingFactory && (Left || Right))
    {
        bPicking=false;
        bPlacingFactory=false;
        if (Left) PreviewAtCursor(Cursor,4);
        else NotifyPlayer(TEXT("Placement cancelled"));
        return true;
    }
    return false;
}

void ARTSCommander::ReferenceAction(int32 Slot)
{
    const auto& Entities=LocalEntities();
    if (Slot==1) { RTSResetCamera(); return; }
    if (Slot==5)
    {
        for (const auto& Pair:Entities)
            if (Pair.second.key==rts::headquarters && !CanSelect(Pair.second))
            {
                Rig.goTo(Pair.second.transform.position);
                return;
            }
        return;
    }
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* Row=State ? State->View().Header() : nullptr;
    if (!Row || !Row->StartedAt || Row->EndedAt) return;
    if (Slot==2)
    {
        rts::Id First=0,Current=Picked.ids().empty()?0:*Picked.ids().begin();
        for (const auto& Pair:Entities)
        {
            if (Pair.second.key!=3 || !CanSelect(Pair.second)) continue;
            if (!First) First=Pair.first;
            if (Pair.first>Current) { First=Pair.first; break; }
        }
        if (!First) return NotifyPlayer(TEXT("No workers available"));
        RTSClearSelection();
        RTSSelect(static_cast<int32>(First));
        RTSFocusSelection();
        return;
    }
    if (Picked.ids().empty()) return NotifyPlayer(TEXT("Select a worker, factory or soldier first"));
    if (Picked.ids().size()>1) { if (Slot==4) RTSStop(); else RTSFocusSelection(); return; }
    const auto Found=Entities.find(*Picked.ids().begin());
    if (Found==Entities.end()) return;
    const auto& Unit=Found->second;
    if (Slot==4)
    {
        if (PreviewWidth>0 || bPlacingFactory)
        {
            PreviewRequest=0;
            PreviewWidth=0;
            bPlacingFactory=false;
            return NotifyPlayer(TEXT("Preview cleared"));
        }
        if (Unit.production.product)
        {
            if (Unit.production.orders.empty()) return RTSClearRally();
            return RTSCancelProduction(static_cast<int64>(Unit.production.orders.back()));
        }
        if (Unit.site.builder)
        {
            RTSSelect(static_cast<int32>(Unit.site.builder));
            return RTSCancelBuild();
        }
        return RTSStop();
    }
    if (Unit.production.product) return RTSProduce();
    if (Unit.key!=3) return RTSFocusSelection();
    if (PreviewWidth>0 && bPreviewValid && PreviewWorker==Found->first) return ConfirmPlacement();
    PreviewRequest=0;
    PreviewWidth=0;
    bPlacingFactory=true;
    NotifyPlayer(TEXT("Click clear ground to preview a factory. Right-click to cancel."));
}

namespace
{
const TCHAR* UnitName(int32 Key)
{
    switch (Key)
    {
        case 3: return TEXT("Worker");
        case 4: return TEXT("Factory");
        case 5: return TEXT("Soldier");
        case 6: return TEXT("Metal");
        case 7: return TEXT("Energy");
        case 8: return TEXT("Depot");
        case 11: return TEXT("Outpost");
        case 12: return TEXT("Headquarters");
        default: return TEXT("Unit");
    }
}
}

void ARTSDebugHUD::DrawReference(const ARTSCommander& PC,int32 LocalId)
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* Row=State ? State->View().Header() : nullptr;
    const bool Finished=Row && Row->EndedAt;
    const bool Playing=Row && Row->StartedAt && !Finished && Row->Participants.Contains(LocalId);
    const auto& Entities=PC.LocalEntities();
    const rts::CommandLayout Layout(Canvas->ClipX,Canvas->ClipY);
    const float S=Layout.scale,L=Layout.left,B=Layout.bottom,T=Layout.top;
    const FLinearColor Panel(.009f,.019f,.038f,.97f),Soft(.025f,.054f,.089f,.98f),
        Mint(.13f,.91f,.66f),Amber(1.f,.57f,.14f),Ice(.82f,.93f,1.f),Muted(.36f,.56f,.7f),Blue(.16f,.62f,1.f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor Color)
    {
        DrawRect(Color,X,Y,W*S,H*S);
    };
    auto Text=[&](const FString& Line,float X,float Y,float MaxWidth,float Scale,FLinearColor Color)
    {
        float Width=0,Height=0;
        GetTextSize(Line,Width,Height);
        DrawText(Line,Color,X,Y,nullptr,S*FMath::Min(Scale,MaxWidth/FMath::Max(1.f,Width)));
    };
    auto Bar=[&](float X,float Y,float Width,float H,int Value,int Total,FLinearColor Color)
    {
        Box(X,Y,Width,H,Soft);
        if (Total>0 && Value>0) Box(X,Y,Width*FMath::Clamp(float(Value)/Total,0.f,1.f),H,Color);
    };
    const auto* Sight=State ? State->View().SightFor(LocalId) : nullptr;
    bool EnemyKnown=!Sight;
    int32 HomeHP=0,EnemyHP=0,Workers=0;
    TArray<FBox2D> Labels;
    FVector Eye;
    FRotator Rotation;
    PC.GetPlayerViewPoint(Eye,Rotation);
    if (Row && !Row->ModeName.IsEmpty() && Playing)
    {
        const float X=L+620*S,Y=T+(60+27*((Row->Territories.Num()+3)/4))*S;
        FString Label=Row->ModeName;
        if (Row->HoldRequired)
            Label+=FString::Printf(TEXT("   %s   %d / %d"),Row->HoldPlayer<0 ? TEXT("Open") :
                Row->HoldPlayer==LocalId ? TEXT("You") : TEXT("Enemy"),Row->HoldProgress,Row->HoldRequired);
        Box(X,Y,356,24,Panel);
        Text(Label,X+8*S,Y+3*S,340,1.f,Mint);
    }
    if (Row && !Row->ComputerName.IsEmpty())
    {
        const float X=L+980*S,Y=T+(60+27*((Row->Territories.Num()+3)/4))*S;
        Box(X,Y,252,24,Panel);
        Text(TEXT("EAST AI   /   ")+Row->ComputerName,X+8*S,Y+3*S,236,1.f,Ice);
    }
    if (Row && Row->AirType)
    {
        const float Y=T+(60+27*((Row->Territories.Num()+3)/4))*S;
        Box(L,Y,376,24,Panel);
        Text(TEXT("GROUND EXCLUSION"),L+8*S,Y+3*S,145,1.f,Amber);
        Text(FString::Printf(TEXT("AIR K%d  /  %d cm  /  EXCLUSION"),Row->AirType,Row->FlightHeight),
            L+164*S,Y+3*S,204,1.f,Blue);
        if (Row->SlotSpacing)
        {
            const FString Name=PC.FormationChoice ?
                FString(UTF8_TO_TCHAR(rts::shapeName(static_cast<rts::Shape>(PC.FormationChoice)))) : Row->FormationName;
            Box(L+380*S,Y,232,24,Panel);
            Text(FString::Printf(TEXT("FORMATION   %s   %d cm"),*Name,Row->SlotSpacing),
                L+388*S,Y+3*S,216,1.f,Mint);
        }
        for (const auto& Lane:Row->Lanes)
        {
            const double Z=Lane.Height;
            const FVector Points[]={{Lane.Lower.X,Lane.Lower.Y,Z},{Lane.Upper.X,Lane.Lower.Y,Z},
                {Lane.Upper.X,Lane.Upper.Y,Z},{Lane.Lower.X,Lane.Upper.Y,Z}};
            for (int32 J=0;J<6;++J)
            {
                const auto& A=Points[J%4];
                const auto& C=Points[(J+(J<4?1:2))%4];
                if (((A-Eye)|Rotation.Vector())<=0 || ((C-Eye)|Rotation.Vector())<=0) continue;
                const auto Start=Project(A),End=Project(C);
                DrawLine(Start.X,Start.Y,End.X,End.Y,Lane.Height ? Blue : Amber,(J<4?3:1)*S);
            }
        }
    }
    if (Row) for (int32 I=0;I<Row->Territories.Num();++I)
    {
        const auto& Z=Row->Territories[I];
        const auto Color=Z.bContested ? Amber : Z.Holder<0 ? Ice : Z.Holder==LocalId ? Mint : Blue;
        const float X=L+(I%4)*308*S,Y=T+(60+I/4*27)*S;
        FString Status=Z.Holder<0 ? FString(TEXT("Open")) : FString::Printf(TEXT("P%d"),Z.Holder);
        if (Z.bContested) Status+=TEXT(" / Contested");
        else if (Z.Claimant>=0) Status+=FString::Printf(TEXT(" / P%d %d%%"),Z.Claimant,100*Z.Progress/Z.Required);
        Box(X,Y,304,25,Panel);
        Text(FString::Printf(TEXT("%s   %s   +%d %s"),*Z.Name,*Status,Z.Amount,
            Z.Resource==1 ? TEXT("M") : TEXT("E")),X+6*S,Y+2*S,292,1.f,Color);
        Bar(X,Y+21*S,304,3,Z.Progress,Z.Required,Amber);
        const double Height=FMath::Clamp(0.,Z.Lower.Z,Z.Upper.Z);
        FVector Points[]={{Z.Lower.X,Z.Lower.Y,Height},{Z.Upper.X,Z.Lower.Y,Height},
            {Z.Upper.X,Z.Upper.Y,Height},{Z.Lower.X,Z.Upper.Y,Height}};
        for (int32 J=0;J<4;++J)
        {
            const auto& A=Points[J];
            const auto& C=Points[(J+1)%4];
            if (((A-Eye)|Rotation.Vector())<=0 || ((C-Eye)|Rotation.Vector())<=0) continue;
            const auto Start=Project(A),End=Project(C);
            DrawLine(Start.X,Start.Y,End.X,End.Y,Color,2*S);
        }
    }
    for (const auto& Pair:Entities)
    {
        const auto& E=Pair.second;
        const bool Mine=E.owner==LocalId;
        const bool Deposit=E.harvest.depositKey!=0;
        if (E.key==rts::headquarters)
        {
            (Mine ? HomeHP : EnemyHP)=E.health;
            if (!Mine) EnemyKnown=true;
        }
        if (Mine && E.key==3) ++Workers;
        const auto& P=E.transform.position;
        const FVector WorldPoint(P.x,P.y,P.z+(E.key==4 || E.key==12 ? 340. : 190.));
        if (((WorldPoint-Eye)|Rotation.Vector())<=0) continue;
        const FVector Pixel=Project(WorldPoint);
        if (Pixel.X<0 || Pixel.X>Canvas->ClipX || Pixel.Y<T+72*S || Pixel.Y>B) continue;
        const auto Color=Deposit ? (E.key==6 ? Ice : Blue) : Mine ? Mint : Amber;
        const bool Selected=PC.Picked.ids().count(Pair.first)>0;
        const auto& Q=E.production;
        const bool Building=E.site.builder!=0;
        const bool Training=!Q.orders.empty();
        const bool Active=Building || Training;
        if (PC.bShowLabels || Selected || Active)
        {
            FString Label=UnitName(E.key);
            if (Deposit) Label+=FString::Printf(TEXT("  %d"),E.harvest.remaining);
            else if (E.harvest.cargo) Label+=FString::Printf(TEXT("  +%d"),E.harvest.cargo);
            else if (Training) Label+=FString::Printf(TEXT("  x%d"),static_cast<int32>(Q.orders.size()));
            else if (E.attackTarget) Label+=TEXT("  FIRE");
            const float W=E.key==3 && !E.harvest.cargo ? 80.f : 98.f;
            const float X=FMath::Clamp(float(Pixel.X)-W*S*.5f,0.f,Canvas->ClipX-W*S);
            float Y=Pixel.Y-30*S;
            FBox2D Area;
            for (int Lane=0;Lane<4;++Lane)
            {
                Area=FBox2D(FVector2D(X,Y),FVector2D(X+W*S,Y+33*S));
                if (!Labels.ContainsByPredicate([&](const FBox2D& Other){return Other.Intersect(Area);})) break;
                Y-=35*S;
            }
            if (Y<T+60*S) continue;
            Labels.Add(Area);
#if WITH_DEV_AUTOMATION_TESTS
        if (Active && (Building ? !SawBuild : !SawQueue) &&
            (Building ? E.site.done : Q.done)>0 && FParse::Param(FCommandLine::Get(),TEXT("RTSReferenceSmoke")))
        {
            (Building ? SawBuild : SawQueue)=true;
            UE_LOG(LogTemp,Display,TEXT("Reference HUD %s | %s"),Building ? TEXT("build") : TEXT("queue"),*PC.Funds);
        }
#endif
            Box(X,Y,W,Active?32:25,Panel);
            Text(Label,X+6*S,Y+2*S,W-10,1.f,Color);
            if (!Deposit) Bar(X,Y+21*S,W,4,E.health,E.maxHealth,Color);
            if (Active) Bar(X,Y+26*S,W,5,Building?E.site.done:Q.done,Building?E.site.required:Q.required,Amber);
        }
    }

    if (Sight && Sight->Ground.Num()==rts::SightView::width*rts::SightView::width)
    {
        constexpr int N=rts::SightView::width;
        const float X=L+8*S,Y=B-166*S;
        Box(X-5*S,Y-5*S,154,165,Panel);
        for (int I=0;I<N*N;++I)
        {
            const auto Value=Sight->Ground[I];
            Box(X+6*(I%N)*S,Y+6*(N-1-I/N)*S,6,6,
                Value==2 ? FLinearColor(.085f,.24f,.29f) : Value==1 ? Soft : Panel);
        }
        auto Mark=[&](double PX,double PY,FLinearColor Color,bool Old)
        {
            const double U=N/2+PX/rts::SightView::cell,V=N/2-PY/rts::SightView::cell;
            if (U<0 || V<0 || U>=N || V>=N) return;
            const float A=X+(6*U-2)*S,D=Y+(6*V-2)*S;
            Box(A,D,5,5,Color);
            if (Old) Box(A+S,D+S,3,3,Panel);
        };
        for (const auto& Last:Sight->Memory) Mark(Last.Point.X,Last.Point.Y,Muted,true);
        for (const auto& Pair:Entities)
        {
            const auto& Unit=Pair.second;
            const auto& Point=Unit.transform.position;
            Mark(Point.x,Point.y,Unit.harvest.depositKey ? Ice : Unit.owner==LocalId ? Mint : Amber,false);
        }
        Text(TEXT("SIGHT   /   +Y UP"),X,Y+145*S,142,.82f,Ice);
    }
    Box(L,T,1232,55,Panel);
    Box(L,T,4,55,Mint);
    Text(PC.LocalFaction.IsEmpty()?FString(TEXT("RTS  /  COMMAND")):PC.LocalFaction,
        L+18*S,T+16*S,166,1.35f,PC.LocalFaction.IsEmpty()?Ice:PC.FactionAccent);
    Text(PC.Funds.IsEmpty()?FString(TEXT("Observing")):PC.Funds,L+210*S,T+16*S,500,1.24f,Mint);
    Text(FString::Printf(TEXT("CREW   %d"),Workers),L+734*S,T+17*S,96,1.12f,Ice);
    Text(FString::Printf(TEXT("YOUR HQ    %d"),HomeHP),L+862*S,T+8*S,150,1.1f,Mint);
    Text(EnemyKnown ? FString::Printf(TEXT("ENEMY HQ    %d"),EnemyHP) : FString(TEXT("ENEMY HQ    ?")),L+1048*S,T+8*S,158,1.1f,Amber);
    Bar(L+862*S,T+34*S,150,6,HomeHP,150,Mint);
    Bar(L+1048*S,T+34*S,158,6,EnemyHP,150,Amber);

    if (!PC.Pad.active)
    {
        Box(L,B,1232,96,Panel);
        Box(L,B,4,96,Mint);
        FString Title=Row && !Row->ModeGoal.IsEmpty() ? Row->ModeGoal : TEXT("Destroy the enemy headquarters");
        FString Hint=TEXT("Select workers and right-click Metal or Energy to gather");
        FString Primary=TEXT("Focus"),Secondary=TEXT("Stop"),Cost=TEXT("F");
        const auto It=PC.Picked.ids().size()==1 ? Entities.find(*PC.Picked.ids().begin()) : Entities.end();
        if (PC.Picked.ids().size()>1) Title=FString::Printf(TEXT("%d units selected"),static_cast<int32>(PC.Picked.ids().size()));
        if (It!=Entities.end())
        {
            const auto& Unit=It->second;
            Title=FString::Printf(TEXT("%s    %d / %d HP"),UnitName(Unit.key),Unit.health,Unit.maxHealth);
            if (!Unit.statuses.empty())
            {
                const auto& First=Unit.statuses.front();
                Title+=FString::Printf(TEXT("   %.16s x%d"),UTF8_TO_TCHAR(First.effect.id.c_str()),First.stacks);
                if (Unit.statuses.size()>1) Title+=FString::Printf(TEXT(" +%d"),static_cast<int32>(Unit.statuses.size()-1));
            }
            if (Unit.key==3)
            {
                Primary=PC.bPreviewValid && PC.PreviewWidth>0 && PC.PreviewWorker==It->first ? TEXT("Confirm") : TEXT("Factory");
                Secondary=PC.bPlacingFactory || PC.PreviewWidth>0 ? TEXT("Cancel") : TEXT("Stop");
                Cost=PC.BuildPrice;
                Hint=PC.bPlacingFactory ? TEXT("Click a site to preview. Right-click to cancel.") :
                    TEXT("Right-click a deposit to gather or open ground to move");
            }
            else if (Unit.site.builder)
            {
                Hint=FString::Printf(TEXT("Construction    %d / %d"),Unit.site.done,Unit.site.required);
                Secondary=TEXT("Cancel build");
            }
            else if (Unit.production.product)
            {
                Primary=TEXT("Train soldier");
                Cost=PC.TrainPrice;
                const auto& Q=Unit.production;
                Hint=FString::Printf(TEXT("Queue %d / 5     %d / %d ticks     %s"),static_cast<int32>(Q.orders.size()),
                    Q.done,Q.required,Q.blocked ? TEXT("Exit blocked") : TEXT("Right-click to set rally"));
                Secondary=Q.orders.empty()?TEXT("Clear rally"):TEXT("Refund last");
            }
            else if (Unit.key==5) Hint=Sight ? TEXT("Scout ahead and right-click a visible enemy") : TEXT("View enemy, then right-click their headquarters to attack");
            else Hint=TEXT("Protect your headquarters. Use workers to build a factory.");
        }
        Text(Title,L+20*S,B+10*S,514,1.4f,Ice);
        Text(Hint,L+20*S,B+40*S,514,1.f,Muted);
        const bool Notice=GetWorld()->GetTimeSeconds()<PC.FeedbackUntil;
        Text(Notice ? PC.Feedback : FString(TEXT("WASD  Pan      Wheel  Zoom      X  Stop      C  Clear")),
            L+20*S,B+64*S,518,1.f,Notice?Amber:Mint);
        const FString Names[]={TEXT("Base"),TEXT("Worker"),Primary,Secondary,TEXT("View enemy")};
        const FString Notes[]={TEXT("Home"),TEXT("Cycle"),Cost,TEXT("Order"),TEXT("Camera")};
        double MX=0,MY=0;
        const int Hover=PC.GetMousePosition(MX,MY) ? Layout.hit(MX,MY) : -1;
        for (int I=0;I<5;++I)
        {
            const float X=L+(556+132*I)*S;
            const bool Enabled=I==0 || I==4 || (Playing && (I==1 || !PC.Picked.ids().empty()));
            const auto Accent=I==4 ? Amber : Mint;
            Box(X,B+18*S,124,60,Enabled && Hover==I+1 ? FLinearColor(.06f,.16f,.19f) : Soft);
            Box(X,B+18*S,124,2,Enabled?Accent:Muted);
            Text(Names[I],X+10*S,B+27*S,105,1.14f,Enabled?Ice:Muted);
            Text(Notes[I],X+10*S,B+52*S,105,.97f,Enabled?Accent:Muted);
        }
    }
    if (!Playing)
    {
        const FString Message=Finished ? State->View().OutcomeText(LocalId) :
            Row && Row->StartedAt ? TEXT("Observing match") : TEXT("Waiting for a second commander");
#if WITH_DEV_AUTOMATION_TESTS
        if (Finished && !SawFinal && FParse::Param(FCommandLine::Get(),TEXT("RTSReferenceSmoke")))
        {
            SawFinal=true;
            UE_LOG(LogTemp,Display,TEXT("Reference HUD %s | %s"),*Message,*PC.Funds);
        }
#endif
        const float X=Canvas->ClipX*.5f-290*S,Y=T+72*S;
        Box(X,Y,580,58,Panel);
        Box(X,Y,5,58,Row && LocalId>=0 && (Row->WinnerId==LocalId || Row->CoWinnerId==LocalId)?Mint:Amber);
        Text(Message,X+20*S,Y+15*S,540,1.52f,Ice);
    }
}

#if WITH_DEV_AUTOMATION_TESTS
void ARTSCommander::CheckReference()
{
    const auto& Units=Remote.visible;
    if (!Units.count(10) || !CanSelect(Units.at(10))) return;
    if (!SmokeStage && Units.size()==16)
    {
        ServerOrder(++NextRequest,static_cast<uint8>(rts::Action::Move),{2},FVector::ZeroVector,false,0);
        for (int I=10;I<=12;++I) { RTSSelect(I); RTSGather(I+4); }
        RTSSelect(10);
        RTSPreview(4,400,2540,0);
        SmokeStage=1;
    }
    else if (SmokeStage==1 && Funds.Contains(TEXT("Metal 1300/2000 (0 held)")) &&
        Funds.Contains(TEXT("Energy 450/1000 (0 held)")))
    {
        RTSPreview(4,-600,1150,0);
        SmokeStage=2;
    }
    else if (SmokeStage==2 && bPreviewValid && PreviewWidth>0)
    {
        ReferenceAction(3);
        SmokeStage=3;
    }
    else if (SmokeStage==3 && Units.count(17) && Units.at(17).site.complete())
    {
        RTSSelect(10);
        RTSMove(-1250,1150,0);
        SmokeStage=4;
    }
    else if (SmokeStage==4 && Units.at(10).transform.position.x<=-1249)
    {
        RTSSelect(17);
        RTSRally(-450,0,0);
        ReferenceAction(3);
        ReferenceAction(3);
        SmokeStage=5;
    }
    else if (SmokeStage==5 && Units.at(17).production.orders.size()==2)
    {
        ReferenceAction(4);
        SmokeStage=6;
    }
    else if (SmokeStage==6 && Units.count(18) && Units.at(18).key==5 &&
        Funds.Contains(TEXT("Metal 400/2000 (0 held)")) && Funds.Contains(TEXT("Energy 150/1000 (0 held)")))
    {
        RTSSelect(18);
        ReferenceAction(5);
        RTSAttack(1);
        SmokeStage=7;
    }
    else if (SmokeStage==7 && !Units.count(1) && Remote.active.empty())
    {
        RTSOutcome();
        RTSNetCompare();
        SmokeStage=8;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSReferenceTest,"RTS.Foundation.Reference",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSReferenceTest::RunTest(const FString& Parameters)
{
    rts::Model Model;
    if (!TestTrue(TEXT("Configure"),Model.configure(20,rts::referenceTypes(),{},{},160,2,rts::headquarters))) return false;
    Model.setPaused(true);
    TestTrue(TEXT("Two bases"),rts::deployBases(Model,41,42));
    Model.step();
    FRTSNetSnapshot View;
    View.Seed(Model);
    TestTrue(TEXT("Initial roster"),View.Items.Num()==17 && View.Header()->Participants.Num()==2);
    TestTrue(TEXT("Enemy camera button"),rts::CommandLayout(1280,720).hit(1130,654)==5);
    return !HasAnyErrors();
}
#endif
