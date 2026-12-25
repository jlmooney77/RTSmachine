#include "RTSVisuals.h"
#include "RTSMatch.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "TimerManager.h"
#include "UnrealClient.h"
#endif

namespace
{
enum EInk { Hull, Trim, LocalTeam, OtherTeam, Lamp };
const FLinearColor Colors[]={
    {.035f,.075f,.14f}, {.11f,.23f,.38f}, {.018f,.85f,.58f},
    {1.f,.38f,.035f}, {.84f,.96f,1.f}
};
}

ARTSVisuals::ARTSVisuals()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PresentationRoot")));
}

void ARTSVisuals::Configure(const URTSEntityDefinition& Type)
{
    Styles.Add(Type.Key,FStyle{Type.VisualMesh.Get(),Type.VisualScale});
}

UInstancedStaticMeshComponent* ARTSVisuals::BatchFor(UStaticMesh* Mesh,int32 Palette)
{
    if (!Mesh) return nullptr;
    const TPair<UStaticMesh*,int32> Key(Mesh,Palette);
    if (auto** Existing=Lookup.Find(Key)) return *Existing;
    auto* Batch=NewObject<UInstancedStaticMeshComponent>(this);
    Batches.Add(Batch);
    Batch->SetupAttachment(GetRootComponent());
    Batch->SetMobility(EComponentMobility::Movable);
    Batch->SetStaticMesh(Mesh);
    Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Batch->SetGenerateOverlapEvents(false);
    Batch->SetCanEverAffectNavigation(false);
    Batch->SetCastShadow(false);
    Batch->SetRemoveSwap();
    if (Palette>=0 && Tint)
    {
        auto* Material=UMaterialInstanceDynamic::Create(Tint,Batch);
        Material->SetVectorParameterValue(TEXT("Color"),Colors[Palette]);
        Batch->SetMaterial(0,Material);
    }
    Batch->RegisterComponent();
    Lookup.Add(Key,Batch);
    return Batch;
}

