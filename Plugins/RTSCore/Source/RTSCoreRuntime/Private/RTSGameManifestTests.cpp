#include "RTSGameManifest.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSGameDefinition.h"
#include "RTSExampleAsset.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSGameManifestTest,"RTS.Foundation.GameManifests",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRTSGameManifestTest::RunTest(const FString&)
{
    const FString Core=TEXT("ReferenceCore"), Pair=TEXT("ReferencePair"), Kit=TEXT("StrategyKit");
    for (const FString& Id:{Core,Pair,Kit})
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateManifests")))
        {
            if (!RTSExamples::Save<URTSGameManifest>(TEXT("Manifests"),Id,[&](auto& Asset){
                Asset.ManifestId=Id;
                Asset.Title=FText::FromString(Id);
                Asset.DefaultGame=Id==Core?TEXT("PolarField"):Id==Pair?TEXT("CinderField"):TEXT("IronFront");
                Asset.GameIds.Add(Asset.DefaultGame);
                if (Id==Core) Asset.Revision=2;
                if (Id==Kit) Asset.GameIds.Add(TEXT("NorthernExpedition"));
                if (Id==Pair)
                {
                    Asset.DefaultEntry=TEXT("Ridge");
                    auto& Link=Asset.Dependencies.AddDefaulted_GetRef();
                    Link.ManifestId=Core;
                    Link.MinimumRevision=2;
                }
            })) return false;
        }
        auto* Asset=LoadObject<URTSGameManifest>(nullptr,*(TEXT("/Game/Manifests/")+Id+TEXT(".")+Id));
        if (!TestNotNull(*Id,Asset)) return false;
        TestEqual(*Id,Asset->ValidateManifest(),FString());
    }
    FString Out;
    const URTSMapDefinition* Layout=nullptr;
    auto Resolve=[&](const TCHAR* Url,bool Host=false){
        return URTSGameDefinition::ResolveLaunch(Url,TEXT(""),Host,Out,&Layout);
    };
    TestEqual(TEXT("Default"),Resolve(TEXT("?RTSManifest=ReferencePair")),FString());
    TestTrue(TEXT("Map override"),Layout && Out.Contains(TEXT("?RTSGame=CinderField?RTSEntry=Ridge")) &&
        Out.Contains(TEXT("RTSCatalog=Workshop")));
    TestTrue(TEXT("Imported default"),Resolve(TEXT("RTSManifest=referencepair?RTSGame=polarfield")).IsEmpty() &&
        !Layout && Out.Contains(TEXT("RTSEntry=Patrol")) && Out.Contains(TEXT("RTSMission=OperationNorthernPass")));
    TestTrue(TEXT("Override entry"),Resolve(TEXT("?RTSManifest=ReferencePair?RTSEntry=Patrol")).IsEmpty() && !Layout);
    TestTrue(TEXT("Host only"),!Resolve(TEXT("?RTSManifest=StrategyKit?RTSEntry=Duel")).IsEmpty() &&
        Resolve(TEXT("?RTSManifest=StrategyKit?RTSEntry=Duel"),true).IsEmpty() && Out.Contains(TEXT("RTSStrategy=CrownCrossing")));
    TestTrue(TEXT("Legacy"),Resolve(TEXT("?RTSGame=CinderField")).IsEmpty() && !Layout);
    for (const TCHAR* Bad:{TEXT("?RTSManifest=Missing"),TEXT("?RTSManifest="),TEXT("?RTSManifest=../Path"),
        TEXT("?RTSManifest=ReferencePair?RTSGame=IronFront"),TEXT("?RTSManifest=ReferencePair?RTSEntry=Unknown"),
        TEXT("?RTSManifest=ReferencePair?RTSManifest=ReferenceCore"),TEXT("?RTSManifest=ReferencePair?RTSGame="),
        TEXT("?RTSManifest=ReferencePair?RTSMenu=Library"),TEXT("?RTSManifest=ReferencePair?RTSMission=Other")})
        TestTrue(Bad,!Resolve(Bad).IsEmpty() && !Layout);

    auto* Source=LoadObject<URTSGameManifest>(nullptr,TEXT("/Game/Manifests/ReferencePair.ReferencePair"));
    if (!TestEqual(TEXT("Dependency count"),Source->Dependencies.Num(),1)) return false;
    auto Reject=[&](const TCHAR* Label,auto Change){
        auto* Draft=DuplicateObject<URTSGameManifest>(Source,GetTransientPackage(),MakeUniqueObjectName(
            GetTransientPackage(),URTSGameManifest::StaticClass(),TEXT("ManifestDraft")));
        Change(*Draft);
        TestFalse(Label,Draft->ValidateManifest().IsEmpty());
    };
    Reject(TEXT("Schema"),[](auto& A){ ++A.SchemaVersion; });
    Reject(TEXT("Protocol"),[](auto& A){ ++A.ProtocolVersion; });
    Reject(TEXT("Simulation"),[](auto& A){ ++A.SimulationVersion; });
    Reject(TEXT("Content"),[](auto& A){ ++A.ContentVersion; });
    Reject(TEXT("Missing dependency"),[](auto& A){ A.Dependencies[0].ManifestId=TEXT("Unknown"); });
    Reject(TEXT("Revision"),[](auto& A){ ++A.Dependencies[0].MinimumRevision; });
    Reject(TEXT("Cycle"),[](auto& A){ A.Dependencies[0].ManifestId=TEXT("referencepair"); });
    Reject(TEXT("Duplicate import"),[](auto& A){ auto Copy=A.Dependencies[0]; A.Dependencies.Add(Copy); });
    Reject(TEXT("Collision"),[](auto& A){ A.GameIds.Add(TEXT("polarfield")); });
    Reject(TEXT("Missing secondary"),[](auto& A){ A.GameIds.Add(TEXT("Unknown")); });
    Reject(TEXT("Foreign default"),[](auto& A){ A.DefaultGame=TEXT("PolarField"); });
    Reject(TEXT("Missing entry"),[](auto& A){ A.DefaultEntry=TEXT("Unknown"); });
    return true;
}
#endif
