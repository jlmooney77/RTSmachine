#include "RTSAnimation.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSEntityCatalog.h"
#include "RTSExampleAsset.h"
#include "RTSVisuals.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace RTSMotionExamples
{
bool Create()
{
    using M=ERTSMotion;
    for (const bool Mobile:{true,false})
    {
        const FString Name=Mobile ? TEXT("ScoutMotion") : TEXT("FactoryMotion");
        if (!RTSExamples::Save<URTSAnimationProfile>(TEXT("Animations"),Name,[&](URTSAnimationProfile& Profile)
        {
            Profile.AnimationId=Name;
            auto Add=[&](M State,int32 Duration,FVector Offset,FRotator Rotation)
            {
                auto& Clip=Profile.Clips.AddDefaulted_GetRef();
                Clip.State=State;
                Clip.DurationTicks=Duration;
                Clip.TravelCm=Offset;
                Clip.Rotation=Rotation;
            };
            if (Mobile)
            {
                Add(M::Idle,40,{0,0,5},{0,0,0});
                Add(M::Move,10,{0,0,12},{-8,0,0});
                Add(M::Harvest,16,{6,0,4},{-14,0,0});
                Add(M::Fire,8,{-26,0,6},{10,0,0});
            }
            else
            {
                Add(M::Produce,12,{0,0,8},{0,12,0});
                Add(M::Build,18,{0,0,5},{0,-5,0});
            }
            Add(M::Hit,6,{0,0,4},{0,0,8});
        })) return false;
        auto* Profile=LoadObject<URTSAnimationProfile>(nullptr,*(TEXT("/Game/Animations/")+Name+TEXT(".")+Name));
        if (!Profile) return false;
        for (const FString& Type:{FString(TEXT("Surveyor")),FString(TEXT("Fabricator")),FString(TEXT("AssemblyBay"))})
        {
            if (Mobile==(Type==TEXT("AssemblyBay"))) continue;
            const FString Path=TEXT("/Game/Entities/")+Type;
            auto* Entity=LoadObject<URTSCatalogEntity>(nullptr,*(Path+TEXT(".")+Type));
            if (!Entity) return false;
            if (Entity->Animation) continue;
            Entity->Animation=Profile;
            FSavePackageArgs Args;
            Args.TopLevelFlags=RF_Public|RF_Standalone;
            const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
            if (!UPackage::SavePackage(Entity->GetOutermost(),Entity,*File,Args)) return false;
        }
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSAnimationTest,"RTS.Foundation.Animation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSAnimationTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateMotionExamples")) && !RTSMotionExamples::Create())
    {
        AddError(TEXT("Failed to create motion examples"));
        return false;
    }
    auto* Type=LoadObject<URTSCatalogEntity>(nullptr,TEXT("/Game/Entities/Surveyor.Surveyor"));
    if (!TestTrue(TEXT("Valid mobile animation"),Type && Type->Animation && Type->ValidateEntity().IsEmpty())) return false;
    auto* Draft=DuplicateObject<URTSAnimationProfile>(Type->Animation.Get(),GetTransientPackage());
    const auto Copy=Draft->Clips[0];
    Draft->Clips.Add(Copy);
    TestFalse(TEXT("Duplicate state"),Draft->ValidateAnimation().IsEmpty());
    Draft->Clips.Pop();
    Draft->Clips[0].DurationTicks=0;
    TestFalse(TEXT("Zero duration"),Draft->ValidateAnimation().IsEmpty());
    Draft->Clips[0]=Copy;
    Draft->Clips[0].TravelCm.X=201;
    TestFalse(TEXT("Travel bound"),Draft->ValidateAnimation().IsEmpty());
    const auto* Shot=Type->Animation->Find(ERTSMotion::Fire);
    if (!TestNotNull(TEXT("Recoil clip"),Shot)) return false;
    TestTrue(TEXT("Recoil and rest"),Shot->Sample(2).GetTranslation().X < -20 &&
        Shot->Sample(8).Equals(FTransform::Identity));
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!TestNotNull(TEXT("World"),World)) return false;
    if (auto* View=World->SpawnActor<ARTSVisuals>())
    {
        View->Configure(*Type);
        rts::Entity Unit{1,Type->Key,0,0};
        Unit.nextFire=12;
        auto Expect=[&](const TCHAR* State)
        {
            View->Sync(1,&Unit,1);
            TestTrue(State,View->AnimationStatus(1).Contains(State));
        };
        Expect(TEXT("state=Idle"));
        Unit.transform.position.x=50;
        Expect(TEXT("state=Move"));
        View->SetAnimationTick(3);
        Unit.harvest.source=5;
        Expect(TEXT("state=Harvest"));
        Unit.nextFire=19;
        Expect(TEXT("state=Fire"));
        View->SetAnimationTick(5);
        TestFalse(TEXT("Recoil applied"),View->AnimationStatus(1).Contains(TEXT("offset=0.00")));
        View->EnableAnimations(true);
        TestTrue(TEXT("Re-enabling leaves active shot alone"),View->AnimationStatus(1).Contains(TEXT("state=Fire")));
        const FVector Eye(50.,0.,500.);
        double Moving=10000.,Still=10000.;
        TestTrue(TEXT("Pick during recoil"),View->HitParts(1,Eye,-FVector::UpVector,Moving));
        Unit.health=80;
        Expect(TEXT("state=Hit"));
        View->EnableAnimations(false);
        TestTrue(TEXT("Pick at rest"),View->HitParts(1,Eye,-FVector::UpVector,Still));
        TestEqual(TEXT("Identical selection depth"),Moving,Still);
        View->EnableAnimations(true);
        Unit.health=60;
        Expect(TEXT("state=Hit"));
        View->SetAnimationTick(11);
        Expect(TEXT("state=Harvest"));
        View->SetAnimationTick(1,true);
        Unit.harvest.source=0;
        Unit.health=40;
        Expect(TEXT("state=Idle"));
        View->AdvanceRemote(2.5);
        TestTrue(TEXT("Remote ticks"),View->AnimationStatus(1).Contains(TEXT("age=2")));
        ++Unit.discontinuity;
        Unit.transform.position.x+=400.;
        Unit.nextFire=200;
        Expect(TEXT("state=Idle"));
        View->Sync(1,nullptr,1);
        TestEqual(TEXT("No motion after removal"),View->AnimationStatus(1),FString(TEXT("unavailable")));
        TestEqual(TEXT("No instances"),View->InstanceCount(),0);
        auto* Factory=LoadObject<URTSCatalogEntity>(nullptr,TEXT("/Game/Entities/AssemblyBay.AssemblyBay"));
        if (TestTrue(TEXT("Factory profile"),Factory && Factory->Animation))
        {
            View->Configure(*Factory);
            Unit.key=Factory->Key;
            Unit.site={2,10,60};
            Expect(TEXT("state=Build"));
            Unit.site={};
            Unit.production.orders.push_back(1);
            Expect(TEXT("state=Produce"));
            Unit.production.blocked=true;
            Expect(TEXT("state=Rest"));
        }
    }
    else AddError(TEXT("No presenter"));
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
