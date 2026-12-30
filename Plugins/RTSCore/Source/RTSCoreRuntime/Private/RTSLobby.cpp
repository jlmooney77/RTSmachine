#include "RTSLobby.h"
#include "RTSMatch.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"
#include "InputCoreTypes.h"

namespace
{
using LobbyRules=rts::Lobby;
const TCHAR* const LobbyActions[]={TEXT("Map"),TEXT("Teams"),TEXT("Fog"),TEXT("Observers"),
    TEXT("West"),TEXT("East"),TEXT("Swap"),TEXT("Role"),TEXT("Ready"),TEXT("Start"),TEXT("Wait")};
struct FLobbyLayout
{
    float S,L,T;
    FLobbyLayout(float W,float H)
    {
        S=FMath::Max(.01f,FMath::Min(W/930.f,H/630.f));
        L=(W-840*S)/2;
        T=(H-548*S)/2;
    }
    static int X(int I) { return 28+400*(I%2); }
    static int Y(int I) { return 114+62*(I/2)+(I>=4?45:0)+(I>=8?18:0); }
    int Hit(float MX,float MY) const
    {
        const float U=(MX-L)/S,V=(MY-T)/S;
        for (int I=0;I<10;++I)
            if (U>=X(I) && U<X(I)+384 && V>=Y(I) && V<Y(I)+50) return I;
        return -1;
    }
};
}

void ARTSMatch::BroadcastLobby()
{
    if (!InLobby()) return;
    FRTSLobbyView View;
    View.Revision=Lobby.revision;
    auto Name=[&](int I){ return FString(UTF8_TO_TCHAR(LobbyFactions[Lobby.seats[I].faction].Data.id.c_str())); };
    auto Row=[&](int I)
    {
        const auto& S=Lobby.seats[I];
        return S.owner ? FString::Printf(TEXT("%s   P%d%s   /   %s"),I?TEXT("EAST"):TEXT("WEST"),S.owner,
            Lobby.leader==S.owner?TEXT("   LEADER"):TEXT(""),S.ready?TEXT("READY"):TEXT("WAITING")) :
            FString(I?TEXT("EAST   /   OPEN"):TEXT("WEST   /   OPEN"));
    };
    View.West=Row(0);
    View.East=Row(1);
    const TCHAR* Relation=Lobby.relation==0?TEXT("Hostile"):Lobby.relation==1?TEXT("Neutral"):TEXT("Allied");
    View.Labels={Lobby.divide?TEXT("Map   /   Divide"):TEXT("Map   /   Open field"),
        FString::Printf(TEXT("Dawn vs Dusk   /   %s"),Relation),
        Lobby.fog?TEXT("Fog of war   /   On"):TEXT("Fog of war   /   Off"),
        Lobby.open?TEXT("Observers   /   Open"):TEXT("Observers   /   Closed"),
        TEXT("Dawn   /   ")+Name(0),TEXT("Dusk   /   ")+Name(1),TEXT("Swap teams"),TEXT("Observe"),TEXT("Ready"),TEXT("Start match")};
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* PC=Cast<ARTSCommander>(It->Get());
        auto* PS=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
        if (!PS || PC->bRetiredSession) continue;
        const int Id=PS->GetPlayerId(),Side=Lobby.side(Id);
        if (Side<0 && !Lobby.watching.count(Id)) continue;
        View.Status=FString::Printf(TEXT("P%d   /   %s      %s      %d observing      Setup %d"),Id,
            Side<0?TEXT("Observer"):Side?TEXT("East"):TEXT("West"),
            Lobby.reserved?TEXT("Reserved"):TEXT("Guest"),int32(Lobby.watching.size()),Lobby.revision);
        View.Permissions=0;
        for (int I=0;I<10;++I) if (Lobby.allowed(Id,I)) View.Permissions|=1<<I;
        View.bReady=Side>=0 && Lobby.seats[Side].ready;
        View.Labels[7]=Side<0?TEXT("Take open seat"):TEXT("Observe");
        View.Labels[8]=View.bReady?TEXT("Withdraw ready"):TEXT("Ready");
        PC->ClientLobby(View);
    }
}

void ARTSCommander::ClientLobby_Implementation(const FRTSLobbyView& View)
{
    LobbyView=View;
    if (!View.Revision) return;
    UE_LOG(LogTemp,Display,TEXT("RTS lobby %s | %s | %s | %s | %s"),*View.Status,*View.West,*View.East,
        *View.Labels[0],*View.Labels[1]);
}

