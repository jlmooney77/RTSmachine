#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "RTSModel.h"
#include "RTSAuthorityLifecycle.h"
#include "RTSPlayerSessions.h"
#include "RTSLobby.h"
#include "RTSSnapshot.h"
#include "RTSMission.h"
#include "RTSCampaignDefinition.h"
#include "RTSClientView.h"
#include "RTSScript.h"
#include "RTSSelection.h"
#include "RTSCommandPanel.h"
#include "RTSPreferences.h"
#include "RTSCameraRig.h"
#include "Camera/PlayerCameraManager.h"
#include "RTSGamepad.h"
#include "RTSStrategyMenu.h"
#include "RTSSharedPlayback.h"
#include "RTSFaction.h"
#include "RTSMatch.generated.h"

USTRUCT()
struct FRTSLobbyView
{
    GENERATED_BODY()
    UPROPERTY() int32 Revision=0;
    UPROPERTY() int32 Permissions=0;
    UPROPERTY() FString Status;
    UPROPERTY() TArray<FString> Labels;
    UPROPERTY() FString West;
    UPROPERTY() FString East;
    UPROPERTY() bool bReady=false;
};

USTRUCT()
struct FRTSCampaignReport
{
    GENERATED_BODY()
    UPROPERTY() FString Mission;
    UPROPERTY() FString Title;
    UPROPERTY() FString Orders;
    UPROPERTY() FString Result;
    UPROPERTY() FString Summary;
    UPROPERTY() FString Rule;
    UPROPERTY() FString Next;
    UPROPERTY() FString CampaignState;
    UPROPERTY() TArray<FString> ChoiceIds;
    UPROPERTY() TArray<FString> ChoiceLabels;
    UPROPERTY() FString SelectedChoice;
    UPROPERTY() uint64 Tick=0;
};

USTRUCT()
struct FRTSMissionLine
{
    GENERATED_BODY()
    UPROPERTY() FString Id;
    UPROPERTY() FString Label;
    UPROPERTY() FString Detail;
    UPROPERTY() bool bMarker=false;
    UPROPERTY() FVector Position=FVector::ZeroVector;
    UPROPERTY() int32 Phase=-1;
};

USTRUCT()
struct FRTSMissionView
{
    GENERATED_BODY()
    UPROPERTY() FString MissionId;
    UPROPERTY() FString Status;
    UPROPERTY() TArray<FRTSMissionLine> Rows;
    UPROPERTY() TArray<FString> Variables;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSResource
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, Category="Economy")
    int32 Key=1;
    UPROPERTY(EditAnywhere, Category="Economy")
    FName Label=TEXT("Metal");
    UPROPERTY(EditAnywhere, Category="Economy")
    int32 Initial=500;
    UPROPERTY(EditAnywhere, Category="Economy")
    int32 Limit=2000;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSCost
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, Category="Economy")
    int32 ResourceKey=1;
    UPROPERTY(EditAnywhere, Category="Economy")
    int32 Amount=1;
};

namespace rts { struct SimulationState; class CommandHistory; class ReplayViewer; }

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSEntityDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="RTS")
    int32 Key = 1;
    UPROPERTY(EditAnywhere, Category="RTS|Economy")
    TArray<FRTSCost> Costs;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="1"))
    int32 MaxHealth = 100;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="0"))
    int32 CargoCapacity = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="0"))
    int32 GatherRate = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="0"))
    int32 DepositKey = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="0"))
    int32 InitialStock = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay")
    bool bStorage = false;
    UPROPERTY(EditAnywhere, Category="RTS|Construction", meta=(ClampMin="0"))
    int32 BuildWork = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Construction", meta=(ClampMin="0", Units="cm"))
    double FootprintHalfWidth = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="0"))
    int32 BuildRate = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="0"))
    int32 ProductKey = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Production", meta=(ClampMin="1"))
    int32 ProductionTicks = 40;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="0"))
    int32 Damage = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="0"))
    int32 CooldownTicks = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Gameplay", meta=(ClampMin="0"))
    double RangeCm = 0;
    virtual rts::Definition ToDefinition() const;
    UPROPERTY(EditAnywhere, Category="RTS|Selection")
    bool bSelectable=true;
    UPROPERTY(EditAnywhere, Category="RTS|Presentation")
    TSoftObjectPtr<UStaticMesh> VisualMesh;
    UPROPERTY(EditAnywhere, Category="RTS|Presentation", meta=(ClampMin="0.01", ClampMax="100"))
    double VisualScale=1.0;
    UPROPERTY(EditAnywhere, Category="RTS")
    int32 LifetimeTicks = 40;
    UPROPERTY(EditAnywhere, Category="RTS|Spatial")
    FVector SpawnPosition = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, Category="RTS|Spatial")
    bool bStationary = false;
    UPROPERTY(EditAnywhere, Category="RTS|Movement", meta=(ClampMin="0.01", Units="cm/s"))
    double SpeedCmPerSecond=500;
    UPROPERTY(EditAnywhere, Category="RTS|Spatial")
    bool bRestrictZ = false;
    UPROPERTY(EditAnywhere, Category="RTS|Spatial")
    double MinZ = 0;
    UPROPERTY(EditAnywhere, Category="RTS|Spatial")
    double MaxZ = 0;
};

