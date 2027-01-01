#include "RTSScript.h"
#include "RTSMatch.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/AutomationTest.h"

namespace
{
FString ScriptDirectory()
{
    return FPaths::Combine(FPaths::ProjectDir(),TEXT("Scripts"));
}
}

void ARTSCommander::RTSScripts()
{
    if (!Diagnostics()) return;
    TArray<FString> Files;
    IFileManager::Get().FindFiles(Files,*ScriptDirectory(),TEXT("rts"));
    Files.Sort();
    SpatialMessage(TEXT("Scripts available via RTSRun <name>"));
    for (const FString& File:Files)
    {
        const FString Base=FPaths::GetBaseFilename(File);
        if (rts::scriptName(TCHAR_TO_UTF8(*Base))) SpatialMessage(Base);
    }
}

void ARTSCommander::RTSRun(const FString& Name)
{
    auto* Match=Diagnostics();
    if (!Match) return;
    if (Match->ScriptOwner.IsValid())
    {
        SpatialMessage(TEXT("Script already running. Use RTSCancelScript first."));
        return;
    }
    if (!rts::scriptName(TCHAR_TO_UTF8(*Name)))
    {
        SpatialMessage(TEXT("Use a script name without a path or extension."));
        return;
    }
    const FString Path=FPaths::Combine(ScriptDirectory(),Name+TEXT(".rts"));
    const int64 Size=IFileManager::Get().FileSize(*Path);
    FString Source;
    if (Size<0 || Size>65536 || !FFileHelper::LoadFileToString(Source,*Path))
    {
        SpatialMessage(FString::Printf(TEXT("Cannot read Scripts/%s.rts (64 KiB limit)"),*Name));
        return;
    }
    ScriptState={};
    const auto Error=rts::compileScript(TCHAR_TO_UTF8(*Source),ScriptState.code);
    if (!Error.empty())
    {
        SpatialMessage(FString::Printf(TEXT("%s: %s"),*Name,UTF8_TO_TCHAR(Error.c_str())));
        return;
    }
    Match->ScriptOwner=this;
    SpatialMessage(FString::Printf(TEXT("Running script %s"),*Name));
    PumpScript(false);
}

void ARTSCommander::RTSCancelScript()
{
    auto* Match=Diagnostics();
    if (!Match) return;
    if (Match->ScriptOwner.Get()!=this)
    {
        SpatialMessage(TEXT("No active script for this controller."));
        return;
    }
    Match->ScriptOwner.Reset();
    ScriptState={};
    SpatialMessage(TEXT("Script cancelled"));
}