void ARTSCommander::RTSLobby(const FString& Action)
{
    if (!LobbyView.Revision) return SpatialMessage(TEXT("RTS lobby inactive"));
    if (Action.Equals(TEXT("Status"),ESearchCase::IgnoreCase))
    {
        SpatialMessage(LobbyView.Status+TEXT(" | ")+LobbyView.West+TEXT(" | ")+LobbyView.East);
        for (int I=0;I<6;++I) SpatialMessage(LobbyView.Labels[I]);
        return;
    }
    for (int I=0;I<=LobbyRules::Wait;++I)
        if (Action.Equals(LobbyActions[I],ESearchCase::IgnoreCase))
            return ServerLobby(LobbyView.Revision,I);
    SpatialMessage(TEXT("RTSLobby Status Map Teams Fog Observers West East Swap Role Ready Wait Start"));
}

void ARTSCommander::ServerLobby_Implementation(int32 Revision,int32 Action)
{
    if (auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>()) Match->LobbyRequest(this,Revision,Action);
}

void ARTSMatch::LobbyRequest(ARTSCommander* PC,int32 Revision,int32 Action)
{
    auto* PS=PC->GetPlayerState<APlayerState>();
    if (!InLobby() || !PS || PC->bRetiredSession) return;
    const int Id=PS->GetPlayerId();
    if (Action==LobbyRules::Start && Lobby.allowed(Id,Action) && Revision==Lobby.revision)
    {
        if (!LaunchLobby()) PC->ClientMessage(TEXT("Deployment failed. Check the faction and map settings."));
        return;
    }
    if (!Lobby.apply(Id,Revision,Action,LobbyFactions.Num()))
    {
        UE_LOG(LogTemp,Display,TEXT("RTS lobby denied owner=%d action=%d"),Id,Action);
        PC->ClientMessage(TEXT("Lobby action unavailable or setup changed."));
        return;
    }
    BroadcastLobby();
}

bool ARTSMatch::LaunchLobby()
{
    const auto& A=LobbyFactions[Lobby.seats[0].faction];
    const auto& B=LobbyFactions[Lobby.seats[1].faction];
    auto Game=std::make_unique<rts::Model>();
    auto Players=RuntimePlayers;
    if (!Players.assign(Lobby.seats[0].owner,"West") || !Players.assign(Lobby.seats[1].owner,"East") ||
        !Lobby.prepare(*Game,A.Data,B.Data) || !Lobby.apply(Lobby.leader,Lobby.revision,LobbyRules::Start,LobbyFactions.Num()))
        return false;
    Simulation=std::move(*Game);
    RuntimePlayers=std::move(Players);
    FirstOwner=Lobby.seats[0].owner;
    NativeJoinIndex=2;
    TeamRules=Lobby.teams();
    SightRules=Lobby.sight();
    FactionSeats={A,B};
    UE_LOG(LogTemp,Display,TEXT("RTS lobby launched map=%s relation=%d fog=%d west=%d east=%d tick=%llu"),
        Lobby.divide?TEXT("Divide"):TEXT("Open"),Lobby.relation,Lobby.fog?1:0,FirstOwner,Lobby.seats[1].owner,Simulation.time());
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* PC=Cast<ARTSCommander>(It->Get());
        auto* PS=PC ? PC->GetPlayerState<APlayerState>() : nullptr;
        if (!PS || PC->bRetiredSession || PS->GetPlayerId()<=0) continue;
        const int Id=PS->GetPlayerId();
        PC->ClientLobby(FRTSLobbyView{});
        if (Lobby.side(Id)>=0) RestoreParticipant(PC,Id);
        else AdmitPlayer(PC);
        PC->ClientSessionReady(PC->SessionId,UTF8_TO_TCHAR(RuntimePlayers.seatFor(Id).c_str()),
            Id,bProfilesRequired,PC->bReconnected,0,0);
    }
    PublishEvents();
    return true;
}

