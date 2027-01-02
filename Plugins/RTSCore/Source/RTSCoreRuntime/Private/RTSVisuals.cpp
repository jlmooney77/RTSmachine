#include "RTSVisuals.h"
#include "RTSMatch.h"
#include "RTSEntityCatalog.h"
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
}

ARTSVisuals::ARTSVisuals()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PresentationRoot")));
}

void ARTSVisuals::Configure(const URTSEntityDefinition& Type)
{
    auto& Style=Styles.FindOrAdd(Type.Key);
    Style.TypeKey=Type.Key;
    Style.Mesh=Type.VisualMesh;
    Style.Scale=Type.VisualScale;
    if (const auto* Named=Cast<URTSCatalogEntity>(&Type))
    {
        if (Named->Animation) Profiles.Add(Type.Key,Named->Animation);
        Style.bTeamTint=Named->bTeamTint;
        Style.bAlignToGround=Named->bAlignToGround;
    }
    if (Presentation.IsValid()) Presentation->RequestMesh(Style.Mesh);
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
        Material->SetVectorParameterValue(TEXT("Color"),Presentation.IsValid() ? Presentation->Ink(Palette) : FLinearColor::White);
        // Opt in to selective tint. Legacy meshes still tint every material.
        const int32 TeamSlot=Mesh->GetMaterialIndex(TEXT("TeamColor"));
        if (TeamSlot!=INDEX_NONE) Batch->SetMaterial(TeamSlot,Material);
        else
            for (int32 Slot=0;Slot<FMath::Max(1,Mesh->GetStaticMaterials().Num());++Slot)
                Batch->SetMaterial(Slot,Material);
    }
    Batch->RegisterComponent();
    Lookup.Add(Key,Batch);
    return Batch;
}

void ARTSVisuals::PostActorCreated()
{
    Super::PostActorCreated();
    Presentation=GetWorld()->GetSubsystem<URTSPresentationSubsystem>();
    if (Presentation.IsValid())
    {
        Presentation->Changed.AddUObject(this,&ARTSVisuals::Refresh);
        Presentation->MixChanged.AddUObject(this,&ARTSVisuals::UpdateMix);
    }
}

void ARTSVisuals::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Presentation.IsValid())
    {
        Presentation->Changed.RemoveAll(this);
        Presentation->MixChanged.RemoveAll(this);
    }
    ClearEffects();
    Changed.Clear();
    Super::EndPlay(Reason);
}

UStaticMesh* ARTSVisuals::Resolve(int32 Key,double& Scale) const
{
    const auto* Override=Presentation.IsValid() ? Presentation->FindStyle(Key) : nullptr;
    const auto* Base=Styles.Find(Key);
    Scale=Override ? Override->Scale : (Base ? Base->Scale : 1.);
    if (Override && Override->Mesh.IsValid()) return Override->Mesh.Get();
    return Base ? Base->Mesh.Get() : nullptr;
}

void ARTSVisuals::RemoveParts(rts::Id Id)
{
    if (auto* Parts=Entries.Find(Id))
    {
        for (const auto& Part:*Parts) Part.Batch->RemoveInstanceById(Part.Handle);
        Entries.Remove(Id);
    }
}

void ARTSVisuals::Refresh(const FSoftObjectPath& Path)
{
    if (!Path.IsValid())
    {
        ClearEffects();
        for (const auto& Pair:Lookup)
            if (Pair.Key.Value>=0)
            {
                const int32 Slot=Pair.Key.Key->GetMaterialIndex(TEXT("TeamColor"));
                if (auto* Material=Cast<UMaterialInstanceDynamic>(Pair.Value->GetMaterial(FMath::Max(0,Slot))))
                    Material->SetVectorParameterValue(TEXT("Color"),Presentation->Ink(Pair.Key.Value));
            }
    }
    // A load may complete after an entity disappears or while the game is paused.
    // Rebuild only current permitted poses, without emitting another gameplay change.
    for (const auto& Pair:Poses)
    {
        const int32 Key=Pair.Value.Key;
        const auto* Override=Presentation->FindStyle(Key);
        const auto* Base=Styles.Find(Key);
        if (Path.IsValid() && (!Override || Override->Mesh.ToSoftObjectPath()!=Path) &&
            (!Base || Base->Mesh.ToSoftObjectPath()!=Path)) continue;
        RemoveParts(Pair.Key);
        Render(Pair.Key,Pair.Value);
    }
}