void ARTSCommander::PumpScript(bool AfterTick)
{
    auto* Match=Diagnostics();
    if (!Match || bRunningScript) return;
    TGuardValue<bool> Guard(bRunningScript,true);
    // Typed calls preserve normal ownership and command validation. No console evaluation.
    auto Dispatch=[this](const rts::ScriptLine& Op)
    {
        const auto& A=Op.args;
        if (Op.name=="RTSEcho") SpatialMessage(UTF8_TO_TCHAR(Op.message.c_str()));
        else if (Op.name=="RTSCamera") RTSCamera();
        else if (Op.name=="RTSFocus") RTSFocus(A[0],A[1],A[2]);
        else if (Op.name=="RTSResetCamera") RTSResetCamera();
        else if (Op.name=="RTSEdgeScroll") RTSEdgeScroll();
        else if (Op.name=="RTSGrid") RTSGrid();
        else if (Op.name=="RTSHelp") RTSHelp();
        else if (Op.name=="RTSRules") RTSRules();
        else if (Op.name=="RTSOrders") RTSOrders(static_cast<int32>(A[0]));
        else if (Op.name=="RTSOrder") RTSOrder(UTF8_TO_TCHAR(Op.message.c_str()));
        else if (Op.name=="RTSOrderOn") RTSOrderOn(UTF8_TO_TCHAR(Op.message.c_str()),static_cast<int32>(A[0]));
        else if (Op.name=="RTSOrderAt") RTSOrderAt(UTF8_TO_TCHAR(Op.message.c_str()),A[0],A[1],A[2]);
        else if (Op.name=="RTSMove") RTSMove(A[0],A[1],A[2]);
        else if (Op.name=="RTSQueueMove") RTSQueueMove(A[0],A[1],A[2]);
        else if (Op.name=="RTSDeliver") RTSDeliver(static_cast<int32>(A[0]));
        else if (Op.name=="RTSConvert") RTSConvert(static_cast<int32>(A[0]));
        else if (Op.name=="RTSResources") RTSResources();
        else if (Op.name=="RTSPreview") RTSPreview(static_cast<int32>(A[0]),A[1],A[2],A[3]);
        else if (Op.name=="RTSBuild") RTSBuild(static_cast<int32>(A[0]),A[1],A[2],A[3]);
        else if (Op.name=="RTSCancelBuild") RTSCancelBuild();
        else if (Op.name=="RTSSites") RTSSites();
        else if (Op.name=="RTSResearch") RTSResearch(UTF8_TO_TCHAR(Op.message.c_str()));
        else if (Op.name=="RTSAttributes") RTSAttributes(static_cast<int32>(A[0]));
        else if (Op.name=="RTSEnableUpgrade") RTSEnableUpgrade(UTF8_TO_TCHAR(Op.message.c_str()));
        else if (Op.name=="RTSDisableUpgrade") RTSDisableUpgrade(UTF8_TO_TCHAR(Op.message.c_str()));
        else if (Op.name=="RTSTechTree") RTSTechTree();
        else if (Op.name=="RTSCancelResearch") RTSCancelResearch();
        else if (Op.name=="RTSProduce") RTSProduce();
        else if (Op.name=="RTSProduction") RTSProduction();
        else if (Op.name=="RTSCancelProduction") RTSCancelProduction(static_cast<int64>(A[0]));
        else if (Op.name=="RTSRally") RTSRally(A[0],A[1],A[2]);
        else if (Op.name=="RTSClearRally") RTSClearRally();
        else if (Op.name=="RTSGather") RTSGather(static_cast<int32>(A[0]));
        else if (Op.name=="RTSHarvest") RTSHarvest();
        else if (Op.name=="RTSStop") RTSStop();
        else if (Op.name=="RTSRoutes") RTSRoutes();
        else if (Op.name=="RTSNavigation") RTSNavigation();
        else if (Op.name=="RTSSelection") RTSSelection();
        else if (Op.name=="RTSFormation") RTSFormation(UTF8_TO_TCHAR(Op.message.c_str()));
        else if (Op.name=="RTSAddSelection") RTSAddSelection(static_cast<int32>(A[0]));
        else if (Op.name=="RTSSelect") RTSSelect(static_cast<int32>(A[0]));
        else if (Op.name=="RTSClearSelection") RTSClearSelection();
        else if (Op.name=="RTSSaveGroup") RTSSaveGroup(static_cast<int32>(A[0]));
        else if (Op.name=="RTSRecallGroup") RTSRecallGroup(static_cast<int32>(A[0]));
        else if (Op.name=="RTSFocusSelection") RTSFocusSelection();
        else if (Op.name=="RTSLabels") RTSLabels();
        else if (Op.name=="RTSVisuals") RTSVisuals();
        else if (Op.name=="RTSHUD") RTSHUD();
        else if (Op.name=="RTSStats") RTSStats();
        else if (Op.name=="RTSTerritory") RTSTerritory();
        else if (Op.name=="RTSAIStatus") RTSAIStatus();
        else if (Op.name=="RTSIntelligence") RTSIntelligence();
        else if (Op.name=="RTSNetStats") RTSNetStats();
        else if (Op.name=="RTSNetEntities") RTSNetEntities();
        else if (Op.name=="RTSSpawn") RTSSpawn(static_cast<int32>(A[0]));
        else if (Op.name=="RTSPause") RTSPause();
        else if (Op.name=="RTSResume") RTSResume();
        else if (Op.name=="RTSStep") RTSStep();
        else if (Op.name=="RTSStartMatch") RTSStartMatch(static_cast<int32>(A[0]));
        else if (Op.name=="RTSOutcome") RTSOutcome();
        else if (Op.name=="RTSVisibility") RTSVisibility(static_cast<int32>(A[0]));
        else if (Op.name=="RTSDiplomacy") RTSDiplomacy();
        else if (Op.name=="RTSTreaty") RTSTreaty(static_cast<int32>(A[0]));
        else if (Op.name=="RTSCast") RTSCast(UTF8_TO_TCHAR(Op.message.c_str()),static_cast<int32>(A[0]));
        else if (Op.name=="RTSCancelCast") RTSCancelCast();
        else if (Op.name=="RTSAbilities") RTSAbilities();
        else if (Op.name=="RTSAttack") RTSAttack(static_cast<int32>(A[0]));
        else if (Op.name=="RTSCombat") RTSCombat();
        else if (Op.name=="RTSSpawnEnemy") RTSSpawnEnemy(static_cast<int32>(A[0]),A[1],A[2],A[3]);
        else if (Op.name=="RTSStatus") RTSStatus(static_cast<int32>(A[0]));
        else if (Op.name=="RTSHealth") RTSHealth(static_cast<int32>(A[0]));
        else if (Op.name=="RTSDamage") RTSDamage(static_cast<int32>(A[0]),static_cast<int32>(A[1]));
        else if (Op.name=="RTSHeal") RTSHeal(static_cast<int32>(A[0]),static_cast<int32>(A[1]));
        else if (Op.name=="RTSRemove") RTSRemove(static_cast<int32>(A[0]));
        else if (Op.name=="RTSSpawnAt") RTSSpawnAt(static_cast<int32>(A[0]),A[1],A[2],A[3]);
        else if (Op.name=="RTSTeleport") RTSTeleport(static_cast<int32>(A[0]),A[1],A[2],A[3]);
        else if (Op.name=="RTSRotate") RTSRotate(static_cast<int32>(A[0]),A[1],A[2],A[3]);
        else if (Op.name=="RTSPosition") RTSPosition(static_cast<int32>(A[0]));
        else if (Op.name=="RTSBounds") RTSBounds();
        else if (Op.name=="RTSNearby") RTSNearby(A[0],A[1],A[2],A[3]);
        else if (Op.name=="RTSNearby2D") RTSNearby2D(A[0],A[1],A[2]);
    };
    if (AfterTick) ScriptState.tick(Dispatch);
    else ScriptState.pump(Dispatch);
    if (Match->Simulation.outcome().ended && ScriptState.active())
    {
        ScriptState={};
        Match->ScriptOwner.Reset();
        return SpatialMessage(TEXT("Script stopped at match end"));
    }
    if (!ScriptState.active())
    {
        Match->ScriptOwner.Reset();
        SpatialMessage(TEXT("Script complete"));
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSScriptTest,"RTS.Foundation.Scripts",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSScriptTest::RunTest(const FString& Parameters)
{
    rts::Script S;
    TestTrue(TEXT("Parse repeat"),rts::compileScript("RTSRepeat 2\nRTSWait 2\nRTSEcho ok\nRTSEnd",S.code).empty());
    int Count=0;
    auto Dispatch=[&](const rts::ScriptLine& Op){ if (Op.message=="ok") ++Count; };
    S.pump(Dispatch);
    rts::Model M;
    M.configure(20,{{1,0}});
    M.advance(.25,[&]{
        S.tick(Dispatch);
        if (Count==2) M.setPaused(true);
    });
    TestTrue(TEXT("Pause on fourth tick during catch-up"),M.time()==4 && Count==2 && !S.active());
    TestFalse(TEXT("Reject console chaining"),rts::compileScript("RTSPause | Quit",S.code).empty());
    return true;
}
#endif
