#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "RTSPresentation.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

void ARTSCommander::RTSProduce()
{
    RequestProduction(rts::Action::Produce);
}

void ARTSCommander::RTSCancelProduction(int64 OrderId)
{
    if (OrderId<=0) return SpatialMessage(TEXT("Expected a positive production order ID."));
    RequestProduction(rts::Action::CancelProduction,OrderId);
}

void ARTSCommander::RTSRally(double X,double Y,double Z)
{
    RequestProduction(rts::Action::Rally,0,FVector(X,Y,Z));
}

void ARTSCommander::RTSClearRally()
{
    RequestProduction(rts::Action::ClearRally);
}

void ARTSCommander::RequestProduction(rts::Action Action,uint64 OrderId,FVector Point)
{
    if (Picked.ids().size()!=1) return SpatialMessage(TEXT("Select one owned factory."));
    ServerProduction(++NextRequest,*Picked.ids().begin(),static_cast<uint8>(Action),OrderId,Point);
}

void ARTSCommander::ServerProduction_Implementation(uint64 Sequence,uint64 Factory,uint8 Mode,uint64 OrderId,FVector Point)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    using A=rts::Action;
    const auto Action=static_cast<A>(Mode);
    if (!Match || !PS || Sequence<=LastRequest || Point.ContainsNaN() ||
        (Action!=A::Produce && Action!=A::CancelProduction && Action!=A::Rally && Action!=A::ClearRally) ||
        (Action==A::CancelProduction)!=(OrderId!=0))
        return ClientOrderResult(Sequence,TEXT("Invalid or stale request"));
    LastRequest=Sequence;
    auto& Model=Match->Simulation;
    if (!Model.canPlay(PS->GetPlayerId()))
        return ClientOrderResult(Sequence,TEXT("Match finished or player eliminated"));
    const auto Found=Model.state().find(Factory);
    if (Found==Model.state().end() || !CanSelect(Found->second))
        return ClientOrderResult(Sequence,TEXT("Forbidden or missing factory"));
    if (!Model.submit({Action,PS->GetPlayerId(),0,Factory,{{Point.X,Point.Y,Point.Z},{}},false,Sequence,OrderId}))
        ClientOrderResult(Sequence,TEXT("Command queue full"));
}

void ARTSCommander::RTSProduction()
{
    const auto& Entities=LocalEntities();
    if (Picked.ids().size()!=1) return SpatialMessage(TEXT("Select one owned factory."));
    const auto Found=Entities.find(*Picked.ids().begin());
    if (Found==Entities.end() || !Found->second.production.product)
        return SpatialMessage(TEXT("Select an operational factory."));
    const auto& Queue=Found->second.production;
    FString Orders;
    for (auto Order:Queue.orders)
        Orders+=FString::Printf(TEXT(" %llu"),static_cast<unsigned long long>(Order));
    const auto& R=Queue.rally;
    const FString Rally=Queue.hasRally ? FString::Printf(TEXT("%.1f %.1f %.1f"),R.x,R.y,R.z) : TEXT("none");
    SpatialMessage(FString::Printf(TEXT("Factory #%llu product=%d queue=%d work=%d/%d blocked=%d rally=%s orders:%s"),
        static_cast<unsigned long long>(Found->first),Queue.product,static_cast<int32>(Queue.orders.size()),
        Queue.done,Queue.required,Queue.blocked,*Rally,*Orders));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSProductionTest,"RTS.Foundation.Production",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSProductionTest::RunTest(const FString& Parameters)
{
    auto Types=rts::prototypeTypes();
    for (auto& Type:Types) if (Type.key==4) Type.productionTicks=2;
    rts::Model Model;
    if (!TestTrue(TEXT("Configure"),Model.configure(20,Types))) return false;
    Model.economy().configure({{1,500,2000}},{{5,{{1,300}}}});
    Model.economy().open(1);
    Model.setPaused(true);
    Model.submit({rts::Action::Spawn,1,4,0});
    Model.submit({rts::Action::Rally,1,0,1,{{800,0,0},{}}});
    Model.submit({rts::Action::Produce,1,0,1});
    Model.step();
    Model.drain();
    FRTSNetSnapshot View;
    View.Seed(Model);
    if (!TestEqual(TEXT("Header and factory"),View.Items.Num(),2)) return false;
    TestTrue(TEXT("Late join includes queue and rally"),View.Items[1].ProductionOrders.Contains(1) &&
        View.Items[1].TrainingDone==1 && View.Items[1].RallyPoint.X==800);
    Model.step();
    rts::presentChanges(Model,Model.drain(),[&](rts::Id Id,const rts::Entity* Entity)
    {
        View.Apply(Model.time(),Id,Entity);
    });
    TestTrue(TEXT("Delta clears queue and deploys unit"),View.Items.Num()==3 &&
        View.Items[1].ProductionOrders.IsEmpty() && View.Items[2].TypeKey==5 &&
        Model.route(2) && !Model.economy().find(1)->held.at(1));
    return !HasAnyErrors();
}
#endif