void ARTSVisuals::SampleMotion(FMotion& Track,const URTSAnimationProfile& Profile)
{
    using M=ERTSMotion;
    const auto* Clip=Profile.Find(Track.State);
    if (!Clip || (Track.State!=M::Fire && Track.State!=M::Hit) ||
        AnimationTick-Track.Start>=uint64(Clip->DurationTicks))
    {
        const M Desired=Track.MovingUntil>AnimationTick ? M::Move : Track.Activity;
        const M Next=Profile.Find(Desired) ? Desired : M::Idle;
        if (Track.State!=Next)
        {
            Track.State=Next;
            Track.Start=AnimationTick;
        }
        Clip=Profile.Find(Track.State);
    }
    Track.Offset=Clip && AnimationsEnabled ? Clip->Sample(AnimationTick-Track.Start) : FTransform::Identity;
}

void ARTSVisuals::SetAnimationTick(uint64 Tick,bool Reset)
{
    if (Reset || Tick<AnimationTick)
    {
        // A seek replaces the permitted reports. Do not infer hits across that boundary.
        Tracks.Reset();
        ClearEffects();
    }
    if (Tick==AnimationTick) return;
    AnimationTick=Tick;
    AdvanceEffects();
    for (auto& Pair:Tracks)
    {
        const auto& Frame=Poses.FindChecked(Pair.Key);
        const auto Before=Pair.Value.Offset;
        SampleMotion(Pair.Value,*Profiles.FindChecked(Frame.Key));
        if (!Before.Equals(Pair.Value.Offset)) Render(Pair.Key,Frame);
    }
}

void ARTSVisuals::AdvanceRemote(double Ticks)
{
    if (Profiles.IsEmpty() && Bursts.IsEmpty()) return;
    RemoteFraction+=Ticks;
    const auto Whole=uint64(RemoteFraction);
    RemoteFraction-=Whole;
    SetAnimationTick(AnimationTick+Whole);
}

void ARTSVisuals::EnableAnimations(bool Enabled)
{
    if (AnimationsEnabled==Enabled) return;
    AnimationsEnabled=Enabled;
    for (auto& Pair:Tracks)
    {
        const auto& Frame=Poses.FindChecked(Pair.Key);
        Pair.Value.State=ERTSMotion::Idle;
        Pair.Value.Start=AnimationTick;
        SampleMotion(Pair.Value,*Profiles.FindChecked(Frame.Key));
        Render(Pair.Key,Frame);
    }
}

FString ARTSVisuals::AnimationStatus(uint64 Id) const
{
    const auto* Track=Tracks.Find(Id);
    if (!Track) return TEXT("unavailable");
    if (!AnimationsEnabled) return TEXT("disabled");
    const auto& Profile=*Profiles.FindChecked(Poses.FindChecked(Id).Key);
    const auto* Clip=Profile.Find(Track->State);
    return FString::Printf(TEXT("%s state=%s age=%llu offset=%.2f"),*Profile.AnimationId,
        Clip ? *StaticEnum<ERTSMotion>()->GetNameStringByValue(int64(Track->State)) : TEXT("Rest"),
        static_cast<unsigned long long>(AnimationTick-Track->Start),Track->Offset.GetTranslation().Size());
}

