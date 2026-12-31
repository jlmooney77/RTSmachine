#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "RTSPresentation.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

namespace
{
constexpr uint8 PreviewMode=0,BuildMode=1,CancelMode=2;
}

void ARTSCommander::RTSPreview(int32 Key,double X,double Y,double Z)
{
    RequestBuild(Key,FVector(X,Y,Z),PreviewMode);
}

void ARTSCommander::RTSBuild(int32 Key,double X,double Y,double Z)
{
    RequestBuild(Key,FVector(X,Y,Z),BuildMode);
}

void ARTSCommander::RTSCancelBuild()
{
    RequestBuild(0,FVector::ZeroVector,CancelMode);
}

void ARTSCommander::ConfirmPlacement()
{
    if (!bPreviewValid || PreviewWidth<=0 || Picked.ids().size()!=1 || !Picked.ids().count(PreviewWorker))
        return SpatialMessage(TEXT("Preview a valid site with the selected worker first."));
    RequestBuild(PreviewKey,PreviewPoint,BuildMode);
}

void ARTSCommander::RequestBuild(int32 Key,FVector Point,uint8 Mode)
{
    PreviewWidth=0;
    PreviewRequest=0;
    if (Picked.ids().size()!=1) return SpatialMessage(TEXT("Select one owned builder."));
    const uint64 Sequence=++NextRequest;
    if (Mode==PreviewMode)
    {
        PreviewRequest=Sequence;
        PreviewWorker=*Picked.ids().begin();
        PreviewKey=Key;
    }
    ServerConstruction(Sequence,*Picked.ids().begin(),Key,Point,Mode);
}

void ARTSCommander::ServerConstruction_Implementation(uint64 Sequence,uint64 Worker,int32 Key,FVector Point,uint8 Mode)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS || Sequence<=LastRequest || Point.ContainsNaN() || Mode>CancelMode)
        return ClientOrderResult(Sequence,TEXT("Invalid or stale request"));
    LastRequest=Sequence;
    auto& Model=Match->Simulation;
    if (!Model.canPlay(PS->GetPlayerId()))
        return ClientOrderResult(Sequence,TEXT("Match finished or player eliminated"));
    const auto Found=Model.state().find(Worker);
    if (Found==Model.state().end() || !CanSelect(Found->second))
        return ClientOrderResult(Sequence,TEXT("Forbidden or missing builder"));
    const rts::Vector3 Goal{Point.X,Point.Y,Point.Z};
    if (Mode==PreviewMode)
    {
        const auto* Type=Model.definition(Key);
        const auto Status=Model.preview(PS->GetPlayerId(),Worker,Key,Goal);
        Point.Z=Model.ground().project(Goal).z;
        ClientPlacement(Sequence,Point,Type ? Type->halfWidth : 0.,static_cast<int32>(Status));
        return;
    }
    const auto Action=Mode==BuildMode ? rts::Action::Build : rts::Action::CancelBuild;
    if (!Model.submit({Action,PS->GetPlayerId(),Key,Worker,{Goal,{}},false,Sequence}))
        ClientOrderResult(Sequence,TEXT("Construction queue full"));
}

void ARTSCommander::ClientPlacement_Implementation(uint64 Sequence,FVector Point,double HalfWidth,int32 ResultCode)
{
    if (Sequence!=PreviewRequest) return;
    PreviewWidth=HalfWidth;
    PreviewPoint=Point;
    bPreviewValid=ResultCode==static_cast<int32>(rts::Result::Started);
    if (bReference || CommandProfile()) NotifyPlayer(bPreviewValid ? TEXT("Site clear. Confirm to reserve the cost.") :
        ResultCode==static_cast<int32>(rts::Result::Unaffordable) ? TEXT("Gather more resources before building") :
        TEXT("Site unavailable. Choose clear ground."));
    SpatialMessage(FString::Printf(TEXT("Placement %s (result=%d)"),bPreviewValid ? TEXT("valid") : TEXT("rejected"),ResultCode));
}

void ARTSCommander::RTSSites()
{
    for (const auto& Pair:LocalEntities())
    {
        const auto& Site=Pair.second.site;
        if (Site.required)
            SpatialMessage(FString::Printf(TEXT("Site #%llu type=%d builder=%llu work=%d/%d"),
                static_cast<unsigned long long>(Pair.first),Pair.second.key,
                static_cast<unsigned long long>(Site.builder),Site.done,Site.required));
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSConstructionTest,"RTS.Foundation.Construction",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSConstructionTest::RunTest(const FString& Parameters)
{
    auto* Asset=NewObject<URTSEntityDefinition>();
    Asset->Key=12;
    Asset->LifetimeTicks=0;
    Asset->bStationary=true;
    Asset->BuildWork=3;
    Asset->FootprintHalfWidth=100;
    auto Types=rts::prototypeTypes();
    Types.push_back(Asset->ToDefinition());
    rts::Model Model;
    if (!TestTrue(TEXT("Buildable asset"),Model.configure(20,Types))) return false;
    Model.economy().configure({{1,500,2000}},{{12,{{1,100}}}});
    Model.economy().open(1);
    Model.setPaused(true);
    Model.submit({rts::Action::Spawn,1,3,0});
    Model.submit({rts::Action::Build,1,12,1,{{251,0,0},{}}});
    Model.step();
    Model.step();
    FRTSNetSnapshot View;
    View.Seed(Model);
    if (!TestEqual(TEXT("Site and builder"),View.Items.Num(),3)) return false;
    TestTrue(TEXT("In-progress snapshot"),View.Items[2].BuilderId==1 && View.Items[2].WorkDone==2 &&
        View.Items[2].WorkRequired==3 && Model.economy().find(1)->held.at(1)==100);
    Model.drain();
    Model.step();
    rts::presentChanges(Model,Model.drain(),[&](rts::Id Id,const rts::Entity* Entity)
    {
        View.Apply(Model.time(),Id,Entity);
    });
    TestTrue(TEXT("Completed on original ID"),View.Items[2].EntityId==2 && !View.Items[2].BuilderId &&
        View.Items[2].WorkDone==3 && Model.barriers().size()==1 && !Model.economy().find(1)->held.at(1));
    return !HasAnyErrors();
}
#endif
