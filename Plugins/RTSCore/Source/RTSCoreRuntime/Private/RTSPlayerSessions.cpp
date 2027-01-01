#include "RTSPlayerSessions.h"
#include "RTSPackageProfile.h"
#include "RTSMatch.h"
#include "RTSReference.h"
#include "Engine/World.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "TimerManager.h"
THIRD_PARTY_INCLUDES_START
// The OpenSSL UI typedef collides with Unreal's global UI namespace.
#define UI RTSOpenSSLUI
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#undef UI
THIRD_PARTY_INCLUDES_END

namespace
{
FString ProfilePath(const TCHAR* Name)
{
    return RTSPackage::Saved()/TEXT("Identity")/Name;
}

bool ProfileSign(const TArray<uint8>& Seed,const FString& Challenge,FString& Key,FString& Proof)
{
    if (Seed.Num()!=32 || Challenge.Len()!=64) return false;
    EVP_PKEY* Pair=EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,Seed.GetData(),32);
    EVP_MD_CTX* Ctx=EVP_MD_CTX_new();
    uint8 PublicBytes[32],Signature[64];
    size_t KeySize=32,SignatureSize=64;
    FTCHARToUTF8 Data(*(TEXT("RTSmachine/seat/v1/")+Challenge));
    const bool Ok=Pair && Ctx && EVP_PKEY_get_raw_public_key(Pair,PublicBytes,&KeySize)==1 && KeySize==32 &&
        EVP_DigestSignInit(Ctx,nullptr,nullptr,nullptr,Pair)==1 &&
        EVP_DigestSign(Ctx,Signature,&SignatureSize,reinterpret_cast<const uint8*>(Data.Get()),Data.Length())==1 &&
        SignatureSize==64;
    EVP_MD_CTX_free(Ctx);
    EVP_PKEY_free(Pair);
    if (Ok)
    {
        Key=BytesToHex(PublicBytes,32);
        Proof=BytesToHex(Signature,64);
    }
    return Ok;
}

bool ProfileVerify(const FString& Key,const FString& Challenge,const FString& Proof)
{
    if (Key.Len()!=64 || Proof.Len()!=128 || Challenge.Len()!=64) return false;
    for (TCHAR Ch:Key+Proof) if (!FChar::IsHexDigit(Ch)) return false;
    uint8 PublicBytes[32],Signature[64];
    HexToBytes(Key,PublicBytes);
    HexToBytes(Proof,Signature);
    EVP_PKEY* Pair=EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519,nullptr,PublicBytes,32);
    EVP_MD_CTX* Ctx=EVP_MD_CTX_new();
    FTCHARToUTF8 Data(*(TEXT("RTSmachine/seat/v1/")+Challenge));
    const bool Ok=Pair && Ctx && EVP_DigestVerifyInit(Ctx,nullptr,nullptr,nullptr,Pair)==1 &&
        EVP_DigestVerify(Ctx,Signature,64,reinterpret_cast<const uint8*>(Data.Get()),Data.Length())==1;
    EVP_MD_CTX_free(Ctx);
    EVP_PKEY_free(Pair);
    return Ok;
}

