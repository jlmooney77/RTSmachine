#include "RTSEntityCatalog.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSExampleAsset.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"

namespace RTSCompositionExamples
{
bool Create()
{
    using RTSExamples::Save;
    TArray<URTSCapabilityDefinition*> Parts;
    const TCHAR* Names[]={TEXT("Treads"),TEXT("Extractor"),TEXT("ToolArm"),TEXT("PulseGun"),
        TEXT("AssemblyLine"),TEXT("OrePocket"),TEXT("ReceivingDock"),TEXT("FoundationPad")};
    for (int32 I=0;I<8;++I)
    {
        const FString Id=Names[I];
        if (!Save<URTSCapabilityDefinition>(TEXT("Capabilities"),Id,[&](auto& Asset){
            Asset.CapabilityId=Id;
            Asset.Kind=static_cast<ERTSPartKind>(I);
        })) return false;
        auto* Part=LoadObject<URTSCapabilityDefinition>(nullptr,*(TEXT("/Game/Capabilities/")+Id+TEXT(".")+Id));
        if (!Part) return false;
        Parts.Add(Part);
    }
    TArray<URTSCatalogEntity*> Types;
    const TCHAR* Entities[]={TEXT("FieldRig"),TEXT("RelayForge"),TEXT("AlloyVein"),TEXT("FieldDock")};
    const int32 Keys[]={407,301,509,612};
    for (int32 I=0;I<4;++I)
    {
        const FString Id=Entities[I];
        if (!Save<URTSCatalogEntity>(TEXT("Entities"),Id,[&](URTSCatalogEntity& Type){
            Type.EntityId=Id;
            Type.DisplayName=FText::FromString(FName::NameToDisplayString(Id,false));
            Type.Key=Keys[I];
            Type.LifetimeTicks=0;
            Type.SpawnPosition=FVector((I-1)*550.,0.,0.);
            Type.VisualMesh=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cube.Cube")));
            if (I<2) Type.Costs.AddDefaulted_GetRef().Amount=I ? 120 : 50;
            switch (I)
            {
            case 0: Type.Capabilities={Parts[0],Parts[1],Parts[2],Parts[3]}; break;
            case 1:
                Type.Product=Types[0];
                Type.Capabilities={Parts[3],Parts[4],Parts[7]};
                Type.MaxHealth=600;
                Type.VisualScale=2.;
                break;
            case 2: Type.Capabilities={Parts[5]}; break;
            case 3: Type.Capabilities={Parts[6]}; break;
            }
        })) return false;
        auto* Entity=LoadObject<URTSCatalogEntity>(nullptr,*(TEXT("/Game/Entities/")+Id+TEXT(".")+Id));
        if (!Entity) return false;
        Types.Add(Entity);
    }
    if (!Save<URTSEntityCatalog>(TEXT("EntityCatalogs"),TEXT("ComposedFleet"),[&](auto& Catalog){
        Catalog.CatalogId=TEXT("ComposedFleet");
        Catalog.Types={Types[1],Types[0],Types[2],Types[3]};
        Catalog.AdditionalStarts.Add(FVector(0.,1600.,0.));
    })) return false;
    if (!Save<URTSGameDefinition>(TEXT("Games"),TEXT("AssemblyLab"),[](auto& Game){
        Game.GameId=TEXT("AssemblyLab");
        Game.DisplayName=FText::FromString(TEXT("Assembly lab"));
        Game.DefaultEntry=TEXT("Field");
        auto& Entry=Game.Entries.AddDefaulted_GetRef();
        Entry.EntryId=Game.DefaultEntry;
        Entry.TargetId=TEXT("ComposedFleet");
        Entry.Target=ERTSGameTarget::Catalog;
        Entry.Access=ERTSGameAccess::Either;
    })) return false;
    return Save<URTSGameManifest>(TEXT("Manifests"),TEXT("AssemblyKit"),[](auto& Root){
        Root.ManifestId=TEXT("AssemblyKit");
        Root.Title=FText::FromString(TEXT("Assembly kit"));
        Root.DefaultGame=TEXT("AssemblyLab");
        Root.GameIds.Add(Root.DefaultGame);
    });
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSCompositionTest,"RTS.Foundation.Composition",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSCompositionTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateComposition")) && !RTSCompositionExamples::Create()) return false;
    const URTSEntityCatalog* Catalog=nullptr;
    const FString Problem=URTSEntityCatalog::Resolve(TEXT("ComposedFleet"),Catalog);
    if (!TestEqual(TEXT("Resolve"),Problem,FString()) || !Catalog || Catalog->Types.Num()!=4) return false;
    TestEqual(TEXT("Registry"),URTSGameManifest::RequiredRegistry(TEXT("AssemblyKit")).Len(),32);
    auto* Draft=DuplicateObject<URTSEntityCatalog>(Catalog,GetTransientPackage());
    auto* Forge=DuplicateObject<URTSCatalogEntity>(CastChecked<URTSCatalogEntity>(Catalog->Types[0]),Draft);
    auto* Rig=DuplicateObject<URTSCatalogEntity>(CastChecked<URTSCatalogEntity>(Catalog->Types[1]),Draft);
    if (Rig->Capabilities.Num()!=4 || Forge->Capabilities.Num()!=3) return false;
    Draft->Types[0]=Forge;
    Draft->Types[1]=Rig;
    TestFalse(TEXT("Foreign product with matching key"),Draft->ValidateCatalog().IsEmpty());
    Forge->Product=Rig;
    Rig->Key=876;
    Rig->Capabilities.Swap(0,3);
    TestEqual(TEXT("Remapped catalog"),Draft->ValidateCatalog(),FString());
    TestEqual(TEXT("Product follows entity"),Draft->Types[0]->ToDefinition().attributes.productKey,876);
    TestEqual(TEXT("Shared weapon"),Rig->ToDefinition().attributes.damage,Forge->ToDefinition().attributes.damage);
    TestTrue(TEXT("Mobile worker"),Rig->ToDefinition().supports(rts::Capability::Gather));
    TestEqual(TEXT("Stock"),Draft->Types[2]->ToDefinition().stock,400);
    TestTrue(TEXT("Storage"),Draft->Types[3]->ToDefinition().storage);
    Forge->Capabilities.Add(Rig->Capabilities[3]);
    TestFalse(TEXT("Mobile factory"),Forge->ValidateEntity().IsEmpty());
    Forge->Capabilities.Pop();
    Rig->Damage=1;
    TestFalse(TEXT("Flat conflict"),Rig->ValidateEntity().IsEmpty());
    Rig->Damage=0;
    Rig->Capabilities.Add(Rig->Capabilities[0].Get());
    TestFalse(TEXT("Duplicate kind"),Rig->ValidateEntity().IsEmpty());
    Rig->Capabilities.Pop();
    Rig->Capabilities.Pop();
    TestFalse(TEXT("Stationary worker"),Rig->ValidateEntity().IsEmpty());
    Rig->Capabilities.Add(nullptr);
    TestFalse(TEXT("Missing capability"),Rig->ValidateEntity().IsEmpty());
    auto* Part=NewObject<URTSCapabilityDefinition>();
    Part->CapabilityId=TEXT("pulsegun");
    Rig->Capabilities.Last()=Part;
    TestFalse(TEXT("Duplicate ID"),Rig->ValidateEntity().IsEmpty());
    Part->CapabilityId=TEXT("Track");
    Part->SpeedCmPerSecond=0;
    rts::Definition Prior{42,0};
    TestFalse(TEXT("Invalid speed"),Rig->Compose(Prior).IsEmpty());
    TestEqual(TEXT("Failure is atomic"),Prior.key,42);
    return true;
}
#endif
