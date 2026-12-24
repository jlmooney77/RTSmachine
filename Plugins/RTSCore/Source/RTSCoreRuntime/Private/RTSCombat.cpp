#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "RTSPresentation.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

void ARTSCommander::RTSAttack(int32 EnemyId)
{
    if (EnemyId<=0) return SpatialMessage(TEXT("Expected a positive enemy ID"));
    IssueOrder(rts::Action::Attack,FVector::ZeroVector,false,static_cast<uint64>(EnemyId));
}

void ARTSCommander::RTSCombat()
{
    const auto& Entities=LocalEntities();
    if (Picked.ids().empty()) return SpatialMessage(TEXT("Select a unit first."));
    for (auto Id:Picked.ids())
    {
        const auto Found=Entities.find(Id);
        if (Found==Entities.end()) continue;
        const auto& Unit=Found->second;
        SpatialMessage(FString::Printf(TEXT("Combat #%llu target=%llu nextFireTick=%llu"),
            static_cast<unsigned long long>(Id),static_cast<unsigned long long>(Unit.attackTarget),
            static_cast<unsigned long long>(Unit.nextFire)));
    }
}

void ARTSCommander::RTSSpawnEnemy(int32 TypeKey,double X,double Y,double Z)
{
    auto* Match=Diagnostics();
    if (!Match) return;
    // A separate, uncommanded training opponent for local development.
    constexpr int32 TrainingOwner=MAX_int32;
    if (!Match->Simulation.definition(TypeKey))
        return SpatialMessage(TEXT("Unknown enemy type"));
    if (!Match->Simulation.submit({rts::Action::SpawnAt,TrainingOwner,TypeKey,0,{{X,Y,Z},{}}}))
        SpatialMessage(TEXT("Enemy spawn queue rejected"));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSCombatTest,"RTS.Foundation.Combat",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSCombatTest::RunTest(const FString& Parameters)
{
    rts::Model Model;
    if (!TestTrue(TEXT("Configure"),Model.configure(20,rts::prototypeTypes()))) return false;
    Model.setPaused(true);
    Model.submit({rts::Action::Spawn,1,5,0});
    Model.submit({rts::Action::SpawnAt,2,3,0,{{800,0,0},{}}});
    Model.submit({rts::Action::Attack,1,0,1,{},false,1,2});
    Model.step();
    Model.drain();
    FRTSNetSnapshot View;
    View.Seed(Model);
    if (!TestEqual(TEXT("Header and two combatants"),View.Items.Num(),3)) return false;
    TestTrue(TEXT("Initial target, cooldown and damage"),View.Items[1].AttackTarget==2 &&
        View.Items[1].NextFire==21 && View.Items[2].Health==65);
    const auto Digest=View.Digest();
    View.Items[1].AttackTarget=0;
    TestTrue(TEXT("Digest includes target"),Digest!=View.Digest());
    View.Items[1].AttackTarget=2;
    Model.damage(2,65);
    Model.step();
    rts::presentChanges(Model,Model.drain(),[&](rts::Id Id,const rts::Entity* Entity)
    {
        View.Apply(Model.time(),Id,Entity);
    });
    TestTrue(TEXT("Target death clears replicated order"),View.Items.Num()==2 && !View.Items[1].AttackTarget);
    return !HasAnyErrors();
}
#endif