bool ReadProfile(const FString& Challenge,FString& Key,FString& Proof,bool Create=false)
{
    const FString Path=ProfilePath(TEXT("profile.key"));
    TArray<uint8> Seed;
    auto& Files=IFileManager::Get();
    if (Create && !Files.FileExists(*Path))
    {
        Files.MakeDirectory(*FPaths::GetPath(Path),true);
        Seed.SetNumUninitialized(32);
        if (RAND_bytes(Seed.GetData(),32)!=1 ||
            !FFileHelper::SaveArrayToFile(Seed,*Path,&Files,FILEWRITE_NoReplaceExisting)) return false;
    }
    else if (Files.FileSize(*Path)!=32 || !FFileHelper::LoadFileToArray(Seed,*Path)) return false;
    const bool Signed=ProfileSign(Seed,Challenge,Key,Proof);
    OPENSSL_cleanse(Seed.GetData(),Seed.Num());
    if (!Signed) return false;
    return !Create || FFileHelper::SaveStringToFile(Key+LINE_TERMINATOR,*ProfilePath(TEXT("profile.pub")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
}

bool ARTSMatch::ConfigureProfiles()
{
    bProfilesRequired=FParse::Param(FCommandLine::Get(),TEXT("RTSProfiles"));
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateProfile")))
    {
        FString Key,Proof;
        if (!ReadProfile(FString::ChrN(64,'0'),Key,Proof,true)) return false;
        UE_LOG(LogTemp,Display,TEXT("RTS profile public key exported"));
    }
    if (!bProfilesRequired) return true;
    // Campaign travel needs a new, independently authenticated reservation.
    if (bCampaignWorld || (Mission.active() && Mission.definition().schema!=2)) return false;
    TArray<FString> Lines;
    const FString Path=ProfilePath(TEXT("roster.txt"));
    const int64 Size=IFileManager::Get().FileSize(*Path);
    if (Size<=0 || Size>8192 || !FFileHelper::LoadFileToStringArray(Lines,*Path)) return false;
    std::vector<std::string> Keys,Seats;
    for (auto& Line:Lines)
    {
        Line.TrimStartAndEndInline();
        if (!Line.IsEmpty()) Keys.emplace_back(TCHAR_TO_UTF8(*Line.ToUpper()));
    }
    if (Mission.active())
    {
        for (const auto& Slot:Mission.definition().slots)
            if (!Slot.passive) Seats.push_back(Slot.id);
    }
    else if (bReference)
    {
        Seats.push_back("West");
        if (!bPractice && !EastAI.enabled()) Seats.push_back("East");
    }
    else for (size_t I=1;I<=Keys.size();++I) Seats.push_back("Sandbox"+std::to_string(I));
    if (!PlayerSessions.configure(Keys,Seats)) return false;
    for (size_t I=0;I<Keys.size();++I) RuntimePlayers.allocate();
    UE_LOG(LogTemp,Display,TEXT("RTS reserved profiles=%d"),int32(Keys.size()));
    return true;
}

void ARTSMatch::BeginProfile(ARTSCommander* PC)
{
    uint8 Nonce[32];
    if (RAND_bytes(Nonce,32)!=1) return RejectProfile(PC);
    PC->ProfileChallenge=BytesToHex(Nonce,32);
    GetWorldTimerManager().SetTimer(PC->ProofDeadline,FTimerDelegate::CreateWeakLambda(PC,[this,PC]()
    {
        if (!PC->ProfileChallenge.IsEmpty()) RejectProfile(PC);
    }),20.f,false);
    PC->ClientProfileChallenge(PC->ProfileChallenge);
}

void ARTSCommander::ClientProfileChallenge_Implementation(const FString& Challenge)
{
    FString Key,Signature;
    if (HasAuthority() || FParse::Param(FCommandLine::Get(),TEXT("RTSUseProfile")))
        ReadProfile(Challenge,Key,Signature);
    ServerProfileProof(Key,Signature);
}

void ARTSCommander::ProcessEvent(UFunction* Function,void* Parms)
{
    // While admission is pending, allow only the proof among our server RPCs.
    if ((bRetiredSession || !ProfileChallenge.IsEmpty()) && Function->HasAnyFunctionFlags(FUNC_NetServer) &&
        Function->GetOuterUClass()==StaticClass() &&
        (bRetiredSession || Function->GetFName()!=GET_FUNCTION_NAME_CHECKED(ARTSCommander,ServerProfileProof))) return;
    if (Function->HasAnyFunctionFlags(FUNC_NetServer) && Function->GetOuterUClass()==StaticClass() &&
        Function->GetFName()!=GET_FUNCTION_NAME_CHECKED(ARTSCommander,ServerProfileProof) &&
        Function->GetFName()!=GET_FUNCTION_NAME_CHECKED(ARTSCommander,ServerLobby))
    {
        auto* Match=GetWorld() ? GetWorld()->GetAuthGameMode<ARTSMatch>() : nullptr;
        if (Match && Match->InLobby()) return;
    }
    Super::ProcessEvent(Function,Parms);
}

void ARTSCommander::ServerProfileProof_Implementation(const FString& Key,const FString& Signature)
{
    ARTSMatch* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    if (!Match || ProfileChallenge.IsEmpty()) return;
    GetWorldTimerManager().ClearTimer(ProofDeadline);
    if (Key.Len()!=64 || !Match->PlayerSessions.lookup(TCHAR_TO_UTF8(*Key)) ||
        !ProfileVerify(Key,ProfileChallenge,Signature) || !Match->BindProfile(this,Key))
        return Match->RejectProfile(this);
    ProfileChallenge.Reset();
    Match->FinishAdmission(this);
}

bool ARTSMatch::BindProfile(ARTSCommander* PC,const FString& Key)
{
    auto* PS=PC->GetPlayerState<APlayerState>();
    if (!PS || !bProfilesRequired || !MatchLifecycle.ready()) return false;
    const FString Binding=FGuid::NewGuid().ToString();
    const std::string Profile=TCHAR_TO_UTF8(*Key);
    const auto* Previous=PlayerSessions.lookup(Profile);
    if (!Previous || Previous->connected) return false;
    const bool Returning=!Previous->session.empty();
    if (!Returning && (Simulation.outcome().started || Simulation.outcome().ended)) return false;
    const auto* Entry=Returning ?
        PlayerSessions.reconnectVerified(Profile,TCHAR_TO_UTF8(*Binding),RuntimePlayers) :
        PlayerSessions.bindVerified(Profile,TCHAR_TO_UTF8(*Binding));
    if (!Entry) return false;
    PC->bReconnected=Returning;
    PC->LastRequest=Entry->lastRequest;
    PC->ProfileKey=Key;
    PC->SessionId=Binding;
    PS->SetPlayerId(Entry->owner);
    PS->ForceNetUpdate();
    return true;
}

void ARTSMatch::RejectProfile(ARTSCommander* PC)
{
    GetWorldTimerManager().ClearTimer(PC->ProofDeadline);
    UE_LOG(LogTemp,Warning,TEXT("RTS profile admission denied"));
    if (PC->IsLocalController())
    {
        MatchLifecycle.fail(Simulation);
        UE_LOG(LogTemp,Warning,TEXT("RTS authority lifecycle=failed reason=profile"));
        PC->ClientMessage(TEXT("RTS profile admission denied. Check the local key and server roster."));
        return;
    }
    if (!GameSession || !GameSession->KickPlayer(PC,FText::FromString(TEXT("RTS profile admission denied"))))
        PC->Destroy();
}

void ARTSMatch::RestoreParticipant(ARTSCommander* PC,int32 Id)
{
    // Restore presentation only. The authority continues executing orders,
    // tracking visibility and maintaining balances while the player is away.
    const auto& B=Simulation.bounds();
    FVector Home=SeatCamera(Id-1);
    if (Mission.active())
    {
        const auto& Slots=Mission.definition().slots;
        for (size_t I=0;I<Slots.size();++I)
            if (Mission.owner(I)==Id)
            {
                const auto& Camera=Slots[I].camera;
                Home=FVector(Camera.x,Camera.y,Camera.z);
                break;
            }
    }
    PC->ClientCameraSetup(FVector(B.lower.x,B.lower.y,B.lower.z),
        FVector(B.upper.x,B.upper.y,B.upper.z),Home,Rules);
    if (bReference)
    {
        const int32 Side=RuntimePlayers.seatFor(Id)=="West" ? 0 : 1;
        SetupCommandPanel(PC,FVector(20,Side==0 ? -rts::baseY : rts::baseY,0));
        if (FactionSeats.IsValidIndex(Side))
        {
            const auto& Seat=FactionSeats[Side];
            PC->ClientFaction(Side==0 ? TEXT("West") : TEXT("East"),
                UTF8_TO_TCHAR(Seat.Data.id.c_str()),Seat.Accent);
        }
    }
    else if (Mission.active() && !Rules && Mission.definition().headquartersMatch)
        SetupCommandPanel(PC,Home);
    if (Simulation.economy().find(Id)) PC->ClientFunds(BalanceFor(Id),TEXT("Account restored"));
    if (SightRules.mobile) PC->PrivateView.ProjectFor(Simulation,Id,IntelRules,{},true);
    PC->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("RTS session restored owner=%d tick=%llu lastOrder=%llu"),Id,Simulation.time(),PC->LastRequest);
}

void ARTSMatch::FinishAdmission(APlayerController* Controller)
{
    auto* PC=Cast<ARTSCommander>(Controller);
    const auto* PS=Controller->GetPlayerState<APlayerState>();
    if (InLobby())
    {
        if (!PC || !PS) { Controller->Destroy(); return; }
        const int32 OwnerKey=PS->GetPlayerId();
        if (!Lobby.join(OwnerKey,PC->bObserveLobby))
        {
            if (!GameSession || !GameSession->KickPlayer(PC,FText::FromString(TEXT("Lobby full")))) PC->Destroy();
            return;
        }
        if (bProfilesRequired)
            RuntimePlayers.assign(OwnerKey,OwnerKey==1 ? "West" : "East");
        BroadcastLobby();
        return;
    }
    if (bProfilesRequired && PC && PS && PC->bReconnected)
        RestoreParticipant(PC,PS->GetPlayerId());
    else AdmitPlayer(Controller);
    if (Mission.active() && Mission.definition().schema==2) RefreshMissionViews();
    if (!PC || !PS) return;
    const int32 Id=PS->GetPlayerId();
    const auto& Seat=RuntimePlayers.seatFor(Id);
    if (bProfilesRequired)
    {
        const auto* Entry=PlayerSessions.lookup(TCHAR_TO_UTF8(*PC->ProfileKey));
        if (!Entry || Entry->seat!=Seat) return RejectProfile(PC);
    }
    UE_LOG(LogTemp,Display,TEXT("RTS session admitted owner=%d seat=%s verified=%d"),Id,UTF8_TO_TCHAR(Seat.c_str()),bProfilesRequired?1:0);
    const auto* Account=Simulation.economy().find(Id);
    PC->ClientSessionReady(PC->SessionId,UTF8_TO_TCHAR(Seat.c_str()),Id,bProfilesRequired,
        PC->bReconnected,PC->LastRequest,Account ? Account->lastRequest : 0);
}

void ARTSCommander::ClientSessionReady_Implementation(const FString& Binding,const FString& SeatName,int32 OwnerKey,bool bVerified,
    bool bReturning,uint64 OrderCursor,uint64 TradeCursor)
{
    bReconnected=bReturning;
    if (bReturning)
    {
        NextRequest=OrderCursor;
        NextTrade=TradeCursor;
    }
    SessionId=Binding;
    SessionSeat=SeatName;
    SessionOwner=OwnerKey;
    bSessionVerified=bVerified;
    RTSSessionInfo();
}

void ARTSCommander::RTSSessionInfo()
{
    if (SessionId.IsEmpty()) return SpatialMessage(TEXT("RTS session pending"));
    SpatialMessage(FString::Printf(TEXT("RTS session %s owner=%d seat=%s id=%s rejoined=%d"),
        bSessionVerified?TEXT("verified"):TEXT("guest"),SessionOwner,*SessionSeat,*SessionId,bReconnected?1:0));
}

void ARTSMatch::Logout(AController* Exiting)
{
    if (auto* PC=Cast<ARTSCommander>(Exiting))
    {
        GetWorldTimerManager().ClearTimer(PC->ProofDeadline);
        PC->bRetiredSession=true;
        if (InLobby())
        {
            if (auto* PS=PC->GetPlayerState<APlayerState>()) Lobby.leave(PS->GetPlayerId());
            BroadcastLobby();
        }
        if (PlayerSessions.disconnect(TCHAR_TO_UTF8(*PC->ProfileKey),TCHAR_TO_UTF8(*PC->SessionId),PC->LastRequest))
            UE_LOG(LogTemp,Display,TEXT("RTS session disconnected reservation retained"));
    }
    Super::Logout(Exiting);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSReconnectionTest,"RTS.Foundation.Reconnection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSReconnectionTest::RunTest(const FString&)
{
    rts::PlayerSessions Sessions;
    rts::Participants Owners;
    const std::string Key(64,'1');
    if (!Sessions.configure({Key},{"West"}) || !Sessions.bindVerified(Key,"first") ||
        !Owners.assign(1,"West")) return false;
    TestNull(TEXT("Reject concurrent login"),Sessions.reconnectVerified(Key,"second",Owners));
    TestTrue(TEXT("Detach"),Sessions.disconnect(Key,"first",12));
    const auto* Seat=Sessions.reconnectVerified(Key,"second",Owners);
    TestTrue(TEXT("Keep owner and order cursor"),Seat && Seat->owner==1 && Seat->lastRequest==12);
    TestFalse(TEXT("Stale disconnect"),Sessions.disconnect(Key,"first",99));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSPlayerSessionTest,"RTS.Foundation.PlayerSessions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSPlayerSessionTest::RunTest(const FString&)
{
    TArray<uint8> Seed;
    Seed.Init(3,32);
    FString Key,Proof,Other,Unused;
    const FString Challenge=FString::ChrN(64,'A');
    if (!ProfileSign(Seed,Challenge,Key,Proof)) return false;
    Seed[0]=4;
    if (!ProfileSign(Seed,Challenge,Other,Unused)) return false;
    TestTrue(TEXT("Enrolled key"),ProfileVerify(Key,Challenge,Proof));
    TestFalse(TEXT("Wrong key"),ProfileVerify(Other,Challenge,Proof));
    TestFalse(TEXT("Different challenge"),ProfileVerify(Key,FString::ChrN(64,'B'),Proof));
    TestFalse(TEXT("Malformed proof"),ProfileVerify(Key,Challenge,Proof.Left(127)));
    TestFalse(TEXT("Invalid hex"),ProfileVerify(Key,Challenge,Proof.Left(127)+TEXT("!")));
    return true;
}
#endif