USTRUCT(BlueprintType)
struct RTSCORERUNTIME_API FRTSBarrier
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, Category="Navigation")
    FVector2D Lower=FVector2D(-100,-100);
    UPROPERTY(EditAnywhere, Category="Navigation")
    FVector2D Upper=FVector2D(100,100);
};

UCLASS(BlueprintType)
class RTSCORERUNTIME_API URTSmachineDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="RTS")
    int32 Hertz = 20;
    // Zero keeps sandbox play. Two or more enables automatic match start.
    UPROPERTY(EditAnywhere, Category="RTS|Match", meta=(ClampMin="0"))
    int32 MatchPlayers=0;
    UPROPERTY(EditAnywhere, Category="RTS|Match", meta=(ClampMin="0"))
    int32 ObjectiveKey=0;
    UPROPERTY(EditAnywhere, Category="RTS|Economy")
    TArray<FRTSResource> Resources;
    UPROPERTY(EditAnywhere, Category="RTS|Movement")
    TArray<FRTSBarrier> BlockedAreas;
    UPROPERTY(EditAnywhere, Category="RTS|Movement", meta=(ClampMin="0", Units="cm"))
    double NavigationClearance=160;
    UPROPERTY(EditAnywhere, Category="RTS|Spatial")
    FVector WorldMin = FVector(-100000,-100000,-100000);
    UPROPERTY(EditAnywhere, Category="RTS|Spatial")
    FVector WorldMax = FVector(100000,100000,100000);
    UPROPERTY(EditAnywhere, Category="RTS")
    TArray<TObjectPtr<URTSEntityDefinition>> Types;
};

UCLASS()
class RTSCORERUNTIME_API ARTSCameraManager : public APlayerCameraManager
{
    GENERATED_BODY()
protected:
    virtual void UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime) override;
};