void ARTSCommander::LobbyInput()
{
    int32 W=0,H=0;
    GetViewportSize(W,H);
    const FLobbyLayout Layout(W,H);
    auto Press=[&](FKey Key){ return WasInputKeyJustPressed(Key); };
    float X=0,Y=0;
    const int Hit=GetMousePosition(X,Y)?Layout.Hit(X,Y):-1;
    const bool Click=Press(EKeys::LeftMouseButton);
    if (Click && Hit>=0) LobbyFocus=Hit;
    else if (Press(EKeys::Left) || Press(EKeys::Right) || Press(EKeys::Gamepad_DPad_Left) ||
        Press(EKeys::Gamepad_DPad_Right)) LobbyFocus^=1;
    else if (Press(EKeys::Down) || Press(EKeys::Gamepad_DPad_Down)) LobbyFocus=(LobbyFocus+2)%10;
    else if (Press(EKeys::Up) || Press(EKeys::Gamepad_DPad_Up)) LobbyFocus=(LobbyFocus+8)%10;
    const bool Space=Press(EKeys::SpaceBar);
    const int Action=Space ? LobbyRules::Ready : LobbyFocus;
    if (Space || (Click && Hit>=0) || Press(EKeys::Enter) || Press(EKeys::Gamepad_FaceButton_Bottom))
        ActivateLobby(Action);
}

void ARTSCommander::ActivateLobby(int32 Action)
{
    if (Action>=0 && Action<10 && (LobbyView.Permissions&(1<<Action)))
        ServerLobby(LobbyView.Revision,Action==LobbyRules::Ready && LobbyView.bReady ? LobbyRules::Wait : Action);
}

void ARTSDebugHUD::DrawLobby(const ARTSCommander& PC)
{
    const auto& View=PC.LobbyView;
    const FLobbyLayout Layout(Canvas->ClipX,Canvas->ClipY);
    const float S=Layout.S,L=Layout.L,T=Layout.T;
    const FLinearColor Ink(.007f,.015f,.034f),Panel(.032f,.077f,.126f),Mint(.16f,.91f,.72f),
        Gold(1,.66f,.21f),White(.9f,.96f,1),Muted(.4f,.56f,.69f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C){ DrawRect(C,L+X*S,T+Y*S,W*S,H*S); };
    auto Label=[&](const FString& Text,float X,float Y,float W,float Size,FLinearColor C)
    {
        float TW=0,TH=0;
        GetTextSize(Text,TW,TH);
        const float Scale=FMath::Min(Size,W/FMath::Max(1.f,TW));
        DrawText(Text,C,L+X*S,T+(Y-TH*Scale*.5f)*S,nullptr,S*Scale);
    };
    DrawRect(Ink,0,0,Canvas->ClipX,Canvas->ClipY);
    Box(0,0,840,548,FLinearColor(.013f,.03f,.06f));
    Box(0,0,840,4,Mint);
    Label(TEXT("MATCH LOBBY"),28,38,330,1.85f,White);
    Label(TEXT("HEADQUARTERS   /   1 v 1"),505,38,307,1.1f,Mint);
    Label(View.Status,28,80,784,1.12f,Muted);
    Label(View.West,28,260,380,1.1f,Mint);
    Label(View.East,428,260,380,1.1f,Gold);
    float MX=0,MY=0;
    const int Hover=PC.GetMousePosition(MX,MY)?Layout.Hit(MX,MY):-1;
    for (int I=0;I<10;++I)
    {
        const int X=Layout.X(I),Y=Layout.Y(I);
        const bool Enabled=(View.Permissions&(1<<I))!=0;
        const bool Primary=Enabled && I>=8;
        Box(X,Y,384,50,Primary?Mint:Enabled?Panel:Ink);
        if (PC.LobbyFocus==I || Hover==I) Box(X,Y,4,50,Gold);
        Label(View.Labels[I],X+19,Y+25,350,1.25f,Primary?Ink:Enabled?White:Muted);
    }
    Label(TEXT("Arrows to navigate     Enter to select     Space to ready     Both players must approve"),28,520,780,1.f,Muted);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSLobbyTest,"RTS.Foundation.Lobby",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSLobbyTest::RunTest(const FString&)
{
    LobbyRules Room;
    if (!Room.join(9) || !Room.join(2)) return false;
    TestFalse(TEXT("Host cannot launch early"),Room.allowed(9,LobbyRules::Start));
    TestFalse(TEXT("Peer cannot change map"),Room.allowed(2,LobbyRules::Map));
    Room.apply(9,Room.revision,LobbyRules::Ready,2);
    Room.apply(2,Room.revision,LobbyRules::Ready,2);
    rts::Faction Side{"Test","Test"};
    auto Game=std::make_unique<rts::Model>();
    TestTrue(TEXT("Valid opening"),Room.prepare(*Game,Side,Side));
    TestEqual(TEXT("Ready target"),FLobbyLayout(930,630).Hit(90,480),8);
    return true;
}
#endif
