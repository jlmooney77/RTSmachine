#pragma once
#include "CoreMinimal.h"
#include "Algo/BinarySearch.h"
#include "GameFramework/GameStateBase.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "RTSIntelligence.h"
#include "RTSSnapshot.generated.h"

USTRUCT()
struct FRTSNetLane
{
    GENERATED_BODY()
    UPROPERTY() FVector2D Lower=FVector2D::ZeroVector;
    UPROPERTY() FVector2D Upper=FVector2D::ZeroVector;
    UPROPERTY() int32 Height=0;
};

USTRUCT()
struct FRTSNetTerritory
{
    GENERATED_BODY()
    UPROPERTY() FString Name;
    UPROPERTY() FVector Lower=FVector::ZeroVector;
    UPROPERTY() FVector Upper=FVector::ZeroVector;
    UPROPERTY() int32 Holder=-1;
    UPROPERTY() int32 Claimant=-1;
    UPROPERTY() int32 Progress=0;
    UPROPERTY() int32 Required=0;
    UPROPERTY() bool bContested=false;
    UPROPERTY() int32 Resource=0;
    UPROPERTY() int32 Amount=0;
    UPROPERTY() int32 Period=0;
};

USTRUCT()
struct FRTSNetStatus
{
    GENERATED_BODY()
    UPROPERTY() FString Id;
    UPROPERTY() int32 Stacks=0;
    UPROPERTY() uint64 Expires=0;
    UPROPERTY() int32 SpeedPercent=0;
    UPROPERTY() int32 Protection=0;
    UPROPERTY() bool bHarmful=false;
};

USTRUCT()
struct FRTSLastContact
{
    GENERATED_BODY()
    UPROPERTY() uint64 Id=0;
    UPROPERTY() uint64 Seen=0;
    UPROPERTY() int32 Key=0;
    UPROPERTY() FVector Point=FVector::ZeroVector;
};

USTRUCT()
struct FRTSNetSight
{
    GENERATED_BODY()
    UPROPERTY() int32 Viewer=-1;
    UPROPERTY() TArray<uint64> Live;
    UPROPERTY() TArray<FRTSLastContact> Memory;
    UPROPERTY() TArray<uint8> Ground;
    bool Has(uint64 Id) const { return Algo::BinarySearch(Live,Id)!=INDEX_NONE; }
};

USTRUCT()
struct FRTSNetEntity : public FFastArraySerializerItem
{
    GENERATED_BODY()

    // ID zero is reserved for the snapshot header, including an empty world.
    UPROPERTY() uint64 EntityId=0;
    UPROPERTY() uint64 ChangedAt=0;
    // Populated only on the header. Player IDs are sorted by the authority.
    UPROPERTY() uint64 StartedAt=0;
    UPROPERTY() uint64 EndedAt=0;
    UPROPERTY() int32 ObjectiveKey=0;
    UPROPERTY() int32 WinnerId=-1;
    UPROPERTY() int32 CoWinnerId=-1;
    UPROPERTY() FString DiplomacyText;
    UPROPERTY() TArray<FRTSNetTerritory> Territories;
    UPROPERTY() TArray<FRTSNetLane> Lanes;
    UPROPERTY() int32 AirType=0;
    UPROPERTY() int32 FlightHeight=0;
    UPROPERTY() FString ComputerName;
    UPROPERTY() FString ModeName;
    UPROPERTY() FString ModeGoal;
    UPROPERTY() int32 HoldPlayer=-1;
    UPROPERTY() int32 HoldProgress=0;
    UPROPERTY() int32 HoldRequired=0;
    UPROPERTY() FString FormationName;
    UPROPERTY() int32 SlotSpacing=0;
    UPROPERTY() TArray<FRTSNetSight> Sight;
    UPROPERTY() FString OutcomeRule;
    UPROPERTY() TArray<int32> Participants;
    UPROPERTY() TArray<int32> DefeatedPlayers;
    UPROPERTY() uint64 Discontinuity=0;
    UPROPERTY() int32 PlayerId=0;
    UPROPERTY() int32 TypeKey=0;
    UPROPERTY() int32 DepositKey=0;
    UPROPERTY() int32 Remaining=0;
    UPROPERTY() int32 CargoKey=0;
    UPROPERTY() int32 Cargo=0;
    UPROPERTY() uint64 SourceId=0;
    UPROPERTY() uint64 DestinationId=0;
    UPROPERTY() bool bStorage=false;
    UPROPERTY() uint64 BuilderId=0;
    UPROPERTY() int32 WorkDone=0;
    UPROPERTY() int32 WorkRequired=0;
    UPROPERTY() TArray<uint64> ProductionOrders;
    UPROPERTY() uint64 AttackTarget=0;
    UPROPERTY() uint64 NextFire=0;
    UPROPERTY() int32 Health=0;
    UPROPERTY() int32 MaxHealth=0;
    UPROPERTY() TArray<FRTSNetStatus> Statuses;
    UPROPERTY() int32 Product=0;
    UPROPERTY() int32 TrainingDone=0;
    UPROPERTY() int32 TrainingRequired=0;
    UPROPERTY() bool bExitBlocked=false;
    UPROPERTY() bool bHasRally=false;
    UPROPERTY() FVector RallyPoint=FVector::ZeroVector;
    UPROPERTY() FVector Position=FVector::ZeroVector;
    UPROPERTY() FQuat Orientation=FQuat::Identity;
};

