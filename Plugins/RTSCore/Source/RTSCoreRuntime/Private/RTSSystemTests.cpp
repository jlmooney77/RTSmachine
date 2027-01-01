#include "RTSGameManifest.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSRuntime.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSSystemPolicyTest,"RTS.Foundation.Systems",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSSystemPolicyTest::RunTest(const FString&)
{
    const FString Quiet=TEXT("QuietWorkshop"),Manual=TEXT("ManualDefense"),Basic=TEXT("BasicBattle");
    for (const FString& Id:{Quiet,Manual,Basic})
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateSystems")))
        {
            if (!RTSExamples::Save<URTSGameManifest>(TEXT("Manifests"),Id,[&](auto& Asset){
                Asset.ManifestId=Id;
                Asset.Title=FText::FromString(Id);
                Asset.DefaultGame=Id==Quiet?TEXT("EffectsLab"):TEXT("IronFront");
                Asset.GameIds.Add(Asset.DefaultGame);
                Asset.bEnableCombat=Id!=Quiet;
                Asset.bEnableAbilities=Id==Manual;
                Asset.bEnableAI=Id==Basic;
                if (Id==Quiet) Asset.Dependencies.AddDefaulted_GetRef().ManifestId=TEXT("NorthPack");
            })) return false;
        }
        rts::SystemPolicy Policy;
        const FString Registry=URTSGameManifest::RequiredRegistry(Id,&Policy);
        if (!TestEqual(TEXT("Registry available"),Registry.Len(),32)) return false;
        TestEqual(*Id,Policy.mask(),Id==Quiet?0u:Id==Manual?3u:5u);
    }
    auto* Source=LoadObject<URTSGameManifest>(nullptr,TEXT("/Game/Manifests/QuietWorkshop.QuietWorkshop"));
    if (!TestNotNull(TEXT("Workshop"),Source)) return false;
    auto* Draft=DuplicateObject<URTSGameManifest>(Source,GetTransientPackage());
    Draft->bEnableAI=true;
    TestFalse(TEXT("AI needs combat"),Draft->ValidateManifest().IsEmpty());
    Draft->bEnableAI=false;
    Draft->bEnableAbilities=true;
    TestTrue(TEXT("Abilities need combat"),Draft->RegistryId().IsEmpty());
    Draft->bEnableCombat=true;
    TestFalse(TEXT("Policy participates in admission"),
        URTSGameManifest::Compatible(Source->RegistryId(),Draft->RegistryId()));
    rts::SystemPolicy Legacy;
    TestTrue(TEXT("Legacy defaults"),!URTSGameManifest::RequiredRegistry(TEXT("AllianceKit"),&Legacy).IsEmpty()
        && Legacy.standard());
    return true;
}
#endif
