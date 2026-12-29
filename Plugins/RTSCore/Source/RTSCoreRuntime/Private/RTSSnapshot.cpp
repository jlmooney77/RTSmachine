#include "RTSSnapshot.h"
#include "RTSMatch.h"
#include "RTSPresentation.h"
#include "RTSPresentationSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

void ARTSSnapshotState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ARTSSnapshotState,RuntimeMatchId);
    DOREPLIFETIME(ARTSSnapshotState,PresentationGame);
    DOREPLIFETIME(ARTSSnapshotState,Snapshot);
    DOREPLIFETIME(ARTSSnapshotState,CampaignSummary);
}

void ARTSSnapshotState::OnRep_PresentationGame()
{
    if (auto* Presentation=GetWorld()->GetSubsystem<URTSPresentationSubsystem>())
        Presentation->ApplyGame(PresentationGame);
}

void ARTSSnapshotState::OnRep_RuntimeMatchId()
{
    UE_LOG(LogTemp,Display,TEXT("RTS runtime replica match=%s"),*RuntimeMatchId.ToString());
}

const FRTSNetSnapshot& ARTSSnapshotState::View() const
{
    const auto* PC=Cast<ARTSCommander>(GetWorld()->GetFirstPlayerController());
    if (PC && PC->IsLocalController() && PC->PrivateView.Header()) return PC->PrivateView;
    return Snapshot;
}

// Reconcile membership independently from mutations. A stationary contact can
// enter sight, disappear or be reacquired without a single event of its own.
void FRTSNetSnapshot::ProjectFor(const rts::Model& Model,int32 Viewer,const rts::Intelligence& Rules,
    const std::vector<rts::Event>& Events,bool PublicChange)
{
    const bool Initial=Items.IsEmpty();
    if (Initial) Items.AddDefaulted();
    const auto* Sight=Model.sight(Viewer);
    const bool Changed=Initial || Seat!=Viewer || SightRevision!=(Sight ? Sight->revision : 0);
    const auto* Old=SightFor(Viewer);
    const bool MembershipChanged=Changed && Sight && (!Old ||
        static_cast<size_t>(Old->Live.Num())!=Sight->live.size() ||
        !std::equal(Sight->live.begin(),Sight->live.end(),Old->Live.GetData()));
    if (Initial || PublicChange) PublishOutcome(Model);
    if (Changed)
    {
        Seat=Viewer;
        SightRevision=Sight ? Sight->revision : 0;
        PublishSight(Model,Viewer);
        TArray<uint64> Previous;
        Slots.GetKeys(Previous);
        for (uint64 Id:Previous)
            if (!Rules.permits(Sight,Id)) Apply(Model.time(),Id,nullptr);
    }
    if (!Sight) return;
    auto Send=[&](uint64 Id,const rts::Entity& Unit)
    {
        const auto Report=Rules.report(*Sight,Viewer,Unit);
        Apply(Model.time(),Id,&Report);
    };
    if (MembershipChanged)
    {
        // Refresh indirect references as well as newly revealed contacts.
        for (auto Id:Sight->live) Send(Id,Model.state().at(Id));
    }
    else rts::presentChanges(Model,Events,[&](rts::Id Id,const rts::Entity* Unit)
    {
        if (Unit && Rules.permits(Sight,Id)) Send(Id,*Unit);
    });
}

void ARTSSnapshotState::SeedAuthority(const rts::Model& Model,bool PrivateSight)
{
    check(HasAuthority());
    Snapshot.ResetAuthority();
    if (PrivateSight)
    {
        // Public match facts only. Never stage a fogged world seed on GameState.
        Snapshot.Items.AddDefaulted();
        Snapshot.PublishOutcome(Model);
    }
    else Snapshot.Seed(Model);
}

void FRTSNetSnapshot::Seed(const rts::Model& Model)
{
    check(Items.IsEmpty());
    auto& Marker=Items.AddDefaulted_GetRef();
    Marker.ChangedAt=Model.time();
    PublishOutcome(Model);
    PublishSight(Model);
    for (const auto& Pair:Model.state()) Apply(Model.time(),Pair.first,&Pair.second);
}

const FRTSNetSight* FRTSNetSnapshot::SightFor(int32 Player) const
{
    const auto* Row=Header();
    return Row ? Row->Sight.FindByPredicate([Player](const auto& View){return View.Viewer==Player;}) : nullptr;
}