USTRUCT()
struct FRTSNetSnapshot : public FFastArraySerializer
{
    GENERATED_BODY()

    UPROPERTY() TArray<FRTSNetEntity> Items;

    bool NetDeltaSerialize(FNetDeltaSerializeInfo& Info)
    {
        return FastArrayDeltaSerialize<FRTSNetEntity,FRTSNetSnapshot>(Items,Info,*this);
    }

    void PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters);
    void Seed(const rts::Model& Model);
    void ResetAuthority()
    {
        Items.Reset();
        Slots.Reset();
        SightRevision=Received=0;
        Seat=-1;
        MarkArrayDirty();
    }
    void PublishSight(const rts::Model& Model,TOptional<int32> Viewer={});
    void ProjectFor(const rts::Model& Model,int32 Viewer,const rts::Intelligence& Rules,
        const std::vector<rts::Event>& Events,bool PublicChange);
    const FRTSNetSight* SightFor(int32 Player) const;
    void PublishOutcome(const rts::Model& Model);
    FString OutcomeText(int32 LocalId) const;
    void Apply(uint64 Tick,uint64 Id,const rts::Entity* Entity);
    const FRTSNetEntity* Header() const;
    FString Summary() const;
    uint64 Received=0;
    uint32 Digest() const;

private:
    // Authority only. A client's array order is independent of the server's.
    TMap<uint64,int32> Slots;
    uint64 SightRevision=0;
    int32 Seat=-1;
};

template<> struct TStructOpsTypeTraits<FRTSNetSnapshot> : TStructOpsTypeTraitsBase2<FRTSNetSnapshot>
{
    enum { WithNetDeltaSerializer=true };
};

UCLASS()
class RTSCORERUNTIME_API ARTSSnapshotState : public AGameStateBase
{
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(ReplicatedUsing=OnRep_RuntimeMatchId) FGuid RuntimeMatchId;
    UFUNCTION()
    void OnRep_RuntimeMatchId();
    UPROPERTY(ReplicatedUsing=OnRep_PresentationGame)
    FString PresentationGame;
    UFUNCTION()
    void OnRep_PresentationGame();
    const FString& CampaignStatus() const { return CampaignSummary; }
    const FRTSNetSnapshot& View() const;
    void SeedAuthority(const rts::Model& Model,bool PrivateSight);
    bool HasSharedEntities() const { return Snapshot.Items.Num()>1 || (Snapshot.Header() && !Snapshot.Header()->Sight.IsEmpty()); }

private:
    friend class ARTSMatch;
    UPROPERTY(Replicated) FRTSNetSnapshot Snapshot;
    UPROPERTY(ReplicatedUsing=OnRep_CampaignSummary) FString CampaignSummary;
    UFUNCTION()
    void OnRep_CampaignSummary();
};
