#include "RTSStrategyMenu.h"
#include "InputAction.h"
#include "RTSMatch.h"
#include "RTSFactionDefinition.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EnhancedPlayerInput.h"
#include "Kismet/GameplayStatics.h"

bool ARTSCommander::CanBrowseStrategies() const
{
    if (!PadCanTravel() || !MissionView.MissionId.IsEmpty()) return false;
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    return Match && !Match->bReference && !Match->bCampaignWorld && !Match->Rules &&
        !Match->Simulation.outcome().started;
}

void ARTSCommander::RTSStrategies()
{
    if (!CanBrowseStrategies()) return SpatialMessage(TEXT("Open strategies from the standalone sandbox"));
    using Menu=rts::StrategyMenu;
    ActivateStrategy(bStrategyOpen ? Menu::close : Menu::open);
}

void ARTSCommander::ActivateStrategy(int32 Action)
{
    using Menu=rts::StrategyMenu;
    if (Action==Menu::close)
    {
        bStrategyOpen=false;
        ResetPad();
        return;
    }
    if (!CanBrowseStrategies()) return;
    if (Action==Menu::open)
    {
        ResetPad();
        bDraggingView=bPicking=bPlacingFactory=false;
        PreviewRequest=0;
        PreviewWidth=0;
        StrategyIds=URTSStrategyDefinition::StrategyIds();
        StrategyMenu.move(0,StrategyIds.Num());
        bStrategyOpen=true;
        PreviewStrategy();
        UE_LOG(LogTemp,Display,TEXT("Strategy browser opened with %d entries"),StrategyIds.Num());
        return;
    }
    if (!bStrategyOpen || StrategyIds.IsEmpty()) return;
    if (Action==Menu::practice || Action==Menu::host)
    {
        PreviewStrategy();
        if (!StrategyError.IsEmpty()) return;
        const auto& Id=StrategyIds[StrategyMenu.index];
        const FString Options=FString(Action==Menu::host ? TEXT("listen?RTSReference") : TEXT("RTSPractice"))+
            TEXT("?RTSStrategy=")+Id;
        UE_LOG(LogTemp,Display,TEXT("Browser launching %s"),*Options);
        bStrategyOpen=false;
        ResetPad();
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,Options);
        return;
    }
    if (Action==Menu::previous || Action==Menu::next)
        StrategyMenu.page(Action==Menu::previous ? -1 : 1,StrategyIds.Num());
    else if (Action>=0 && Action<Menu::rows && StrategyIds.IsValidIndex(StrategyMenu.first()+Action))
        StrategyMenu.index=StrategyMenu.first()+Action;
    else return;
    PreviewStrategy();
}

bool ARTSCommander::StrategyInput()
{
    using Menu=rts::StrategyMenu;
    namespace gp=rts::pad;
    if (!CanBrowseStrategies()) { bStrategyOpen=false; return false; }
    if (!bStrategyOpen && Pad.page!=gp::Page::Field) return false;
    int32 W=0,H=0;
    GetViewportSize(W,H);
    const float S=FMath::Min(W/960.f,H/540.f);
    float X=0,Y=0;
    const int Hit=S>0 && GetMousePosition(X,Y) ?
        StrategyMenu.hit((X-W*.5f)/S+480,(Y-H*.5f)/S+270,StrategyIds.Num(),bStrategyOpen) : Menu::none;
    if (WasInputKeyJustPressed(EKeys::LeftMouseButton) && Hit!=Menu::none)
    {
        ActivateStrategy(Hit);
        return true;
    }
    if (WasInputKeyJustPressed(EKeys::F6)) { RTSStrategies(); return true; }
    if (!bStrategyOpen) return false;
    auto* Input=Cast<UEnhancedPlayerInput>(PlayerInput);
    unsigned Mask=0;
    if (Input && PadActions.Num()==gp::Count)
        for (int I=0;I<gp::PanX;++I)
            if (Input->GetActionValue(PadActions[Pad.prefs.keys[I]]).Get<float>()>.5f) Mask|=1u<<I;
    Pad.edges.sample(Mask);
    auto Press=[&](gp::Button Button,const FKey& Key){ return Pad.edges.hit(Button) || WasInputKeyJustPressed(Key); };
    if (Press(gp::Back,EKeys::BackSpace) || WasInputKeyJustPressed(EKeys::RightMouseButton))
        ActivateStrategy(Menu::close);
    else if (Press(gp::Select,EKeys::Enter)) ActivateStrategy(Menu::practice);
    else if (Press(gp::Order,EKeys::H)) ActivateStrategy(Menu::host);
    else if (Press(gp::Previous,EKeys::Left)) ActivateStrategy(Menu::previous);
    else if (Press(gp::Alert,EKeys::Right)) ActivateStrategy(Menu::next);
    else
    {
        const int Step=int(Press(gp::Next,EKeys::Down) || WasInputKeyJustPressed(EKeys::MouseScrollDown))-
            int(Press(gp::Commands,EKeys::Up) || WasInputKeyJustPressed(EKeys::MouseScrollUp));
        if (Step) { StrategyMenu.move(Step,StrategyIds.Num()); PreviewStrategy(); }
    }
    return true;
}

