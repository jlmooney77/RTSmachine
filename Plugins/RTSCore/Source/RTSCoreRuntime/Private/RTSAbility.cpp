#include "RTSAbility.h"
#include "RTSMatch.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"

void ARTSCommander::RTSStatus(int32 EntityNumber)
{
    const auto& Units=LocalEntities();
    const auto It=Units.find(static_cast<rts::Id>(EntityNumber));
    if (EntityNumber<=0 || It==Units.end()) return SpatialMessage(TEXT("Status target missing"));
    const auto& List=It->second.statuses;
    if (List.empty()) return SpatialMessage(FString::Printf(TEXT("Status #%d none"),EntityNumber));
    for (const auto& Active:List)
        SpatialMessage(FString::Printf(TEXT("Status #%d %s stacks=%d expires=%llu speedPercent=%d protection=%d"),
            EntityNumber,UTF8_TO_TCHAR(Active.effect.id.c_str()),Active.stacks,
            static_cast<unsigned long long>(Active.expires),Active.stacks*Active.effect.speedPercent,
            Active.stacks*Active.effect.protection));
}

void ARTSCommander::RTSAbilities()
{
    if (Picked.ids().size()!=1) return SpatialMessage(TEXT("Select one owned unit."));
    ServerAbilityStatus(*Picked.ids().begin());
}

void ARTSCommander::RTSCast(const FString& Id,int32 TargetId)
{
    if (Picked.ids().size()!=1 || Id.IsEmpty() || TargetId<=0)
        return SpatialMessage(TEXT("Select one owned unit and supply an ability and target ID."));
    ServerAbility(++NextRequest,*Picked.ids().begin(),Id,TargetId);
}

void ARTSCommander::RTSCancelCast()
{
    if (Picked.ids().size()!=1) return SpatialMessage(TEXT("Select one owned unit."));
    ServerAbility(++NextRequest,*Picked.ids().begin(),FString(),0);
}

void ARTSCommander::ServerAbility_Implementation(uint64 Sequence,uint64 Caster,const FString& Id,uint64 Target)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS || Id.Len()>64 || Sequence<=LastRequest)
        return ClientTechTree(TEXT("Invalid or stale ability request"));
    LastRequest=Sequence;
    if (!Match->Simulation.systems().abilities) return ClientTechTree(TEXT("Abilities disabled by manifest"));
    if (!Match->Simulation.requestAbility(PS->GetPlayerId(),Caster,TCHAR_TO_UTF8(*Id),Target))
        ClientTechTree(TEXT("Ability request rejected"));
}

void ARTSCommander::ServerAbilityStatus_Implementation(uint64 Caster)
{
    const auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS) return;
    const auto& Model=Match->Simulation;
    const int32 OwnerId=PS->GetPlayerId();
    const auto Unit=Model.state().find(Caster);
    if (Unit==Model.state().end() || Unit->second.owner!=OwnerId)
        return ClientTechTree(TEXT("Ability forbidden"));
    const auto* Book=Model.abilities(OwnerId);
    const auto* CastState=Model.casting(Caster);
    bool Found=false;
    if (Book)
        for (const auto& Pair:*Book)
        {
            const auto& Spec=Pair.second;
            if (Spec.unit!=Unit->second.key) continue;
            Found=true;
            const auto Cost=[&](int Key){return Spec.costs.count(Key)?Spec.costs.at(Key):0;};
            const auto Remaining=CastState && CastState->order.key==Pair.first ? CastState->finish-Model.time() : 0;
            const TCHAR* Kind=Spec.appliesStatus()?TEXT("ApplyStatus"):Spec.cleanses()?TEXT("Cleanse"):
                Spec.passive()?TEXT("PassiveHeal"):
                Spec.effect==rts::AbilityEffect::EnemyDamage?TEXT("EnemyDamage"):TEXT("FriendlyHeal");
            if (Spec.appliesStatus())
                ClientTechTree(FString::Printf(TEXT("%s applies %s duration=%d maxStacks=%d"),
                    UTF8_TO_TCHAR(Spec.id.c_str()),UTF8_TO_TCHAR(Spec.status.id.c_str()),Spec.status.duration,Spec.status.maxStacks));
            ClientTechTree(FString::Printf(TEXT("Ability %s %s amount=%d range=%d Metal=%d Energy=%d cast=%llu/%d cooldown=%llu/%d threshold=%d"),
                UTF8_TO_TCHAR(Spec.id.c_str()),Kind,Spec.amount,Spec.rangeCm,Cost(1),Cost(2),
                static_cast<unsigned long long>(Remaining),Spec.castTicks,
                static_cast<unsigned long long>(Model.cooldown(Caster,Pair.first)),Spec.cooldownTicks,Spec.threshold));
        }
    if (!Found) ClientTechTree(TEXT("No abilities assigned"));
}
