#include "RTSWorldDefinition.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "RTSEntityCatalog.h"
#include "RTSExampleAsset.h"
#include "RTSGameDefinition.h"
#include "RTSTerrainDefinition.h"
#include "Misc/AutomationTest.h"

namespace RTSTerrainExamples
{
bool Create()
{
    using RTSExamples::Save;
    auto* Environment=LoadObject<URTSWorldDefinition>(nullptr,TEXT("/Game/Worlds/RelayWorld.RelayWorld"));
    if (!Environment) return false;
    for (bool Gap:{false,true})
    {
        const FString Name=Gap ? TEXT("Pass") : TEXT("Ridge");
        const FString Id=Gap ? TEXT("OpenPass") : TEXT("HighRidge");
        if (!Save<URTSTerrainDefinition>(TEXT("Terrains"),Id,[&](URTSTerrainDefinition& Asset)
        {
            Asset.TerrainId=Id;
            Asset.HeightsCm.Init(0,441);
            for (int X=8;X<=12;++X)
                if (!Gap || X==8 || X==12) Asset.HeightsCm[10*21+X]=550;
            Asset.HeightsCm[8*21+15]=150;
            Asset.HeightsCm[12*21+5]=150;
        })) return false;
        auto* Profile=LoadObject<URTSTerrainDefinition>(nullptr,*FString::Printf(TEXT("/Game/Terrains/%s.%s"),*Id,*Id));
        if (!Profile || !Save<URTSMapDefinition>(TEXT("MapDefinitions"),Name,[&](URTSMapDefinition& Map)
        {
            Map.MapId=Name;
            Map.Environment=Environment;
            Map.Terrain=Profile;
            for (int Side:{-1,1})
            {
                auto& Row=Map.Starts.AddDefaulted_GetRef();
                Row.StartId=Side<0 ? TEXT("West") : TEXT("East");
                Row.Position=FVector(0,Side*1500.,0);
                Row.Camera=Row.Position*.6;
            }
        })) return false;
    }
    return Save<URTSGameDefinition>(TEXT("Games"),TEXT("TerrainLab"),[](URTSGameDefinition& Game)
    {
        Game.GameId=TEXT("TerrainLab");
        Game.DisplayName=FText::FromString(TEXT("Terrain Lab"));
        Game.ThemeId=TEXT("Glacier");
        Game.DefaultEntry=TEXT("Ridge");
        for (const TCHAR* Id:{TEXT("Ridge"),TEXT("Pass")})
        {
            auto& Row=Game.Entries.AddDefaulted_GetRef();
            Row.EntryId=Id;
            Row.MapId=Id;
            Row.TargetId=TEXT("Workshop");
            Row.Target=ERTSGameTarget::Catalog;
            Row.Access=ERTSGameAccess::Either;
        }
    });
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSTerrainTest,"RTS.Foundation.Terrain",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSTerrainTest::RunTest(const FString&)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("RTSCreateTerrainExamples")) && !RTSTerrainExamples::Create())
    {
        AddError(TEXT("Could not generate terrain fixtures"));
        return false;
    }
    const URTSMapDefinition* Map=nullptr;
    FString Effective;
    for (bool Gap:{false,true})
    {
        const FString Options=Gap ? TEXT("?RTSGame=TerrainLab?RTSEntry=Pass") : TEXT("?RTSGame=TerrainLab");
        const FString Issue=URTSGameDefinition::ResolveLaunch(Options,TEXT(""),true,Effective,&Map);
        if (!TestTrue(TEXT("Resolve terrain ")+Issue,Issue.IsEmpty() && Map && Map->Terrain)) return false;
        const auto Field=Map->Terrain->MakeSurface();
        TestTrue(TEXT("Visibility across valley"),Field.clearSight({0,-1500,0},{0,1500,0})==Gap);
        TestTrue(TEXT("Grade controls building"),!Field.buildable({2400,-1100,2600,-900}));
        TestTrue(TEXT("Contiguous cliff runs"),Field.exclusions().size()==(Gap ? 2u : 1u));
    }
    auto* Draft=DuplicateObject<URTSMapDefinition>(Map,GetTransientPackage());
    auto* Data=DuplicateObject<URTSTerrainDefinition>(Map->Terrain.Get(),GetTransientPackage());
    Draft->Terrain=Data;
    Draft->Starts[0].Position=FVector(1000,0,0);
    TestFalse(TEXT("Cliff start"),Draft->ValidateMap().IsEmpty());
    Draft->Starts=Map->Starts;
    Data->Origin.X+=1;
    TestFalse(TEXT("Offset grid"),Draft->ValidateMap().IsEmpty());
    Data->Origin.X-=1;
    Data->HeightsCm[0]=2001;
    TestFalse(TEXT("Excess altitude"),Draft->ValidateMap().IsEmpty());
    Data->HeightsCm[0]=0;
    Data->BuildGradePercent=51;
    TestFalse(TEXT("Excess construction grade"),Data->ValidateTerrain().IsEmpty());
    Data->BuildGradePercent=5;
    Data->HeightsCm.Pop();
    TestFalse(TEXT("Missing corner"),Data->ValidateTerrain().IsEmpty());
    return true;
}
#endif