void FRTSNetSnapshot::PublishSight(const rts::Model& Model,TOptional<int32> Viewer)
{
    auto& Row=Items[0];
    if (Model.sightViews().empty() && Row.Sight.IsEmpty()) return;
    Row.Sight.Reset();
    for (const auto& Pair:Model.sightViews())
    {
        if (Viewer.IsSet() && Pair.first!=Viewer.GetValue()) continue;
        auto& View=Row.Sight.AddDefaulted_GetRef();
        View.Viewer=Pair.first;
        const auto& Source=Pair.second;
        View.Ground.Append(Source.ground.data(),static_cast<int32>(Source.ground.size()));
        for (auto Id:Source.live) View.Live.Add(Id);
        for (const auto& Contact:Source.contacts)
        {
            if (Source.live.count(Contact.first)) continue;
            const auto& Last=Contact.second;
            auto& Marker=View.Memory.AddDefaulted_GetRef();
            Marker.Id=Contact.first;
            Marker.Seen=Last.seen;
            Marker.Key=Last.key;
            Marker.Point=FVector(Last.point.x,Last.point.y,Last.point.z);
        }
    }
    Row.ChangedAt=Model.time();
    MarkItemDirty(Row);
}

void FRTSNetSnapshot::Apply(uint64 Tick,uint64 Id,const rts::Entity* Entity)
{
    check(Id!=0 && !Items.IsEmpty());
    const int32* Existing=Slots.Find(Id);
    if (!Entity)
    {
        if (!Existing) return;
        const int32 Index=*Existing;
        Slots.Remove(Id);
        Items.RemoveAtSwap(Index,1,EAllowShrinking::No);
        if (Items.IsValidIndex(Index)) Slots.FindChecked(Items[Index].EntityId)=Index;
        MarkArrayDirty();
    }
    else
    {
        const int32 Index=Existing ? *Existing : Items.AddDefaulted();
        if (!Existing) Slots.Add(Id,Index);
        auto& Record=Items[Index];
        const auto& P=Entity->transform.position;
        const auto& Q=Entity->transform.rotation;
        Record.EntityId=Id;
        Record.PlayerId=Entity->owner;
        Record.Discontinuity=Entity->discontinuity;
        Record.TypeKey=Entity->key;
        const auto& H=Entity->harvest;
        Record.DepositKey=H.depositKey;
        Record.Remaining=H.remaining;
        Record.CargoKey=H.cargoKey;
        Record.Cargo=H.cargo;
        Record.SourceId=H.source;
        Record.DestinationId=H.destination;
        Record.bStorage=H.storage;
        Record.BuilderId=Entity->site.builder;
        Record.WorkDone=Entity->site.done;
        Record.WorkRequired=Entity->site.required;
        const auto& Queue=Entity->production;
        Record.ProductionOrders.Reset();
        for (auto Order:Queue.orders) Record.ProductionOrders.Add(Order);
        Record.AttackTarget=Entity->attackTarget;
        Record.NextFire=Entity->nextFire;
        Record.Health=Entity->health;
        Record.MaxHealth=Entity->maxHealth;
        Record.Statuses.Reset();
        for (const auto& Active:Entity->statuses)
        {
            auto& Status=Record.Statuses.AddDefaulted_GetRef();
            Status.Id=UTF8_TO_TCHAR(Active.effect.id.c_str());
            Status.Stacks=Active.stacks;
            Status.Expires=Active.expires;
            Status.SpeedPercent=Active.effect.speedPercent;
            Status.Protection=Active.effect.protection;
            Status.bHarmful=Active.effect.harmful;
        }
        Record.Product=Queue.product;
        Record.TrainingDone=Queue.done;
        Record.TrainingRequired=Queue.required;
        Record.bExitBlocked=Queue.blocked;
        Record.bHasRally=Queue.hasRally;
        Record.RallyPoint=FVector(Queue.rally.x,Queue.rally.y,Queue.rally.z);
        Record.Position=FVector(P.x,P.y,P.z);
        Record.Orientation=FQuat(Q.x,Q.y,Q.z,Q.w);
        Record.ChangedAt=Tick;
        MarkItemDirty(Record);
    }
    if (Items[0].ChangedAt!=Tick)
    {
        Items[0].ChangedAt=Tick;
        MarkItemDirty(Items[0]);
    }
}

const FRTSNetEntity* FRTSNetSnapshot::Header() const
{
    return Items.FindByPredicate([](const FRTSNetEntity& Row){ return Row.EntityId==0; });
}

FString FRTSNetSnapshot::Summary() const
{
    const auto* Marker=Header();
    if (!Marker) return TEXT("Snapshot pending");
    return FString::Printf(TEXT("Snapshot tick=%llu entities=%d"),
        static_cast<unsigned long long>(Marker->ChangedAt),Items.Num()-1);
}

