#include "RTSMatch.h"
#include "RTSSnapshot.h"
#include "RTSPresentation.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

void ARTSCommander::RTSHealth(int32 EntityNumber)
{
    const auto& Entities=LocalEntities();
    const auto Found=Entities.find(static_cast<rts::Id>(EntityNumber));
    if (EntityNumber<=0 || Found==Entities.end())
        return SpatialMessage(TEXT("Health target missing"));
    SpatialMessage(FString::Printf(TEXT("Health #%d HP %d/%d"),EntityNumber,
        Found->second.health,Found->second.maxHealth));
}

void ARTSCommander::RTSDamage(int32 EntityNumber,int32 Amount)
{
    ChangeHealth(EntityNumber,Amount,false);
}

void ARTSCommander::RTSHeal(int32 EntityNumber,int32 Amount)
{
    ChangeHealth(EntityNumber,Amount,true);
}

void ARTSCommander::ChangeHealth(int32 EntityNumber,int32 Amount,bool bHealing)
{
    auto* Match=Diagnostics();
    if (!Match) return;
    if (EntityNumber<=0 || Amount<=0)
        return SpatialMessage(TEXT("Health requires a positive entity ID and amount"));
    auto& Model=Match->Simulation;
    if (!bHealing && !Model.systems().combat) return SpatialMessage(TEXT("Combat disabled by manifest"));
    const bool bQueued=bHealing ? Model.heal(EntityNumber,Amount) : Model.damage(EntityNumber,Amount);
    SpatialMessage(bQueued ? TEXT("Health change queued") : TEXT("Health queue rejected"));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSHealthTest,"RTS.Foundation.Health",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSHealthTest::RunTest(const FString& Parameters)
{
    rts::Model Model;
    if (!TestTrue(TEXT("Configure"),Model.configure(20,rts::prototypeTypes()))) return false;
    Model.setPaused(true);
    Model.submit({rts::Action::Spawn,1,3,0});
    Model.damage(1,30);
    Model.step();
    Model.drain();
    FRTSNetSnapshot View;
    View.Seed(Model);
    if (!TestEqual(TEXT("Header and worker"),View.Items.Num(),2)) return false;
    TestTrue(TEXT("Initial snapshot of wounded worker"),View.Items[1].Health==50 && View.Items[1].MaxHealth==80);
    const auto Before=View.Digest();
    View.Items[1].Health++;
    TestTrue(TEXT("Health affects comparison at the same tick"),View.Digest()!=Before);
    View.Items[1].Health--;
    auto Publish=[&] {
        Model.step();
        rts::presentChanges(Model,Model.drain(),[&](rts::Id Id,const rts::Entity* Entity)
        {
            View.Apply(Model.time(),Id,Entity);
        });
    };
    Model.heal(1,100);
    Publish();
    TestTrue(TEXT("Healing delta capped at maximum"),View.Items.Num()==2 && View.Items[1].Health==80);
    Model.damage(1,80);
    Model.heal(1,10);
    Publish();
    TestEqual(TEXT("No resurrection in the same tick"),View.Items.Num(),1);
    return !HasAnyErrors();
}
#endif
