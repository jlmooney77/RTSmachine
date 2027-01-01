#include "RTSGameManifest.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSRegistryTest,"RTS.Foundation.Registries",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSRegistryTest::RunTest(const FString&)
{
    const FString North=TEXT("NorthPack"),South=TEXT("SouthPack"),Root=TEXT("AllianceKit");
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateRegistries")))
    {
        for (const FString& Id:{North,South,Root})
        {
            if (!RTSExamples::Save<URTSGameManifest>(TEXT("Manifests"),Id,[&](auto& Asset){
                Asset.ManifestId=Id;
                Asset.Title=FText::FromString(Id);
                Asset.DefaultGame=Id==North?TEXT("PolarField"):Id==South?TEXT("CinderField"):TEXT("IronFront");
                Asset.GameIds.Add(Asset.DefaultGame);
                auto& Binding=Asset.Bindings.AddDefaulted_GetRef();
                Binding.LocalId=Id==Root?TEXT("Battle"):TEXT("Arena");
                Binding.GameId=Asset.DefaultGame;
                if (Id==Root)
                {
                    for (const FString& Pack:{North,South})
                        Asset.Dependencies.AddDefaulted_GetRef().ManifestId=Pack;
                }
            })) return false;
        }
    }
    auto* Asset=LoadObject<URTSGameManifest>(nullptr,TEXT("/Game/Manifests/AllianceKit.AllianceKit"));
    if (!TestNotNull(TEXT("AllianceKit"),Asset) || !TestEqual(TEXT("Imports"),Asset->Dependencies.Num(),2) ||
        !TestEqual(TEXT("Bindings"),Asset->Bindings.Num(),1)) return false;
    const FString Id=Asset->RegistryId();
    if (!TestEqual(TEXT("Valid registry"),Id.Len(),32)) return false;
    auto* Draft=DuplicateObject<URTSGameManifest>(Asset,GetTransientPackage());
    Draft->Dependencies.Swap(0,1);
    Draft->Bindings[0].LocalId=TEXT("BATTLE");
    TestEqual(TEXT("Order and case independent"),Draft->RegistryId(),Id);
    ++Draft->Revision;
    TestFalse(TEXT("Changed revision"),URTSGameManifest::Compatible(Id,Draft->RegistryId()));
    --Draft->Revision;
    Draft->Bindings[0].LocalId=TEXT("Renamed");
    TestNotEqual(TEXT("Changed mapping"),Draft->RegistryId(),Id);
    Draft->Bindings[0].GameId=TEXT("PolarField");
    TestTrue(TEXT("No foreign binding"),Draft->RegistryId().IsEmpty());
    Draft->Bindings[0].GameId=TEXT("IronFront");
    Draft->Bindings[0].LocalId=TEXT("ironfront");
    TestTrue(TEXT("Cannot shadow owned ID"),Draft->RegistryId().IsEmpty());
    Draft->Bindings[0].LocalId=TEXT("battle");
    Draft->Bindings.Add(Asset->Bindings[0]);
    TestTrue(TEXT("Case collision"),Draft->RegistryId().IsEmpty());

    FString Out;
    auto Launch=[&](const TCHAR* Game){
        return URTSGameDefinition::ResolveLaunch(FString(TEXT("?RTSManifest=AllianceKit?RTSGame="))+Game,TEXT(""),false,Out);
    };
    TestTrue(TEXT("North"),Launch(TEXT("northpack.arena")).IsEmpty() && Out.Contains(TEXT("RTSGame=PolarField?")));
    TestTrue(TEXT("South"),Launch(TEXT("SouthPack.Arena")).IsEmpty() && Out.Contains(TEXT("RTSGame=CinderField?")));
    TestTrue(TEXT("Canonical qualified"),Launch(TEXT("NorthPack.PolarField")).IsEmpty());
    for (const TCHAR* Bad:{TEXT("Arena"),TEXT("SouthPack.PolarField"),TEXT("NorthPack..Arena"),
        TEXT("ReferenceCore.PolarField"),TEXT(".Arena"),TEXT("AllianceKit.Arena")})
        TestFalse(Bad,Launch(Bad).IsEmpty());
    TestTrue(TEXT("Host"),URTSGameDefinition::ResolveLaunch(
        TEXT("?RTSManifest=AllianceKit?RTSGame=AllianceKit.Battle?RTSEntry=Duel"),TEXT(""),true,Out).IsEmpty()
        && Out.Contains(TEXT("RTSGame=IronFront?")) && Out.Contains(TEXT("RTSStrategy=CrownCrossing")));
    TestTrue(TEXT("All installed"),URTSGameManifest::Compatible(Id,URTSGameManifest::Advertise(TEXT(""))));
    FString FullOffer=Id;
    for (int32 I=1;I<20;++I) FullOffer+=FString::Printf(TEXT("_%032x"),static_cast<uint32>(I));
    TestTrue(TEXT("Twenty fingerprints"),URTSGameManifest::Compatible(Id,FullOffer));
    TestFalse(TEXT("Overlong offer"),URTSGameManifest::Compatible(Id,FullOffer+TEXT("_")+Id));
    TestTrue(TEXT("Explicit root"),URTSGameManifest::Compatible(Id,URTSGameManifest::Advertise(Root)));
    TestFalse(TEXT("Different closure"),URTSGameManifest::Compatible(Id,URTSGameManifest::Advertise(North)));
    TestFalse(TEXT("Malformed list"),URTSGameManifest::Compatible(Id,Id+TEXT("_bad")));
    TestFalse(TEXT("Missing"),URTSGameManifest::Compatible(Id,TEXT("")));
    return true;
}
#endif