static FString SnapshotRow(const FRTSNetEntity& Row)
{
    return FString::Printf(TEXT("Net #%llu owner=P%d key=%d XYZ=(%.3f,%.3f,%.3f) Q=(%.6f,%.6f,%.6f,%.6f) tick=%llu"),
        static_cast<unsigned long long>(Row.EntityId),Row.PlayerId,Row.TypeKey,
        Row.Position.X,Row.Position.Y,Row.Position.Z,Row.Orientation.X,Row.Orientation.Y,
        Row.Orientation.Z,Row.Orientation.W,static_cast<unsigned long long>(Row.ChangedAt));
}

void FRTSNetSnapshot::PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters)
{
    ++Received;
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSIntelSmoke")) ||
        FParse::Param(FCommandLine::Get(),TEXT("RTSObserverSmoke")))
    {
        // Audit the received Fast Array before any client presentation filter.
        const auto* Marker=Header();
        const auto* Sight=Marker && Marker->Sight.Num()==1 ? &Marker->Sight[0] : nullptr;
        bool Valid=Marker && Marker->Sight.Num()<=1 && Items.Num()==1+(Sight ? Sight->Live.Num() : 0);
        if (Sight && FParse::Param(FCommandLine::Get(),TEXT("RTSObserverSmoke"))) Valid=false;
        for (const auto& Row:Items)
        {
            if (!Row.EntityId) continue;
            if (!Sight || !Sight->Has(Row.EntityId)) { Valid=false; break; }
            for (uint64 Ref:{Row.SourceId,Row.DestinationId,Row.AttackTarget,Row.BuilderId})
                if (Ref && !Sight->Has(Ref)) Valid=false;
            if (Row.PlayerId!=Sight->Viewer && (Row.Product || Row.bHasRally || Row.AttackTarget ||
                Row.Cargo || !Row.Statuses.IsEmpty() || !Row.ProductionOrders.IsEmpty())) Valid=false;
        }
        if (!Valid) { UE_LOG(LogTemp,Error,TEXT("Unexpected intelligence payload")); }
        else if (Sight)
            UE_LOG(LogTemp,Display,TEXT("Wire rows=%d own=%d west=%d memory=%d"),Items.Num()-1,
                Sight->Has(12)?1:0,Sight->Has(4)?1:0,Sight->Memory.Num());
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSSnapshotSmoke")))
    {
        UE_LOG(LogTemp,Display,TEXT("Received %s"),*Summary());
        for (const auto& Row:Items)
            if (Row.EntityId) UE_LOG(LogTemp,Display,TEXT("%s"),*SnapshotRow(Row));
    }
#endif
}

void ARTSCommander::RTSIntelligence()
{
    const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!State || !PS) return;
    const auto& Data=PrivateView;
    const auto* Header=Data.Header();
    if (!Header) return SpatialMessage(TEXT("Intelligence unavailable"));
    const auto* Sight=Data.SightFor(PS->GetPlayerId());
    SpatialMessage(FString::Printf(TEXT("Intelligence rows=%d maps=%d remembered=%d shared=%d"),
        Data.Items.Num()-1,Header->Sight.Num(),Sight ? Sight->Memory.Num() : 0,State->HasSharedEntities()?1:0));
}

void ARTSCommander::RTSNetStats()
{
#if !UE_BUILD_SHIPPING
    if (const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>())
        SpatialMessage(State->View().Summary());
    else SpatialMessage(TEXT("Snapshot pending"));
#endif
}

