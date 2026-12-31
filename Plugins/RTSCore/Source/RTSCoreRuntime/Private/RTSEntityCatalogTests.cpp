#include "RTSEntityCatalog.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSExampleAsset.h"
#include "RTSGameDefinition.h"
#include "RTSVisuals.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace RTSCatalogExamples
{
bool Create()
{
    using RTSExamples::Save;
    TArray<URTSCatalogEntity*> Types;
    const TCHAR* Ids[]={TEXT("AssemblyBay"),TEXT("Surveyor"),TEXT("Fabricator"),TEXT("OreSeam"),TEXT("TransferHub")};
    for (int32 I=0;I<5;++I)
    {
        const FString Id=Ids[I];
        if (!Save<URTSCatalogEntity>(TEXT("Entities"),Id,[&](URTSCatalogEntity& Type)
        {
            Type.Key=101+I;
            Type.EntityId=Id;
            Type.DisplayName=FText::FromString(FName::NameToDisplayString(Id,false));
            Type.LifetimeTicks=0;
            Type.SpawnPosition=FVector(I*550.,0.,0.);
            Type.bStationary=I==0 || I>=3;
            Type.VisualScale=Type.bStationary ? 2.4 : 1.25;
            const FString Shape=I==1 ? TEXT("Cone") : I==2 ? TEXT("Sphere") : I==3 ? TEXT("Cylinder") : TEXT("Cube");
            Type.VisualMesh=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/")+Shape+TEXT(".")+Shape));
            switch (I)
            {
                case 0:
                    Type.Description=FText::FromString(TEXT("Trains surveyors"));
                    Type.MaxHealth=700;
                    Type.ProductKey=102;
                    Type.ProductionTicks=12;
                    Type.BuildWork=60;
                    Type.FootprintHalfWidth=170;
                    Type.Costs.AddDefaulted_GetRef().Amount=150;
                    break;
                case 1:
                    Type.Description=FText::FromString(TEXT("Fast ranged scout"));
                    Type.SpeedCmPerSecond=640;
                    Type.MaxHealth=90;
                    Type.Damage=12;
                    Type.RangeCm=650;
                    Type.CooldownTicks=16;
                    Type.Costs.AddDefaulted_GetRef().Amount=75;
                    break;
                case 2:
                    Type.CargoCapacity=40;
                    Type.GatherRate=4;
                    Type.BuildRate=3;
                    break;
                case 3:
                    Type.DepositKey=1;
                    Type.InitialStock=250;
                    break;
                case 4: Type.bStorage=true; break;
            }
        })) return false;
        auto* Saved=LoadObject<URTSCatalogEntity>(nullptr,*(TEXT("/Game/Entities/")+Id+TEXT(".")+Id));
        if (!Saved) return false;
        Types.Add(Saved);
    }
    if (!Save<URTSEntityCatalog>(TEXT("EntityCatalogs"),TEXT("Workshop"),[&](URTSEntityCatalog& Catalog)
    {
        Catalog.CatalogId=TEXT("Workshop");
        for (auto* Type:Types) Catalog.Types.Add(Type);
        Catalog.AdditionalStarts.Add(FVector(0.,1600.,0.));
    })) return false;
    return Save<URTSGameDefinition>(TEXT("Games"),TEXT("FoundryLab"),[](URTSGameDefinition& Game)
    {
        Game.GameId=TEXT("FoundryLab");
        Game.DisplayName=FText::FromString(TEXT("Foundry Lab"));
        Game.ThemeId=TEXT("Glacier");
        Game.DefaultEntry=TEXT("Workshop");
        auto& Entry=Game.Entries.AddDefaulted_GetRef();
        Entry.EntryId=Game.DefaultEntry;
        Entry.Target=ERTSGameTarget::Catalog;
        Entry.TargetId=TEXT("Workshop");
        Entry.Access=ERTSGameAccess::Either;
    });
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSEntityCatalogTest,"RTS.Foundation.EntityCatalog",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSEntityCatalogTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateCatalogExamples")) && !RTSCatalogExamples::Create())
    {
        AddError(TEXT("Failed to create catalog examples"));
        return false;
    }
    FString Options;
    const FString Error=URTSGameDefinition::ResolveLaunch(TEXT("?RTSGame=FoundryLab"),TEXT(""),false,Options);
    if (!Error.IsEmpty()) { AddError(Error); return false; }
    TestTrue(TEXT("Catalog selected"),Options.EndsWith(TEXT("?RTSCatalog=Workshop")));
    TestFalse(TEXT("Reject competing selectors"),URTSGameDefinition::ResolveLaunch(
        TEXT("?RTSGame=FoundryLab?RTSCatalog=Other"),TEXT(""),true,Options).IsEmpty());
    const URTSEntityCatalog* Source=nullptr;
    if (!TestTrue(TEXT("Catalog lookup"),URTSEntityCatalog::Resolve(TEXT("workshop"),Source).IsEmpty() &&
        Source && Source->Types.Num()==5)) return false;
    auto* Copy=DuplicateObject<URTSEntityCatalog>(Source,GetTransientPackage());
    auto* Factory=DuplicateObject<URTSCatalogEntity>(CastChecked<URTSCatalogEntity>(Source->Types[0]),GetTransientPackage());
    Copy->Types[0]=Factory;
    Factory->ProductKey=999;
    TestFalse(TEXT("Unknown product"),Copy->ValidateCatalog().IsEmpty());
    Factory->ProductKey=104;
    TestFalse(TEXT("Stationary product"),Copy->ValidateCatalog().IsEmpty());
    Factory->ProductKey=103;
    TestFalse(TEXT("Unpriced product"),Copy->ValidateCatalog().IsEmpty());
    Factory->ProductKey=102;
    Factory->VisualScale=0.;
    TestFalse(TEXT("Scale"),Copy->ValidateCatalog().IsEmpty());
    Factory->VisualScale=1.;
    Factory->GatherRate=1;
    TestFalse(TEXT("Stationary harvester"),Copy->ValidateCatalog().IsEmpty());
    Factory->GatherRate=0;
    Factory->EntityId=TEXT("surveyor");
    TestFalse(TEXT("Duplicate ID"),Copy->ValidateCatalog().IsEmpty());
    Factory->EntityId=TEXT("Variant");
    TestTrue(TEXT("Valid variant"),Copy->ValidateCatalog().IsEmpty());
    Factory->Key=102;
    TestFalse(TEXT("Duplicate key"),Copy->ValidateCatalog().IsEmpty());
    Factory->Key=101;
    Copy->AdditionalStarts.Add(Factory->SpawnPosition);
    TestFalse(TEXT("Duplicate start"),Copy->ValidateCatalog().IsEmpty());
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    if (!TestNotNull(TEXT("World"),World)) return false;
    if (auto* View=World->SpawnActor<ARTSVisuals>())
    {
        for (const auto& Type:Source->Types)
        {
            TestNotNull(TEXT("Model available"),Type->VisualMesh.LoadSynchronous());
            View->Configure(*Type);
            rts::Entity Unit{1,Type->Key,0,0};
            View->Sync(1,&Unit,1);
            TestEqual(TEXT("Model plus team markers"),View->InstanceCount(),3);
        }
        View->Sync(1,nullptr,1);
        TestEqual(TEXT("No orphan parts"),View->InstanceCount(),0);
    }
    else AddError(TEXT("Presenter unavailable"));
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