UCLASS()
class RTSCORERUNTIME_API ARTSCommander : public APlayerController
{
    GENERATED_BODY()
public:
    ARTSCommander();
    void InitLibraryExit();
    void CloseLibraryUI();
    void ConfirmLibraryExit();
    TSharedPtr<class SWidget> LibraryUI;
    bool bLibraryConfirm=false;
    bool bLibraryCursor=false;
    bool bLibraryPaused=false;
    bool bLibrarySmoke=false;
#if WITH_DEV_AUTOMATION_TESTS
    void RoomExitSmoke();
#endif
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UFUNCTION(Exec)
    void RTSMissionView();
    UFUNCTION(Client,Reliable)
    void ClientCampaignReport(const FRTSCampaignReport& Report);
    UFUNCTION(Exec)
    void RTSBriefing();
    UFUNCTION(Exec)
    void RTSDebrief();
    UFUNCTION(Exec)
    void RTSBeginMission();
    UFUNCTION(Exec)
    void RTSReportPanel();
    UFUNCTION(Exec)
    void RTSMissionPanel();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaTime) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UFUNCTION(Exec)
    void RTSNetCompare();
    UFUNCTION(Exec)
    void RTSNetOverlay();
    UFUNCTION(Exec)
    void RTSNetReset();
    UFUNCTION(Server, Reliable)
    void ServerCheckView(uint64 Tick,uint32 Digest);
    UFUNCTION(Server, Reliable)
    void ServerOrder(uint64 Sequence,uint8 Kind,const TArray<uint64>& Targets,FVector Goal,bool KeepAltitude,uint64 SourceId,uint8 Pattern=0);
    UFUNCTION(Client, Reliable)
    void ClientOrderResult(uint64 Sequence,const FString& Status);
    virtual void PostProcessInput(float DeltaTime, bool bGamePaused) override;
    UFUNCTION(Client, Reliable)
    void ClientReference(FVector Home,const FString& FactoryPrice,const FString& UnitPrice);
    UFUNCTION(Client, Reliable)
    void ClientCameraSetup(FVector Lower, FVector Upper, FVector Start, URTSmachineDefinition* Definition);
    UFUNCTION(Exec)
    void RTSCamera();
    UFUNCTION(Client,Reliable)
    void ClientOpeningCamera(const TArray<FRTSCinematicShot>& Shots,const FString& SequenceId,
                             const TArray<FRTSDialogueCue>& Lines,FGuid Token);
    UFUNCTION(Server,Reliable)
    void ServerPlaybackReady(FGuid Token);
    UFUNCTION(Server,Reliable)
    void ServerSkipVote(FGuid Token);
    UFUNCTION(Client,Reliable)
    void ClientPlaybackClock(FGuid Token,double Start,int32 Votes,int32 Total);
    UFUNCTION(Client,Reliable)
    void ClientPlaybackEnd(FGuid Token,uint8 Reason);
    UFUNCTION(Exec)
    void RTSCinematicSkip();
    UFUNCTION(Exec)
    void RTSSubtitles();
    UFUNCTION(Exec)
    void RTSDialogueStatus();
    UFUNCTION(Client,Reliable)
    void ClientEndOpening();
    UFUNCTION(Exec)
    void RTSCinematicPlay();
    UFUNCTION(Exec)
    void RTSSequencePreview(const FString& Id);
    UFUNCTION(Exec)
    void RTSCinematicCancel();
    UFUNCTION(Exec)
    void RTSCinematicStatus();
    UFUNCTION(Exec)
    void RTSCameraShot(double Seconds,double Yaw,double Pitch,double Distance,double Lens);
    UFUNCTION(Exec)
    void RTSCameraReturn();
    UFUNCTION(Exec)
    void RTSFocus(double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSResetCamera();
    UFUNCTION(Exec)
    void RTSSettings();
    UFUNCTION(Exec)
    void RTSSettingsPreset(const FString& Id);
    UFUNCTION(Exec)
    void RTSEdgeScroll();
    UFUNCTION(Exec)
    void RTSGrid();
    UFUNCTION(Exec)
    void RTSHelp();
    UFUNCTION(Exec)
    void RTSRun(const FString& Name);
    UFUNCTION(Exec)
    void RTSScripts();
    UFUNCTION(Exec)
    void RTSCancelScript();
    UFUNCTION(Exec)
    void RTSMove(double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSQueueMove(double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSStop();
    UFUNCTION(Exec)
    void RTSGather(int32 DepositId);
    UFUNCTION(Exec)
    void RTSAttack(int32 EnemyId);
    UFUNCTION(Exec)
    void RTSAbilities();
    UFUNCTION(Exec)
    void RTSVisibility(int32 EntityNumber);
    UFUNCTION(Exec)
    void RTSTreaty(int32 Offer);
    UFUNCTION(Exec)
    void RTSDiplomacy();
    UFUNCTION(Server,Reliable)
    void ServerTreaty(uint64 Sequence,int32 Offer);
    UFUNCTION(Exec)
    void RTSStatus(int32 EntityNumber);
    UFUNCTION(Exec)
    void RTSCast(const FString& Id,int32 TargetId);
    UFUNCTION(Exec)
    void RTSCancelCast();
    UFUNCTION(Server,Reliable)
    void ServerAbility(uint64 Sequence,uint64 Caster,const FString& Id,uint64 Target);
    UFUNCTION(Server,Reliable)
    void ServerAbilityStatus(uint64 Caster);
    UFUNCTION(Exec)
    void RTSCombat();
    UFUNCTION(Exec)
    void RTSSpawnEnemy(int32 TypeKey,double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSHarvest();
    UFUNCTION(Exec)
    void RTSDeliver(int32 DepotId);
    UFUNCTION(Exec)
    void RTSPreview(int32 Key,double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSBuild(int32 Key,double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSCancelBuild();
    UFUNCTION(Exec)
    void RTSSites();
    UFUNCTION(Exec)
    void RTSProduce();
    UFUNCTION(Exec)
    void RTSCancelProduction(int64 OrderId);
    UFUNCTION(Exec)
    void RTSProduction();
    UFUNCTION(Exec)
    void RTSRally(double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSClearRally();
    UFUNCTION(Server,Reliable)
    void ServerProduction(uint64 Sequence,uint64 Factory,uint8 Mode,uint64 OrderId,FVector Point);
    UFUNCTION(Server,Reliable)
    void ServerConstruction(uint64 Sequence,uint64 Worker,int32 Key,FVector Point,uint8 Mode);
    UFUNCTION(Client,Reliable)
    void ClientPlacement(uint64 Sequence,FVector Point,double HalfWidth,int32 ResultCode);
    UFUNCTION(Exec)
    void RTSRoutes();
    UFUNCTION(Exec)
    void RTSNavigation();
    UFUNCTION(Exec)
    void RTSSelection();
    UFUNCTION(Exec)
    void RTSSelect(int32 EntityNumber);
    UFUNCTION(Exec)
    void RTSAddSelection(int32 EntityNumber);
    UFUNCTION(Exec)
    void RTSFormation(const FString& Pattern);
    uint8 FormationChoice=0;
    UFUNCTION(Exec)
    void RTSClearSelection();
    UFUNCTION(Exec)
    void RTSSaveGroup(int32 Slot);
    UFUNCTION(Exec)
    void RTSRecallGroup(int32 Slot);
    UFUNCTION(Exec)
    void RTSFocusSelection();
    UFUNCTION(Exec)
    void RTSLabels();
    UFUNCTION(Exec)
    void RTSVisuals();
    UFUNCTION(Exec)
    void RTSAnimation(int32 EntityNumber);
    UFUNCTION(Exec)
    void RTSAnimations(int32 Enabled);
    UFUNCTION(Exec)
    void RTSEffects(int32 Enabled);
    UFUNCTION(Exec)
    void RTSEffectStats();
    UFUNCTION(Exec)
    void RTSAudio();
    UFUNCTION(Exec)
    void RTSVolume(const FString& Channel,int32 Percent);
    UFUNCTION(Exec)
    void RTSMute(const FString& Channel,int32 Muted);
    void ChangeMix(const FString& Channel,int32 Value,bool Mute);
    UFUNCTION(Exec)
    void RTSHUD();
    UFUNCTION(Exec)
    void RTSStats();
    UFUNCTION(Exec)
    void RTSVersion();
    UFUNCTION(Exec)
    void RTSMatchInfo();
    UFUNCTION(Exec)
    void RTSSessionInfo();
    UFUNCTION(Exec)
    void RTSLobby(const FString& Action);
    UFUNCTION(Server,Reliable)
    void ServerLobby(int32 Revision,int32 Action);
    UFUNCTION(Client,Reliable)
    void ClientLobby(const FRTSLobbyView& View);
    UFUNCTION(Client,Reliable)
    void ClientProfileChallenge(const FString& Challenge);
    UFUNCTION(Server,Reliable)
    void ServerProfileProof(const FString& Key,const FString& Signature);
    UFUNCTION(Client,Reliable)
    void ClientSessionReady(const FString& Binding,const FString& SeatName,int32 OwnerKey,bool bVerified,bool bReturning,uint64 OrderCursor,uint64 TradeCursor);
    virtual void ProcessEvent(UFunction* Function,void* Parms) override;
    UFUNCTION(Exec)
    void RTSSimulationInfo();
    UFUNCTION(Exec)
    void RTSStateHash();
    UFUNCTION(Exec)
    void RTSSnapshotCheck();
    UFUNCTION(Exec)
    void RTSHistoryStart();
    UFUNCTION(Exec)
    void RTSHistoryStop();
    UFUNCTION(Exec)
    void RTSHistory();
    UFUNCTION(Exec)
    void RTSHistoryVerify();
    UFUNCTION(Exec)
    void RTSHistorySave(const FString& Slot);
    UFUNCTION(Exec)
    void RTSHistoryVerifyFile(const FString& Slot);
    UFUNCTION(Exec)
    void RTSReplay();
    UFUNCTION(Exec)
    void RTSReplayOpen(const FString& Slot);
    UFUNCTION(Exec)
    void RTSReplayClose();
    UFUNCTION(Exec)
    void RTSReplayStatus();
    UFUNCTION(Exec)
    void RTSReplayPlay();
    UFUNCTION(Exec)
    void RTSReplayPause();
    UFUNCTION(Exec)
    void RTSReplaySeek(int64 TargetTick);
    UFUNCTION(Exec)
    void RTSReplayStep(int32 Direction);
    UFUNCTION(Exec)
    void RTSReplaySpeed(double Rate);
    virtual bool ProcessConsoleExec(const TCHAR* Cmd,FOutputDevice& Ar,UObject* Executor) override;
    UFUNCTION(Exec)
    void RTSSave(const FString& Slot);
    UFUNCTION(Exec)
    void RTSLoad(const FString& Slot);
    UFUNCTION(Exec)
    void RTSLoadBackup(const FString& Slot);
    UFUNCTION(Exec)
    void RTSSaves();
    UFUNCTION(Exec)
    void RTSQuickSave();
    UFUNCTION(Exec)
    void RTSQuickLoad();
    UFUNCTION(Exec)
    void RTSCompatibility(int32 SimulationVersion,int32 ProtocolVersion,int32 ContentVersion);
    UFUNCTION(Exec)
    void RTSStartMatch(int32 ObjectiveKey);
    UFUNCTION(Exec)
    void RTSOutcome();
    UFUNCTION(Exec)
    void RTSMissions();
    UFUNCTION(Exec)
    void RTSFactions();
    UFUNCTION(Exec)
    void RTSStrategies();
    UFUNCTION(Exec)
    void RTSGames();
    UFUNCTION(Exec)
    void RTSMap();
    UFUNCTION(Exec)
    void RTSTerrain(double X,double Y);
    UFUNCTION(Exec)
    void RTSPlayGame(const FString& GameId,const FString& EntryId);
    UFUNCTION(Exec)
    void RTSStrategyValidate(const FString& Id);
    UFUNCTION(Exec)
    void RTSTechTree();
    UFUNCTION(Exec)
    void RTSAttributes(int32 UnitKey);
    UFUNCTION(Exec)
    void RTSEnableUpgrade(const FString& Id);
    UFUNCTION(Exec)
    void RTSDisableUpgrade(const FString& Id);
    UFUNCTION(Server,Reliable)
    void ServerAttributes(int32 UnitKey);
    UFUNCTION(Exec)
    void RTSResearch(const FString& Id);
    UFUNCTION(Exec)
    void RTSCancelResearch();
    UFUNCTION(Server,Reliable)
    void ServerResearch(uint8 Mode,const FString& Id);
    UFUNCTION(Client,Reliable)
    void ClientTechTree(const FString& Line);
    UFUNCTION(Exec)
    void RTSFactionStatus();
    UFUNCTION(Exec)
    void RTSFactionInfo(const FString& Id);
    UFUNCTION(Exec)
    void RTSFactionValidate(const FString& Id);
    UFUNCTION(Exec)
    void RTSFactionUnits(const FString& Id);
    UFUNCTION(Exec)
    void RTSFactionBuildings(const FString& Id);
    UFUNCTION(Client,Reliable)
    void ClientFaction(const FString& Seat,const FString& Id,FLinearColor Accent);
    UFUNCTION(Exec)
    void RTSCampaigns();
    UFUNCTION(Exec)
    void RTSCampaignValidate(const FString& Id);
    UFUNCTION(Exec)
    void RTSCampaignLoad(const FString& Id);
    UFUNCTION(Exec)
    void RTSCampaignStart(const FString& Id);
    UFUNCTION(Exec)
    void RTSCampaignStatus();
    UFUNCTION(Exec)
    void RTSCampaignChoices();
    UFUNCTION(Exec)
    void RTSCampaignChoose(const FString& ChoiceId);
    UFUNCTION(Exec)
    void RTSCampaignNext();
    UFUNCTION(Exec)
    void RTSCampaignRetry();
    UFUNCTION(Exec)
    void RTSCampaignHistory();
    UFUNCTION(Exec)
    void RTSCampaignSave(const FString& Slot);
    UFUNCTION(Exec)
    void RTSCampaignResume(const FString& Slot);
    UFUNCTION(Exec)
    void RTSCampaignSaves();
    void TravelCampaign(bool Retry);
    UFUNCTION(Exec)
    void RTSCampaignMissions();
    UFUNCTION(Exec)
    void RTSCampaignAbort();
    UFUNCTION(Exec)
    void RTSMissionInfo();
    UFUNCTION(Exec)
    void RTSMissionStatus();
    UFUNCTION(Exec)
    void RTSMissionRoster();
    UFUNCTION(Exec)
    void RTSGroups();
    UFUNCTION(Exec)
    void RTSTriggers();
    UFUNCTION(Exec)
    void RTSTrigger(const FString& Id);
    UFUNCTION(Exec)
    void RTSRegions();
    UFUNCTION(Exec)
    void RTSRegion(const FString& Id);
    UFUNCTION(Exec)
    void RTSObjectives();
    UFUNCTION(Exec)
    void RTSObjective(const FString& Id);
    UFUNCTION(Exec)
    void RTSMissionValidate();
    UFUNCTION(Exec)
    void RTSVariables();
    UFUNCTION(Exec)
    void RTSVariable(const FString& Id);
    UFUNCTION(Exec)
    void RTSSetVariable(const FString& Id,const FString& Value);
    UFUNCTION(Exec)
    void RTSAddVariable(const FString& Id,const FString& Delta);
    UFUNCTION(Exec)
    void RTSTimers();
    UFUNCTION(Exec)
    void RTSTimer(const FString& Id);
    UFUNCTION(Exec)
    void RTSStartTimer(const FString& Id,int32 Ticks);
    UFUNCTION(Exec)
    void RTSStopTimer(const FString& Id);
    UFUNCTION(Exec)
    void RTSPauseTimer(const FString& Id);
    UFUNCTION(Exec)
    void RTSResumeTimer(const FString& Id);
    UFUNCTION(Exec)
    void RTSResetTimer(const FString& Id);
    UFUNCTION(Server,Reliable)
    void ServerMissionQuery(bool bTimers,const FString& Id);
    UFUNCTION(Client,Reliable)
    void ClientMissionReport(const TArray<FString>& Rows);
    UFUNCTION(Exec)
    void RTSResources();
    UFUNCTION(Exec)
    void RTSCost(int32 TypeKey);
    UFUNCTION(Exec)
    void RTSBuy(int32 TypeKey);
    UFUNCTION(Exec)
    void RTSConvert(int32 CommandId);
    UFUNCTION(Exec)
    void RTSRefund(int32 TypeKey);
    UFUNCTION(Server, Reliable)
    void ServerTrade(uint64 Sequence,int32 TypeKey,bool bRefund);
    UFUNCTION(Server, Reliable)
    void ServerQuote(int32 TypeKey);
    UFUNCTION(Client, Reliable)
    void ClientFunds(const FString& Balance,const FString& Notice);
    UFUNCTION(Client, Reliable)
    void ClientMissionNotice(const FString& Message);
    UFUNCTION(Exec)
    void RTSRules();
    UFUNCTION(Exec)
    void RTSOrders(int32 TypeKey);
    UFUNCTION(Exec)
    void RTSOrder(const FString& Id);
    UFUNCTION(Exec)
    void RTSOrderAt(const FString& Id,double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSOrderOn(const FString& Id,int32 TargetId);
    const class URTSEntityCatalog* OrderCatalog() const;
    void DispatchOrder(const FString& Id,FVector Point,int32 TargetId,bool AtPoint);
    UFUNCTION(Exec)
    void RTSType(int32 TypeKey);
    UFUNCTION(Exec)
    void RTSIntelligence();
    UFUNCTION(Exec)
    void RTSAIStatus();
    UFUNCTION(Exec)
    void RTSTerritory();
    UFUNCTION(Exec)
    void RTSNetStats();
    UFUNCTION(Exec)
    void RTSNetEntities();
    UFUNCTION(Exec)
    void RTSSpawn(int32 TypeKey);
    UFUNCTION(Exec)
    void RTSPause();
    UFUNCTION(Exec)
    void RTSResume();
    UFUNCTION(Exec)
    void RTSStep();
    UFUNCTION(Exec)
    void RTSRemove(int32 EntityNumber);
    UFUNCTION(Exec)
    void RTSHealth(int32 EntityNumber);
    UFUNCTION(Exec)
    void RTSDamage(int32 EntityNumber,int32 Amount);
    UFUNCTION(Exec)
    void RTSHeal(int32 EntityNumber,int32 Amount);
    UFUNCTION(Exec)
    void RTSSpawnAt(int32 TypeKey,double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSTeleport(int32 EntityNumber,double X,double Y,double Z);
    UFUNCTION(Exec)
    void RTSRotate(int32 EntityNumber,double Pitch,double Yaw,double Roll);
    UFUNCTION(Exec)
    void RTSPosition(int32 EntityNumber);
    UFUNCTION(Exec)
    void RTSBounds();
    UFUNCTION(Exec)
    void RTSNearby(double X,double Y,double Z,double Radius);
    UFUNCTION(Exec)
    void RTSNearby2D(double X,double Y,double Radius);
    UFUNCTION(Server, Reliable)
    void ServerRemove(int32 EntityNumber);
private:
    friend class ARTSSnapshotState;
    UPROPERTY(Replicated)
    FRTSNetSnapshot PrivateView;
    friend class ARTSCameraManager;
    friend class ARTSDebugHUD;
    friend class ARTSMatch;
    FString CampaignSeat;
    FRTSLobbyView LobbyView;
    int32 LobbyFocus=8;
    bool bObserveLobby=false;
    void LobbyInput();
    void ActivateLobby(int32 Action);
    FString ProfileChallenge,ProfileKey,SessionId,SessionSeat;
    int32 SessionOwner=-1;
    bool bSessionVerified=false,bReconnected=false,bRetiredSession=false;
    FTimerHandle ProofDeadline;
    FRTSCampaignReport MissionReport;
    int32 ChoiceIndex=0;
    TOptional<rts::CampaignRuntime> ResumeDecision;
    void PreviewDecision();
    void ResumeTarget(rts::CampaignRuntime Candidate);
    bool bReportOpen=false;
    bool bAwaitingStart=false;
    bool ReportInput();
    UPROPERTY(Transient)
    TObjectPtr<class UInputMappingContext> PadContext;
    UPROPERTY(Transient)
    TArray<TObjectPtr<class UInputAction>> PadActions;
    rts::pad::State Pad;
    FDelegateHandle PadDeviceHandle;
    rts::StrategyMenu StrategyMenu;
    TArray<FString> StrategyIds,StrategyPreview;
    FString StrategyError;
    bool bStrategyOpen=false;
    bool CanBrowseStrategies() const;
    void PreviewStrategy();
    void ActivateStrategy(int32 Action);
    bool StrategyInput();
    void InitPad();
    void ReleasePad();
    void ResetPad();
    bool ProcessPad(float Delta);
    void PadSettings(bool Save);
    void PadMenu(int Direction,bool Accept);
    TArray<FString> PadItems() const;
    FString PadLabel(int Index) const;
    void PadSelect(int Mode);
    const rts::Entity* PadUnit(uint64 Id) const;
    rts::pad::Intent PadIntent() const;
    bool PadCanTravel() const;
    int32 PadSmokeStep=0;
    double PadWait=0;
    int32 PadScenario=0;
    bool PadInjecting=false;
    void InjectPad(float Delta);
    void ChangeVariable(const FString& Id,const FString& Text,bool bAdd);
    void ChangeTimer(const FString& Id,rts::TimerAction Action,int32 Ticks=0);
    void RequestProduction(rts::Action Action,uint64 OrderId=0,FVector Point=FVector::ZeroVector);
    void RequestBuild(int32 Key,FVector Point,uint8 Mode);
    void PreviewAtCursor(const FVector2D& Cursor,int32 TypeKey);
    void ConfirmPlacement();
    uint64 PreviewRequest=0,PreviewWorker=0;
    int32 PreviewKey=0;
    FVector PreviewPoint=FVector::ZeroVector;
    double PreviewWidth=0;
    bool bPreviewValid=false;
    uint64 NextTrade=0;
    FString Funds;
    UPROPERTY(ReplicatedUsing=OnRep_MissionView)
    FRTSMissionView MissionView;
    UFUNCTION()
    void OnRep_MissionView();
    int32 MissionPage=0;
    FString MissionNotice;
    double MissionNoticeUntil=0;
    FString LocalFaction,LocalSeat;
    FLinearColor FactionAccent=FLinearColor::White;
    bool bReference=false;
    bool bPlacingFactory=false;
    FString BuildPrice,TrainPrice,Feedback;
    double FeedbackUntil=0;
    void NotifyPlayer(const FString& Message);
    bool ReferenceInput(const FVector2D& Cursor);
    void ReferenceAction(int32 Slot);
    void CheckReference();
    rts::Script ScriptState;
    bool bRunningScript=false;
    void PumpScript(bool AfterTick);
    rts::Selection Picked;
    rts::ClientView Remote;
    UPROPERTY(Transient)
    TObjectPtr<class ARTSVisuals> RemoteMeshes;
    UPROPERTY(Transient)
    TObjectPtr<URTSmachineDefinition> RemoteRules;
    uint64 LastDelivery=0,NextRequest=0,LastRequest=0;
    double NextCheck=0;
    int32 ViewPlayer=-1;
    bool bNetOverlay=false;
    const std::map<rts::Id,rts::Entity>& LocalEntities() const;
    class ARTSVisuals* LocalMeshes() const;
    void RefreshView(float DeltaTime);
    void ClearView();
    void CheckMultiplayer();
    void CheckOutcome();
    int32 SmokeStage=0;
    FVector2D PickStart{},PickEnd{};
    bool bPicking=false;
    bool bShowNavigation=true;
    void IssueOrder(rts::Action Action,FVector Goal,bool KeepAltitude,uint64 SourceId=0);
    void ScheduleMovementCheck();
    void OrderAtCursor(const FVector2D& Cursor,bool Append);
    const class URTSHUDDefinition* CommandProfile() const;
    rts::hud::Panel CommandPanel() const;
    bool DynamicHUD() const;
    int32 BuildType() const;
    FString ControlText(const rts::hud::Button& Button,bool Help=false) const;
    FString ControlBlock(const rts::hud::Button& Button) const;
    bool ActivatePanel(int32 Slot,bool Controller);
    int32 ResourceIndex=0;
    void CycleResources(int32 Direction);
    void InterfaceSmoke();
    rts::hud::Panel PaintedPanel;
    uint64 PanelTarget=0,PanelWorker=0;
    rts::hud::Action PanelTool=rts::hud::Action::None;
    rts::SelectionIds ToolSelection;
    bool TacticalInput(const FVector2D& Cursor,bool Left,bool Right);
    FVector TacticalPing=FVector::ZeroVector;
    double TacticalUntil=0;
    bool PanelInput(const FVector2D& Cursor,bool Left,bool Right);
    void PanelPoint(const FVector2D& Cursor,rts::hud::Action Tool);
    void PanelSmoke();
    int32 PanelStep=0;
    FString LastSmokeMarker;
    double PatrolSampleTime=0;
    TArray<double> PatrolIntervals;
    void SelectionInput(bool Inside,const FVector2D& Cursor);
    void CommitPick(const FVector2D& Start,const FVector2D& End,bool Shift,bool SameType);
    bool CanSelect(const rts::Entity& E) const;
    void ScheduleSelectionCheck();
    rts::CameraRig Rig;
    FGuid PlaybackToken;
    double PlaybackStart=-1,PlaybackElapsed=0,PlaybackDuration=0,PlaybackWait=0;
    int32 PlaybackVotes=0,PlaybackTotal=0;
    bool bVoted=false;
    FString PlaybackPrompt() const;
    void PlayOpening();
    void TickSharedCamera(float DeltaTime);
    void ResetSharedCamera();
    rts::CameraOverride Cinematic;
    rts::CameraSequence OpeningSequence;
    FString OpeningAsset;
    rts::DialogueTrack OpeningDialogue;
    double DialogueTime=0;
    int32 DialogueIndex=INDEX_NONE;
    bool bDialoguePlaying=false;
    rts::prefs::Values Preferences,SettingsDraft;
    int32 SettingsRow=0;
    bool bSettingsOpen=false;
    void LoadPreferences();
    void SavePreferences();
    bool SettingsInput();
    void SettingsAction(int32 Row,int32 Direction);
    bool ReadPreset(const FString& Id,rts::prefs::Values& Result);
    bool CompactHUD(bool Authored) const { return Preferences.compact(Authored); }
    bool HighContrast() const { return Preferences.data[rts::prefs::Contrast]!=0; }
    void UpdateDialogue(double Seconds);
    void ClearDialogue();
    UPROPERTY(Transient)
    TObjectPtr<class ALevelSequenceActor> SequenceActor;
    UPROPERTY(Transient)
    TObjectPtr<class ACameraActor> SequenceCamera;
    double SequenceTimeout=0;
    FVector SequenceStart=FVector::ZeroVector;
    bool bSequenceMoved=false;
    bool PlaySequence(const FString& Id);
    void TickSequence(float DeltaTime);
    void ReleaseSequence();
    void StartCinematic(const rts::CameraSequence& Shots);
    void StopCinematic(rts::CameraState Reason);
    void TickCinematic(float DeltaTime);
    void RestoreCamera(bool Visible);
    rts::Vector3 HomePoint{};
    FVector2D LastCursor{};
    bool bDraggingView=false;
    bool bShowLabels=true;
    void ChangeHealth(int32 EntityNumber,int32 Amount,bool bHealing);
    class ARTSMatch* Diagnostics();
    class ARTSMatch* SaveContext();
    TSharedPtr<rts::ReplayViewer> ViewerSession;
    UPROPERTY(Transient)
    TObjectPtr<class ARTSVisuals> ReplayMeshes;
    TSet<uint64> ReplayIds;
    rts::CameraRig LiveRig;
    bool bScrubbingReplay=false;
    void OpenViewer(const FString* Slot);
    void SyncViewer();
    void TickViewer(float Delta);
    bool ViewerInput();
    void VerifyHistory(const FString* Slot);
    void SaveMatch(const FString& Slot);
    void LoadMatch(const FString& Slot,bool Backup);
    void CaptureState(const ARTSMatch& Match,rts::SimulationState& Output);
    void SubmitSpatial(rts::Command Cmd);
    void SpatialMessage(const FString& Line);
    void QueryNearby(rts::Vector3 Center,double Radius,rts::DistanceMode Mode);
};

UCLASS()
class RTSCORERUNTIME_API ARTSDebugHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    bool SawBuild=false,SawQueue=false,SawFinal=false;
    void DrawStrategies(const ARTSCommander& PC);
    void DrawPad(const ARTSCommander& PC);
    void DrawSimulation();
    void DrawSettings(ARTSCommander& PC);
    void DrawTacticalMap(ARTSCommander& PC,const class URTSHUDDefinition& Profile);
    void DrawCommandPanel(ARTSCommander& PC,const class URTSHUDDefinition& Profile);
    void DrawLobby(const ARTSCommander& PC);
    void DrawReplay(const ARTSCommander& PC);
    void DrawMission(const ARTSCommander& PC);
    void DrawReference(const ARTSCommander& PC,int32 LocalId);
    void DrawNavigation(const ARTSCommander& PC,const class ARTSMatch& Match);
    void DrawSelection(const ARTSCommander& PC);
    void DrawReport(const ARTSCommander& PC);
    void DrawSubtitle(const ARTSCommander& PC);
    void DrawCameraGrid(const ARTSCommander& PC);
};

UCLASS()
class RTSCORERUNTIME_API ARTSMatch : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARTSMatch();
    virtual void StartPlay() override;
    virtual void InitGameState() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,
        FString& ErrorMessage) override;
    virtual APlayerController* Login(UPlayer* NewPlayer,ENetRole InRemoteRole,const FString& Portal,
        const FString& Options,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage) override;
    virtual void Logout(AController* Exiting) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void HandleSeamlessTravelPlayer(AController*& Controller) override;
    virtual void Tick(float DeltaSeconds) override;
    void RequestRemoval(ARTSCommander* Caller, int32 Number);
private:
    UPROPERTY(EditDefaultsOnly, Category="RTS")
    TObjectPtr<URTSmachineDefinition> Rules;
    friend class ARTSCommander;
    friend class ARTSDebugHUD;
    UPROPERTY(Transient)
    TObjectPtr<class ARTSVisuals> Presenter;
    bool ConfigureEconomy();
    TMap<int32,FString> ResourceNames;
    FString BalanceFor(int32 Player);
    void PublishEvents();
    uint64 LastAutoTick=0,AutoInterval=0;
    void CheckAutoSave();
    FString Summary() const;
    TArray<FString> Recent;
    bool bPanelVisible = true;
    TSet<int32> Unselectable;
    TWeakObjectPtr<ARTSCommander> ScriptOwner;
    TSharedPtr<struct FRTSPerformance> Performance;
    rts::Model Simulation;
    FGuid RuntimeMatchId;
    rts::Participants RuntimePlayers;
    bool AssignOwner(APlayerController* Controller);
    bool bProfilesRequired=false;
    rts::PlayerSessions PlayerSessions;
    bool ConfigureProfiles();
    void AdmitPlayer(APlayerController* Controller);
    void FinishAdmission(APlayerController* Controller);
    void RejectProfile(ARTSCommander* PC);
    void RestoreParticipant(ARTSCommander* PC,int32 Id);
    void BeginProfile(ARTSCommander* PC);
    bool BindProfile(ARTSCommander* PC,const FString& Key);
    // Unreal can still call PostLogin and Tick after InitGame reports an error.
    FString DeploymentStopFile;
    double NextDeploymentCheck=0;
    FString RegistryRequirement;
    rts::AuthorityLifecycle MatchLifecycle;
    void ConfigureAuthority(const FString& Options,FString& ErrorMessage);
    rts::MissionRuntime Mission;
    rts::CampaignRuntime PendingCampaign;
    bool bCampaignWorld=false;
    bool bCheckpointTravel=false;
    FGuid SharedToken;
    rts::SharedPlayback Shared;
    TArray<TWeakObjectPtr<ARTSCommander>> Viewers;
    void StartShared(const rts::OpeningCamera& Opening);
    void TickShared();
    void FinishShared(rts::CameraState Reason);
    void SendClock();
    double CampaignAdvanceDelay=-1;
    FString BeginCampaignTravel(bool Retry);
    bool ApplyCampaignGrants(rts::MissionDefinition& Input,FString& ErrorMessage);
    bool PrepareCampaign(const FString& Id,rts::MissionDefinition& Input,FString& ErrorMessage);
    void PublishCampaign();
    void PublishDebriefs(const rts::CampaignRuntime& Run);
    void SendBriefing(ARTSCommander& PC);
    void CaptureCampaignOutcome();
    void AdvanceMissionState();
    TWeakObjectPtr<ARTSCommander> ReplayOwner;
    TSharedPtr<rts::CommandHistory> InputHistory;
    void BeforeHistoryTick();
    void FinishSimulationTick();
    float ViewDelay=0;
    void RefreshMissionViews();
    bool ReadMissionOptions(const FString& Options,rts::MissionDefinition& Input,FString& ErrorMessage);
    bool ConfigureMission(const rts::MissionDefinition& Input,FString& ErrorMessage);
    void JoinRoster(APlayerController* Controller,int32 Player);
    void SetupCommandPanel(APlayerController* Controller,FVector Home);
    FString MissionMap() const;
    FString MatchMapKey() const;
    UPROPERTY(Transient)
    TObjectPtr<class URTSMapDefinition> ActiveLayout;
    FVector SeatCamera(int32 Index) const;
    FVector CameraHome=FVector::ZeroVector;
    bool bReference=false,bPractice=false;
    struct FactionSeat {
        rts::Faction Data;
        FLinearColor Accent=FLinearColor::White;
    };
    TArray<FactionSeat> FactionSeats;
    TArray<FactionSeat> LobbyFactions;
    bool bLobby=false;
    rts::Lobby Lobby;
    bool InLobby() const { return bLobby && !Lobby.started; }
    void BroadcastLobby();
    bool LaunchLobby();
    void LobbyRequest(ARTSCommander* PC,int32 Revision,int32 Action);
    rts::TeamRules TeamRules;
    rts::AIProfile EastAI;
    rts::GameModeRules VictoryRules;
    rts::SightRules SightRules;
    rts::Intelligence IntelRules;
    std::vector<rts::TerritorySpec> TerritoryRules;
    uint64 PublishedTerritory=0;
    uint64 PublishedSight=0;
    std::map<rts::Id,rts::Entity> LocalSight;
    bool ConfigureFactions(const FString& Options,FString& Error);
    bool OpenReferenceSeat(int32 Index,int32 Player,ARTSCommander* PC);
    int32 FirstOwner=-1;
    void JoinReference(APlayerController* Controller,int32 Player);
    int32 NativeJoinIndex = 0;
    int32 Starter = 1;
};
