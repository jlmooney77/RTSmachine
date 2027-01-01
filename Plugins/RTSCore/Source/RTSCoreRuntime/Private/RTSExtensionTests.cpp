#include "RTSEntityCatalog.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSExtensionsTest,"RTS.Foundation.Extensions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSExtensionsTest::RunTest(const FString&)
{
    struct FProbe final : IRTSConversionProvider
    {
        bool Compile(const TMap<FString,int32>&,rts::Conversion& Rate) const override
        {
            Rate.input=1;
            Rate.output=2;
            Rate.units=4;
            Rate.yield=1;
            return true;
        }
    } Probe,Other;
    FRTSExtensionSpec Spec;
    Spec.Provider=TEXT("Probe912");
    Spec.CommandId=41;
    rts::Conversions Rates;
    TestFalse(TEXT("Unknown API"),FRTSExtensions::Register(Spec.Provider,2,1,Probe));
    if (!TestTrue(TEXT("Registration"),FRTSExtensions::Register(Spec.Provider,1,1,Probe))) return false;
    TestFalse(TEXT("Conflicting owner"),FRTSExtensions::Register(TEXT("probe912"),1,1,Other));
    TestFalse(TEXT("Foreign removal"),FRTSExtensions::Unregister(Spec.Provider,Other));
    TestTrue(TEXT("Compiled"),FRTSExtensions::Compile({Spec},Rates).IsEmpty() && Rates.count(-41)==1);
    TestFalse(TEXT("Collision"),FRTSExtensions::Compile({Spec,Spec},Rates).IsEmpty());
    Spec.Revision=2;
    TestFalse(TEXT("Unsupported revision"),FRTSExtensions::Compile({Spec},Rates).IsEmpty());
    TestTrue(TEXT("Removal"),FRTSExtensions::Unregister(Spec.Provider,Probe));
    Spec.Revision=1;
    Spec.bRequired=true;
    TestFalse(TEXT("Required missing"),FRTSExtensions::Compile({Spec},Rates).IsEmpty());
    TestTrue(TEXT("Previous result intact"),Rates.count(-41)==1);
    Spec.bRequired=false;
    TestTrue(TEXT("Optional missing"),FRTSExtensions::Compile({Spec},Rates).IsEmpty() && Rates.empty());

    const bool Create=FParse::Param(FCommandLine::Get(),TEXT("RTSCreateExtensions"));
    if (Create)
    {
        const URTSEntityCatalog* Market=nullptr;
        if (!URTSEntityCatalog::Resolve(TEXT("Market2"),Market).IsEmpty()) return false;
        Spec.Provider=TEXT("Exchange");
        Spec.Parameters={{TEXT("Input"),1},{TEXT("Output"),2},{TEXT("Units"),20},{TEXT("Yield"),7},{TEXT("Batches"),2}};
        if (!RTSExamples::Save<URTSEntityCatalog>(TEXT("EntityCatalogs"),TEXT("ExchangeDesk"),[&](auto& Asset){
            Asset.CatalogId=TEXT("ExchangeDesk");
            Asset.Types=Market->Types;
            Asset.Resources=Market->Resources;
            Asset.PriceOverrides=Market->PriceOverrides;
            Asset.AdditionalStarts=Market->AdditionalStarts;
            Asset.Extensions.Add(Spec);
        })) return false;
        if (!RTSExamples::Save<URTSGameDefinition>(TEXT("Games"),TEXT("ExtensionLab"),[](auto& Game){
            Game.GameId=TEXT("ExtensionLab");
            Game.DisplayName=FText::FromString(TEXT("Extension lab"));
            Game.DefaultEntry=TEXT("Desk");
            auto& Entry=Game.Entries.AddDefaulted_GetRef();
            Entry.EntryId=Game.DefaultEntry;
            Entry.Target=ERTSGameTarget::Catalog;
            Entry.TargetId=TEXT("ExchangeDesk");
            Entry.Access=ERTSGameAccess::Either;
        })) return false;
        if (!RTSExamples::Save<URTSGameManifest>(TEXT("Manifests"),TEXT("ExtensionKit"),[](auto& Root){
            Root.ManifestId=TEXT("ExtensionKit");
            Root.Title=FText::FromString(TEXT("Extension kit"));
            Root.DefaultGame=TEXT("ExtensionLab");
            Root.GameIds.Add(Root.DefaultGame);
        })) return false;
    }
    const URTSEntityCatalog* Desk=nullptr;
    if (!URTSEntityCatalog::Resolve(TEXT("ExchangeDesk"),Desk).IsEmpty() || Desk->Extensions.Num()!=1) return false;
    TestEqual(TEXT("Manifest"),URTSGameManifest::RequiredRegistry(TEXT("ExtensionKit")).Len(),32);
    TestEqual(TEXT("Catalog"),Desk->ValidateCatalog(),FString());
    if (!FRTSExtensions::Compile(Desk->Extensions,Rates).IsEmpty()) return false;
    if (Rates.empty()) return !Create && !FModuleManager::Get().IsModuleLoaded(TEXT("RTSExchange"));
    TestTrue(TEXT("Exchange batch"),Rates.count(-41) && Rates.at(-41).units==40 && Rates.at(-41).yield==14);
    Spec=Desk->Extensions[0];
    Spec.Parameters.Add(TEXT("Batches"),MAX_int32);
    TestFalse(TEXT("Overflow"),FRTSExtensions::Compile({Spec},Rates).IsEmpty());
    Spec.Parameters.Add(TEXT("Batches"),0);
    TestFalse(TEXT("Zero"),FRTSExtensions::Compile({Spec},Rates).IsEmpty());
    return true;
}
#endif