void ARTSVisuals::Sync(rts::Id Id,const rts::Entity* Entity,int32 LocalPlayer)
{
    auto* Parts=Entries.Find(Id);
    if (!Entity)
    {
        if (Parts)
        {
            for (const auto& Part:*Parts) Part.Batch->RemoveInstanceById(Part.Handle);
            Entries.Remove(Id);
        }
        return;
    }

    const auto& P=Entity->transform.position;
    const auto& Q=Entity->transform.rotation;
    const FStyle* Style=Styles.Find(Entity->key);
    const double Scale=Style ? Style->Scale : 1.0;
    const FTransform Pose(FQuat(Q.x,Q.y,Q.z,Q.w),FVector(P.x,P.y,P.z),FVector(Scale,Scale,Scale*(Entity->site.builder ?
        .12+.88*Entity->site.done/Entity->site.required : 1.)));
    if (Parts)
    {
        for (const auto& Part:*Parts)
            Part.Batch->UpdateInstanceTransformById(Part.Handle,Part.Local*Pose,true,true);
        return;
    }

    if (!Cube)
    {
#if WITH_DEV_AUTOMATION_TESTS
        // A launch-time Shot can run before asynchronous mesh compilation finishes.
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSVisualSmoke")))
        {
            FTimerHandle Capture;
            GetWorld()->GetTimerManager().SetTimer(Capture,FTimerDelegate::CreateWeakLambda(this,[]()
            {
                FScreenshotRequest::RequestScreenshot(true);
            }),2.f,false);
        }
#endif
        Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        Tint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineDebugMaterials/LevelColorationUnlitMaterial.LevelColorationUnlitMaterial"));
        if (!Cube || !Cylinder || !Tint)
        {
            UE_LOG(LogTemp,Warning,TEXT("RTS preview mesh or tint unavailable. Check engine content."));
        }
#if !UE_BUILD_SHIPPING
        else if (FParse::Param(FCommandLine::Get(),TEXT("RTSPackageSmoke")))
        {
            UE_LOG(LogTemp,Display,TEXT("RTS package assets loaded: Cube Cylinder Tint"));
        }
#endif
    }
    auto& NewParts=Entries.Add(Id);
    auto Add=[&](UStaticMesh* Mesh,int32 Palette,FVector Offset,FVector Size,double Yaw=0.)
    {
        if (auto* Batch=BatchFor(Mesh,Palette))
        {
            const FTransform Local(FRotator(0,Yaw,0),Offset,Size);
            const auto Handle=Batch->AddInstanceById(Local*Pose,true);
            NewParts.Add(FPart{Batch,Handle,Local});
        }
    };
    const int32 Team=Entity->owner==LocalPlayer ? LocalTeam : OtherTeam;
    // Engine primitives are 100 cm across. The root is the ground contact point.
    if (Style && Style->Mesh.IsValid())
    {
        Add(Style->Mesh.Get(),INDEX_NONE,FVector::ZeroVector,FVector::OneVector);
    }
    // Only the native catalog reserves these keys. Authored styles retain their fallback.
    else if (!Style && Entity->key==3)
    {
        // Cargo bed, raised cab and twin lifting forks.
        Add(Cube,Hull,{-12,0,35},{1.65,1.34,.62});
        Add(Cube,Team,{-50,0,72},{.85,1.24,.18});
        Add(Cube,Trim,{34,0,90},{.68,.95,.66});
        Add(Cube,Lamp,{52,0,125},{.22,.85,.09});
        for (int32 Side : {-1,1})
        {
            Add(Cube,Trim,{-12,Side*74.,25},{1.82,.24,.46});
            Add(Cube,Team,{103,Side*38.,18},{.88,.16,.18});
        }
    }
    else if (!Style && Entity->key==4)
    {
        // Raised roof, loading bay and exhaust stacks.
        Add(Cube,Hull,{0,0,60},{3.,3.2,1.2});
        Add(Cube,Team,{0,0,124},{3.1,3.3,.12});
        Add(Cube,Trim,{-20,0,148},{2.6,2.92,.4});
        Add(Cube,Team,{88,0,173},{.34,1.8,.1});
        Add(Cube,Trim,{153,0,52},{.12,1.66,1.04});
        for (int32 Side : {-1,1})
        {
            Add(Cylinder,Hull,{-82,Side*84.,201},{.62,.62,.8});
            Add(Cylinder,Lamp,{-82,Side*84.,244},{.55,.55,.08});
            Add(Cube,Team,{159,Side*93.,55},{.16,.16,1.1});
        }
        return;
    }
    else if (!Style && Entity->key==5)
    {
        Add(Cube,Hull,{0,0,42},{2.,1.62,.72});
        for (int32 Side : {-1,1})
            Add(Cube,Trim,{0,Side*94.,35},{2.4,.38,.62});
        Add(Cylinder,Team,{0,0,87},{1.54,1.54,.24});
        Add(Cylinder,Trim,{0,0,112},{1.33,1.33,.33});
        Add(Cube,Lamp,{107,0,120},{1.36,.16,.16});
        Add(Cube,Hull,{167,0,120},{.4,.28,.28});
    }
    else if (!Style && (Entity->key==11 || Entity->key==12))
    {
        if (Entity->key==12)
        {
            for (double Side:{-1.,1.})
            {
                Add(Cube,Hull,{0,Side*116,75},{2.2,.65,1.5});
                Add(Cube,Team,{0,Side*116,155},{2.2,.65,.14});
                Add(Cube,Lamp,{75,Side*116,175},{.25,.3,.3});
            }
        }
        Add(Cube,Trim,{0,0,16},{2.35,2.35,.32});
        Add(Cylinder,Hull,{0,0,100},{1.32,1.32,1.5});
        Add(Cylinder,Team,{0,0,177},{1.78,1.78,.18});
        Add(Cylinder,Trim,{0,0,210},{1.6,1.6,.5});
        Add(Cylinder,Lamp,{0,0,241},{1.3,1.3,.12});
        return;
    }
    else if (!Style && Entity->harvest.storage)
    {
        Add(Cube,Trim,{0,0,12},{2.4,2.6,.24});
        Add(Cube,Hull,{-22,0,66},{1.72,2.32,1.08});
        Add(Cube,Team,{-22,0,128},{1.92,2.5,.16});
        Add(Cube,Trim,{66,0,64},{.1,1.36,.8});
        Add(Cube,Lamp,{73,0,100},{.1,1.3,.1});
        for (int32 Side : {-1,1})
            Add(Cube,Team,{92,Side*72.,28},{.55,.12,.1});
        return;
    }
    else if (!Style && Entity->harvest.depositKey)
    {
        Add(Cylinder,Trim,{0,0,12},{2.,2.,.24});
        for (int32 Side : {-1,1})
            Add(Cylinder,Hull,{Side*55.,0,46},{.58,.58,.72});
        Add(Cylinder,Entity->key==6 ? Hull : Lamp,{0,0,72},{.85,.85,1.24});
        Add(Cylinder,Lamp,{0,0,138},{.86,.86,.1});
        return;
    }
    else if (Entity->key==2)
    {
        Add(Cylinder,Hull,{0,0,18},{1.9,1.9,.36});
        Add(Cylinder,Team,{0,0,40},{1.65,1.65,.12});
        Add(Cylinder,Trim,{0,0,58},{1.38,1.38,.25});
        Add(Cube,Team,{0,0,102},{.73,.73,.65},45);
        Add(Cube,Lamp,{0,0,138},{.42,.42,.10},45);
    }
    else
    {
        Add(Cube,Hull,{0,0,39},{2.25,1.36,.64});
        for (int32 Side : {-1,1})
        {
            Add(Cube,Trim,{-6,Side*82.,33},{2.40,.40,.66});
            Add(Cube,Team,{0,Side*82.,69},{1.62,.19,.08});
            Add(Cube,Lamp,{108,Side*82.,66},{.23,.31,.13});
        }
        Add(Cube,Trim,{-12,0,80},{1.46,.94,.25});
        Add(Cube,Team,{10,0,98},{.78,.66,.13});
        Add(Cube,Lamp,{70,0,96},{.34,.14,.10});
    }
    // Team-colored chevron points down the local +X axis.
    for (int32 Side : {-1,1})
        Add(Cube,Team,{190,Side*21.,8},{.66,.13,.09},-Side*42.);
}