void ARTSVisuals::Sync(rts::Id Id,const rts::Entity* Entity,int32 LocalPlayer)
{
    if (!Entity)
    {
        if (Poses.Remove(Id))
        {
            ClearEffects(Id);
            Tracks.Remove(Id);
            RemoveParts(Id);
            Changed.Broadcast(Id,EChange::Removed);
        }
        return;
    }
    const auto& P=Entity->transform.position;
    const auto& Q=Entity->transform.rotation;
    const FPose Frame{Entity->key,Entity->owner==LocalPlayer,Entity->harvest.storage,
        Entity->harvest.depositKey!=0,FTransform(FQuat(Q.x,Q.y,Q.z,Q.w),FVector(P.x,P.y,P.z),
            FVector(1.,1.,Entity->site.builder ? .12+.88*Entity->site.done/Entity->site.required : 1.))};
    const auto* Prior=Poses.Find(Id);
    const bool Added=!Prior;
    if (Prior && (Prior->Key!=Frame.Key || Prior->Local!=Frame.Local ||
        Prior->Storage!=Frame.Storage || Prior->Deposit!=Frame.Deposit)) RemoveParts(Id);
    if (const auto* Asset=Profiles.Find(Frame.Key))
    {
        using M=ERTSMotion;
        const auto& Profile=**Asset;
        auto& Track=Tracks.FindOrAdd(Id);
        if (!Prior || Prior->Key!=Frame.Key || Prior->Local!=Frame.Local || Track.Health==0 ||
            Track.Discontinuity!=Entity->discontinuity)
        {
            Track=FMotion{};
            Track.Start=AnimationTick;
        }
        else
        {
            if (!Prior->Transform.GetLocation().Equals(Frame.Transform.GetLocation(),.001))
                Track.MovingUntil=AnimationTick+2;
            const bool Hit=Entity->health<Track.Health && Profile.Find(M::Hit);
            const bool Fired=Entity->nextFire>Track.NextFire && Profile.Find(M::Fire);
            if (AnimationsEnabled && (Hit || Fired))
            {
                Track.State=Hit ? M::Hit : M::Fire;
                Track.Start=AnimationTick;
            }
        }
        Track.Discontinuity=Entity->discontinuity;
        Track.Health=Entity->health;
        Track.NextFire=Entity->nextFire;
        Track.Activity=Entity->site.builder ? M::Build :
            !Entity->production.orders.empty() && !Entity->production.blocked ? M::Produce :
            Entity->harvest.source ? M::Harvest : M::Idle;
        SampleMotion(Track,Profile);
    }
    else Tracks.Remove(Id);
    Poses.Add(Id,Frame);
    Render(Id,Frame);
    if (Presentation.IsValid() && Presentation->HasCues()) Observe(Id,*Entity,Frame.Transform);
    Changed.Broadcast(Id,Added ? EChange::Added : EChange::Updated);
}