void ARTSDebugHUD::DrawStrategies(const ARTSCommander& PC)
{
    using Menu=rts::StrategyMenu;
    namespace gp=rts::pad;
    const float S=FMath::Min(Canvas->ClipX/960.f,Canvas->ClipY/540.f);
    if (S<=0) return;
    const float L=Canvas->ClipX*.5f-480*S,T=Canvas->ClipY*.5f-270*S;
    const FLinearColor Ink(.009f,.021f,.042f,.99f),Panel(.032f,.075f,.116f),White(.88f,.95f,1),
        Mint(.17f,.9f,.72f),Muted(.48f,.66f,.79f),Gold(1,.65f,.23f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C){ DrawRect(C,L+X*S,T+Y*S,W*S,H*S); };
    auto Label=[&](const FString& Value,float X,float Y,float W,float Size,FLinearColor C)
    {
        float TW=0,TH=0;
        GetTextSize(Value,TW,TH);
        const float Scale=FMath::Min(Size,W/FMath::Max(1.f,TW));
        DrawText(Value,C,L+X*S,T+(Y-TH*Scale*.5f)*S,nullptr,Scale*S);
    };
    float MX=0,MY=0;
    const bool Cursor=PC.GetMousePosition(MX,MY);
    auto Button=[&](int Id,const FString& Value,bool Active=false,bool Disabled=false)
    {
        const auto R=Menu::rect(Id);
        const bool Hover=Cursor && R.contains((MX-L)/S,(MY-T)/S);
        Box(R.x,R.y,R.w,R.h,Disabled ? Ink : Active ? Mint : Hover ? FLinearColor(.08f,.22f,.29f) : Panel);
        if (Hover && !Disabled) Box(R.x,R.y,R.w,2,White);
        Label(Value,R.x+12,R.y+R.h*.5f,R.w-24,1.08f,Disabled ? Muted : Active ? Ink : White);
    };
    auto Key=[&](int I){return TEXT("[")+PC.PadLabel(I)+TEXT("] ");};
    if (!PC.bStrategyOpen)
    {
        Button(Menu::open,Key(gp::Panel)+TEXT("Strategies    F6"),true);
        return;
    }
    DrawRect(FLinearColor(0,0,0,.76f),0,0,Canvas->ClipX,Canvas->ClipY);
    Box(76,42,808,456,Ink);
    Box(76,42,808,3,Mint);
    Label(TEXT("CHOOSE A STRATEGY"),98,76,450,1.65f,White);
    Button(Menu::close,Key(gp::Back)+TEXT("Back"));
    const auto& List=PC.StrategyIds;
    const int Index=PC.StrategyMenu.index;
    Label(FString::Printf(TEXT("MATCHUPS     %d / %d"),List.IsEmpty()?0:Index+1,List.Num()),98,108,248,.98f,Mint);
    for (int I=0;I<Menu::rows;++I)
    {
        const int Row=PC.StrategyMenu.first()+I;
        if (List.IsValidIndex(Row)) Button(I,List[Row],Index==Row);
    }
    Button(Menu::previous,TEXT("<   Previous"));
    Button(Menu::next,TEXT("Next   >"));
    Box(382,126,470,237,FLinearColor(.018f,.046f,.076f));
    Label(List.IsValidIndex(Index)?List[Index]:FString(TEXT("Strategy")),400,152,434,1.55f,White);
    const bool Invalid=!PC.StrategyError.IsEmpty();
    if (Invalid) Label(PC.StrategyError,400,207,434,1.1f,Gold);
    for (int I=0;I<PC.StrategyPreview.Num();++I)
        Label(PC.StrategyPreview[I],400,188+I*29,434,1.12f,I==0 ? Gold : I==5 ? Mint : White);
    Button(Menu::practice,Key(gp::Select)+TEXT("Practice    Enter"),!Invalid,Invalid);
    Button(Menu::host,Key(gp::Order)+TEXT("Host match    H"),false,Invalid);
    Label(TEXT("D-pad or arrows to browse     /     Left and right change pages     /     Launch replaces the sandbox"),98,462,752,1.f,Muted);
}