void ARTSCommander::RTSNetEntities()
{
#if !UE_BUILD_SHIPPING
    RTSNetStats();
    if (const auto* State=GetWorld()->GetGameState<ARTSSnapshotState>())
        for (const auto& Row:State->View().Items)
            if (Row.EntityId) SpatialMessage(SnapshotRow(Row));
#endif
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSDeliveryTest,"RTS.Foundation.Delivery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSDeliveryTest::RunTest(const FString& Parameters)
{
    auto* Asset=NewObject<URTSEntityDefinition>();
    Asset->Key=10;
    Asset->bStorage=true;
    Asset->bStationary=true;
    Asset->LifetimeTicks=0;
    auto Types=rts::prototypeTypes();
    Types.push_back(Asset->ToDefinition());
    rts::Model Model;
    if (!TestTrue(TEXT("Depot asset"),Model.configure(20,Types))) return false;
    Model.economy().configure({{2,250,1000}},{});
    Model.economy().open(1);
    Model.setPaused(true);
    Model.submit({rts::Action::Spawn,1,3,0});
    Model.submit({rts::Action::Spawn,2,7,0});
    Model.submit({rts::Action::SpawnAt,1,10,0,{{320,0,0},{}}});
    Model.submit({rts::Action::Gather,1,0,1,{},false,1,2});
    for (int I=0;I<8;++I) Model.step();
    FRTSNetSnapshot View;
    View.Seed(Model);
    if (!TestEqual(TEXT("Three records plus header"),View.Items.Num(),4)) return false;
    TestTrue(TEXT("Loaded worker returning to storage"),View.Items[1].Cargo==32 &&
        View.Items[1].DestinationId==3 && View.Items[3].bStorage && Model.economy().find(1)->available.at(2)==250);
    Model.drain();
    for (int I=0;I<8;++I) Model.step();
    rts::presentChanges(Model,Model.drain(),[&](rts::Id Id,const rts::Entity* Entity)
    {
        View.Apply(Model.time(),Id,Entity);
    });
    TestTrue(TEXT("Exactly one unload"),!View.Items[1].Cargo && !View.Items[1].DestinationId &&
        !View.Items[1].SourceId && Model.economy().find(1)->available.at(2)==282);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSHarvestTest,"RTS.Foundation.Harvest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSHarvestTest::RunTest(const FString& Parameters)
{
    auto* Asset=NewObject<URTSEntityDefinition>();
    Asset->Key=9;
    Asset->bStationary=true;
    Asset->InitialStock=7;
    Asset->DepositKey=2;
    auto Types=rts::prototypeTypes();
    Types.push_back(Asset->ToDefinition());
    rts::Model Model;
    if (!TestTrue(TEXT("Stationary deposit asset"),Model.configure(20,Types))) return false;
    Model.setPaused(true);
    Model.submit({rts::Action::Spawn,1,3,0});
    Model.submit({rts::Action::Spawn,2,9,0});
    Model.submit({rts::Action::Gather,1,0,1,{},false,1,2});
    Model.step();
    Model.step();
    FRTSNetSnapshot View;
    View.Seed(Model);
    if (!TestEqual(TEXT("Worker and deposit"),View.Items.Num(),3)) return false;
    TestTrue(TEXT("Mid-order seed"),View.Items[1].Cargo==5 && View.Items[1].SourceId==2 &&
        View.Items[2].Remaining==2 && View.Items[2].DepositKey==2);
    const uint32 Before=View.Digest();
    Model.drain();
    Model.step();
    rts::presentChanges(Model,Model.drain(),[&](rts::Id Id,const rts::Entity* Entity)
    {
        View.Apply(Model.time(),Id,Entity);
    });
    TestTrue(TEXT("Final partial load updates both records"),View.Items[1].Cargo==7 &&
        View.Items[1].CargoKey==2 && !View.Items[1].SourceId && !View.Items[2].Remaining &&
        Before!=View.Digest());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSSnapshotTest,"RTS.Foundation.Snapshots",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSSnapshotTest::RunTest(const FString& Parameters)
{
    FRTSNetSnapshot View;
    TestNull(TEXT("Not received yet"),View.Header());
    rts::Model Model;
    Model.configure(20,{{1,0}});
    Model.submit({rts::Action::Spawn,11,1,0});
    Model.submit({rts::Action::SpawnAt,12,1,0,{{-12,22,33},{}}});
    Model.advance(.05);
    View.Seed(Model);
    TestTrue(TEXT("Late seed includes two owners"),View.Items.Num()==3 &&
        View.Items[1].PlayerId==11 && View.Items[2].PlayerId==12 &&
        View.Items[2].Position==FVector(-12,22,33));
    if (View.Items.Num()!=3) return false;
    const int32 WireId=View.Items[2].ReplicationID;
    View.Apply(2,1,nullptr);
    View.Apply(2,1,nullptr);
    auto Changed=Model.state().at(2);
    Changed.transform.rotation={0,0,1,0};
    View.Apply(3,2,&Changed);
    TestTrue(TEXT("Swap preserves wire identity and updates pose"),View.Items.Num()==2 &&
        View.Items[1].EntityId==2 && View.Items[1].ReplicationID==WireId &&
        View.Items[1].Orientation.Z==1 && View.Items[1].ChangedAt==3);
    View.Apply(4,2,nullptr);
    TestTrue(TEXT("Committed empty view"),View.Items.Num()==1 && View.Header() && View.Header()->ChangedAt==4);
    return true;
}
#endif