void ARTSVisuals::Render(rts::Id Id,const FPose& Frame)
{
    double Scale;
    auto* MeshOverride=Resolve(Frame.Key,Scale);
    auto Pose=Frame.Transform;
    Pose.SetScale3D(Pose.GetScale3D()*Scale);
    const auto* Motion=Tracks.Find(Id);
    const auto BodyPose=Motion ? Motion->Offset*Pose : Pose;
    if (auto* Parts=Entries.Find(Id))
    {
        for (const auto& Part:*Parts)
            Part.Batch->UpdateInstanceTransformById(Part.Handle,Part.Local*(Part.Body ? BodyPose : Pose),true,true);
        return;
    }
    const bool Native=!Styles.Contains(Frame.Key);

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
    bool Body=true;
    auto Add=[&](UStaticMesh* Mesh,int32 Palette,FVector Offset,FVector Size,double Yaw=0.)
    {
        if (auto* Batch=BatchFor(Mesh,Palette))
        {
            const FTransform Local(FRotator(0,Yaw,0),Offset,Size);
            const auto Handle=Batch->AddInstanceById(Local*(Body ? BodyPose : Pose),true);
            NewParts.Add(FPart{Batch,Handle,Local,Body});
        }
    };
    const int32 Team=Frame.Local ? LocalTeam : OtherTeam;
    // Engine primitives are 100 cm across. The root is the ground contact point.
    if (MeshOverride)
    {
        const auto* Style=Presentation.IsValid() ? Presentation->FindStyle(Frame.Key) : nullptr;
        if (!Style || Style->Mesh.Get()!=MeshOverride) Style=Styles.Find(Frame.Key);
        const bool Themed=Style && Style->Mesh.Get()==MeshOverride;
        const double Z=Themed && Style->bAlignToGround ? -MeshOverride->GetBoundingBox().Min.Z : 0.;
        Add(MeshOverride,Themed && Style->bTeamTint ? Team : INDEX_NONE,FVector(0.,0.,Z),FVector::OneVector);
    }
    // Only the native catalog reserves these keys. Authored styles retain their fallback.
    else if (Native && Frame.Key==3)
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
    else if (Native && Frame.Key==4)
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
    else if (Native && Frame.Key==5)
    {
        Add(Cube,Hull,{0,0,42},{2.,1.62,.72});
        for (int32 Side : {-1,1})
            Add(Cube,Trim,{0,Side*94.,35},{2.4,.38,.62});
        Add(Cylinder,Team,{0,0,87},{1.54,1.54,.24});
        Add(Cylinder,Trim,{0,0,112},{1.33,1.33,.33});
        Add(Cube,Lamp,{107,0,120},{1.36,.16,.16});
        Add(Cube,Hull,{167,0,120},{.4,.28,.28});
    }
    else if (Native && (Frame.Key==11 || Frame.Key==12))
    {
        if (Frame.Key==12)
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
    else if (Native && Frame.Storage)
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
    else if (Native && Frame.Deposit)
    {
        Add(Cylinder,Trim,{0,0,12},{2.,2.,.24});
        for (int32 Side : {-1,1})
            Add(Cylinder,Hull,{Side*55.,0,46},{.58,.58,.72});
        Add(Cylinder,Frame.Key==6 ? Hull : Lamp,{0,0,72},{.85,.85,1.24});
        Add(Cylinder,Lamp,{0,0,138},{.86,.86,.1});
        return;
    }
    else if (Frame.Key==2)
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
    Body=false;
    // Team-colored chevron points down the local +X axis.
    for (int32 Side : {-1,1})
        Add(Cube,Team,{190,Side*21.,8},{.66,.13,.09},-Side*42.);
}

double ARTSVisuals::LabelRadius(int32 Key) const
{
    double Scale;
    const auto* Mesh=Resolve(Key,Scale);
    const bool Large=!Styles.Contains(Key) && (Key==4 || Key==11 || Key==12);
    if (!Mesh) return Scale*(Large ? 320. : 168.);
    auto Bounds=Mesh->GetBounds();
    const auto* Style=Presentation.IsValid() ? Presentation->FindStyle(Key) : nullptr;
    if (!Style || Style->Mesh.Get()!=Mesh) Style=Styles.Find(Key);
    if (Style && Style->Mesh.Get()==Mesh && Style->bAlignToGround) Bounds.Origin.Z-=Mesh->GetBoundingBox().Min.Z;
    return Scale*(Bounds.SphereRadius+Bounds.Origin.Size());
}

int32 ARTSVisuals::InstanceCount() const
{
    int32 Total=0;
    for (const auto& Batch:Batches) Total+=Batch->GetInstanceCount();
    return Total;
}

#if WITH_DEV_AUTOMATION_TESTS
// Let the real streamable manager finish while the test world has no simulation tick.
class FRTSWaitForPresentation final : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;
    ARTSVisuals* View;
    TSharedRef<int32> Loads;
    const double Deadline=FPlatformTime::Seconds()+15.;
public:
    FRTSWaitForPresentation(FAutomationTestBase* InTest,ARTSVisuals* InView,TSharedRef<int32> InLoads)
        : Test(InTest),View(InView),Loads(InLoads) {}
    virtual bool Update() override
    {
        if (!*Loads && FPlatformTime::Seconds()<Deadline) return false;
        Test->TestEqual(TEXT("One completion for a shared path"),*Loads,1);
        Test->TestEqual(TEXT("Late load retains only current IDs"),View->Count(),1);
        Test->TestEqual(TEXT("Late mesh plus team markers"),View->InstanceCount(),3);
        View->GetWorld()->DestroyWorld(false);
        return true;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSPresentationTest,"RTS.Foundation.Presentation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSPresentationTest::RunTest(const FString& Parameters)
{
    FRTSPresentationProfile Profile;
    auto& Style=Profile.Overrides.AddDefaulted_GetRef();
    Style.TypeKey=3;
    Style.Scale=2.;
    TestTrue(TEXT("Scale-only style"),Profile.Validate().IsEmpty());
    auto Invalid=Profile;
    Invalid.Overrides.Add(Style);
    TestFalse(TEXT("Duplicate style rejected"),Invalid.Validate().IsEmpty());
    Invalid=Profile;
    Invalid.Overrides[0].Scale=0.;
    TestFalse(TEXT("Invalid scale rejected"),Invalid.Validate().IsEmpty());
    Invalid.Overrides[0].Scale=1.;
    Invalid.Overrides[0].TypeKey=0;
    TestFalse(TEXT("Invalid key rejected"),Invalid.Validate().IsEmpty());

    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!TestNotNull(TEXT("Presentation world"),World)) return false;
    auto* System=World->GetSubsystem<URTSPresentationSubsystem>();
    auto* Live=World->SpawnActor<ARTSVisuals>();
    auto* Replay=World->SpawnActor<ARTSVisuals>();
    if (TestNotNull(TEXT("World subsystem"),System) && TestNotNull(TEXT("Live"),Live) &&
        TestNotNull(TEXT("Replay"),Replay))
    {
        using Change=ARTSVisuals::EChange;
        TArray<Change> Events;
        Live->Changed.AddLambda([&](rts::Id Id,Change Kind){ if (Id==9) Events.Add(Kind); });
        rts::Entity Unit{7,3,0,0};
        Live->Sync(9,&Unit,7);
        const int32 DefaultCount=Live->InstanceCount();
        TestTrue(TEXT("Native fallback"),DefaultCount>3);
        System->ApplyProfile(Profile);
        TestEqual(TEXT("Scale applies to existing type"),Live->LabelRadius(3),336.);
        TestEqual(TEXT("Native shape retained"),Live->InstanceCount(),DefaultCount);
        TestEqual(TEXT("Unrelated type unchanged"),Live->LabelRadius(4),320.);
        Replay->Sync(9,&Unit,7);
        Unit.transform.position.x=500.;
        Live->Sync(9,&Unit,7);
        Live->Sync(9,nullptr,7);
        Live->Sync(9,nullptr,7);
        Style.Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        System->ApplyProfile(Profile);
        TestEqual(TEXT("Replay rebuilt in place"),Replay->InstanceCount(),3);
        TestEqual(TEXT("Removed pose stays absent"),Live->InstanceCount(),0);
        Live->Sync(9,&Unit,7);
        TestEqual(TEXT("New view uses cached style"),Live->InstanceCount(),3);
        System->ApplyProfile({});
        TestEqual(TEXT("Reset restores fallback"),Live->InstanceCount(),DefaultCount);
        TestTrue(TEXT("Cosmetic refresh emits no extra view changes"),
            Events==TArray<Change>{Change::Added,Change::Updated,Change::Removed,Change::Added});
        Live->Changed.Clear();
        Replay->Destroy();
        System->ApplyProfile(Profile);
        TestEqual(TEXT("Independent live presenter"),Live->InstanceCount(),3);

        const FSoftObjectPath Path(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        auto Loads=MakeShared<int32>(0);
        System->Changed.AddLambda([Path,Loads](const FSoftObjectPath& Asset){
            if (Asset==Path) ++*Loads;
        });
        Style.Mesh=TSoftObjectPtr<UStaticMesh>(Path);
        System->ApplyProfile(Profile);
        System->RequestMesh(Style.Mesh);
        Live->Sync(10,&Unit,7);
        Live->Sync(10,nullptr,7);
        ADD_LATENT_AUTOMATION_COMMAND(FRTSWaitForPresentation(this,Live,Loads));
        return true;
    }
    World->DestroyWorld(false);
    return !HasAnyErrors();
}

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