double ARTSVisuals::LabelRadius(int32 Key) const
{
    const auto* Style=Styles.Find(Key);
    if (!Style) return Key==4 || Key==11 || Key==12 ? 320. : 168.;
    const auto* Mesh=Style->Mesh.Get();
    return Style->Scale*(Mesh ? Mesh->GetBounds().SphereRadius+Mesh->GetBounds().Origin.Size() : 168.);
}

int32 ARTSVisuals::InstanceCount() const
{
    int32 Total=0;
    for (const auto& Batch:Batches) Total+=Batch->GetInstanceCount();
    return Total;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSVisualTest,"RTS.Foundation.Visuals",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSVisualTest::RunTest(const FString& Parameters)
{
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!TestNotNull(TEXT("Transient world"),World)) return false;
    auto* View=World->SpawnActor<ARTSVisuals>();
    if (TestNotNull(TEXT("Presenter"),View))
    {
        rts::Entity E{7,1,0,0};
        View->Sync(1,&E,7);
        const int32 Pieces=View->InstanceCount();
        TestTrue(TEXT("Mesh parts registered"),Pieces>=3);
        View->Sync(2,&E,7);
        View->Sync(1,nullptr,7);
        E.transform.position={400,200,60};
        E.transform.rotation={0,0,1,0};
        View->Sync(2,&E,7);
        TestEqual(TEXT("Stable handles after swap"),View->InstanceCount(),Pieces);
        TArray<UInstancedStaticMeshComponent*> Components;
        View->GetComponents(Components);
        bool Found=false;
        for (auto* Batch:Components)
        {
            TestEqual(TEXT("Collision disabled"),Batch->GetCollisionEnabled(),ECollisionEnabled::NoCollision);
            for (int32 I=0;I<Batch->GetInstanceCount();++I)
            {
                FTransform T;
                Batch->GetInstanceTransform(I,T,true);
                if (T.GetLocation().Equals(FVector(210,179,68),.01)) Found=true;
            }
        }
        TestTrue(TEXT("Translated and rotated chevron"),Found);
        View->Sync(2,nullptr,7);
        View->Sync(2,nullptr,7);
        for (int32 Key=3;Key<=8;++Key)
        {
            E.key=Key;
            E.harvest.depositKey=Key==6 || Key==7 ? Key-5 : 0;
            E.harvest.storage=Key==8;
            View->Sync(Key,&E,7);
            TestTrue(TEXT("Role has visible geometry"),View->InstanceCount()>2);
            View->Sync(Key,nullptr,7);
        }
        TestEqual(TEXT("All instances removed"),View->InstanceCount(),0);
    }
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
