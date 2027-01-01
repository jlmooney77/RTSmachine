#include "RTSEconomy.h"
#include "RTSMatch.h"
#include "RTSEntityCatalog.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

bool ARTSMatch::ConfigureEconomy()
{
    if (!PendingCampaign.definition().resources.empty())
    {
        if (Rules) return false;
        std::vector<rts::Resource> Rows{{1,500,2000},{2,250,1000}};
        ResourceNames.Add(1,TEXT("Metal"));
        ResourceNames.Add(2,TEXT("Energy"));
        for (const auto& Row:PendingCampaign.definition().resources)
        {
            Rows.push_back({Row.first,Row.second.initial,Row.second.limit});
            ResourceNames.Add(Row.first,UTF8_TO_TCHAR(Row.second.label.c_str()));
        }
        return rts::configureNativeEconomy(Simulation.economy(),Rows);
    }
    return RTSConfigureEconomy(Rules,Simulation,ResourceNames);
}

bool RTSConfigureEconomy(const URTSmachineDefinition* Rules,rts::Model& Simulation,TMap<int32,FString>& ResourceNames,FString* Problem)
{
    std::vector<rts::Resource> Resources;
    std::vector<rts::Price> Prices;
    if (!Rules || Rules->Resources.IsEmpty())
    {
        Resources={{1,500,2000},{2,250,1000}};
        ResourceNames.Add(1,TEXT("Metal"));
        ResourceNames.Add(2,TEXT("Energy"));
    }
    else
    {
        TSet<FName> Labels;
        for (const auto& Resource:Rules->Resources)
        {
            const FString Label=Resource.Label.ToString();
            if (Resource.Label.IsNone() || Labels.Contains(Resource.Label) || Label.TrimStartAndEnd().IsEmpty() ||
                Label.Contains(TEXT("|")) || Label.Contains(TEXT("\n")) || Label.Contains(TEXT("\r"))) return false;
            Labels.Add(Resource.Label);
            ResourceNames.Add(Resource.Key,Resource.Label.ToString());
            Resources.push_back({Resource.Key,Resource.Initial,Resource.Limit});
        }
    }
    if (!Rules)
    {
        return rts::configureNativeEconomy(Simulation.economy());
    }
    else
    {
        TMap<int32,const TArray<FRTSCost>*> Overrides;
        if (const auto* Catalog=Cast<URTSEntityCatalog>(Rules))
            for (const auto& Row:Catalog->PriceOverrides)
            {
                if (Overrides.Contains(Row.TypeKey) || Row.Costs.IsEmpty()) return false;
                Overrides.Add(Row.TypeKey,&Row.Costs);
            }
        for (const auto& Type:Rules->Types)
        {
            if (!Type) return false;
            const auto* Override=Overrides.FindRef(Type->Key);
            Overrides.Remove(Type->Key);
            const auto& Costs=Override?*Override:Type->Costs;
            if (Costs.IsEmpty()) continue;
            rts::Price Price{Type->Key,{}};
            for (const auto& Cost:Costs) Price.costs.push_back({Cost.ResourceKey,Cost.Amount});
            Prices.push_back(std::move(Price));
        }
        if (!Overrides.IsEmpty()) return false;
    }
    rts::Conversions Rates;
    if (const auto* Catalog=Cast<URTSEntityCatalog>(Rules))
    {
        const FString Error=FRTSExtensions::Compile(Catalog->Extensions,Rates);
        if (!Error.IsEmpty())
        {
            if (Problem) *Problem=Error;
            return false;
        }
    }
    return Simulation.economy().configure(Resources,Prices,Rates);
}

FString ARTSMatch::BalanceFor(int32 AccountId)
{
    const auto& Bank=Simulation.economy();
    const auto* Account=Bank.find(AccountId);
    if (!Account) return TEXT("No account");
    FString Line;
    for (const auto& Pair:Account->available)
    {
        if (!Line.IsEmpty()) Line+=TEXT(" | ");
        Line+=FString::Printf(TEXT("%s %d/%d (%d held)"),*ResourceNames.FindChecked(Pair.first),
            Pair.second,Bank.caps().at(Pair.first),Account->held.at(Pair.first));
    }
    return Line;
}

void ARTSCommander::ClientFunds_Implementation(const FString& Balance,const FString& Notice)
{
    Funds=Balance;
    if (bReference) NotifyPlayer(Notice);
    SpatialMessage(Notice+TEXT(" | ")+Balance);
#if WITH_DEV_AUTOMATION_TESTS
    if (GetNetMode()==NM_Client && FParse::Param(FCommandLine::Get(),TEXT("RTSResourceSmoke")))
    {
        if (Notice==TEXT("Account opened")) { RTSCost(102); RTSBuy(102); }
        else if (Notice==TEXT("Trade 1 type 102: Reserved")) RTSRefund(102);
    }
#endif
}

void ARTSCommander::RTSResources()
{
    SpatialMessage(Funds.IsEmpty()?FString(TEXT("Account pending")):Funds);
}

void ARTSCommander::RTSCost(int32 TypeKey) { ServerQuote(TypeKey); }
void ARTSCommander::RTSConvert(int32 CommandId) { if (CommandId>0) ServerTrade(++NextTrade,-CommandId,false); }
void ARTSCommander::RTSBuy(int32 TypeKey) { if (TypeKey>0) ServerTrade(++NextTrade,TypeKey,false); }
void ARTSCommander::RTSRefund(int32 TypeKey) { ServerTrade(++NextTrade,TypeKey,true); }

void ARTSCommander::ServerQuote_Implementation(int32 TypeKey)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS) return;
    const int32 AccountId=PS->GetPlayerId();
    const auto& Bank=Match->Simulation.economy();
    const auto* Price=Bank.price(TypeKey);
    const auto* Account=Bank.find(AccountId);
    FString Line=FString::Printf(TEXT("Cost %d:"),TypeKey);
    if (!Price || !Account) Line+=TEXT(" Unavailable");
    else
    {
        for (const auto& Pair:*Price)
            Line+=FString::Printf(TEXT(" %s=%d"),*Match->ResourceNames.FindChecked(Pair.first),Pair.second);
        Line+=FString::Printf(TEXT(" Reserved=%d"),Account->reservations.at(TypeKey));
    }
    ClientFunds(Match->BalanceFor(AccountId),Line);
}

void ARTSCommander::ServerTrade_Implementation(uint64 Sequence,int32 TypeKey,bool bRefund)
{
    auto* Match=GetWorld()->GetAuthGameMode<ARTSMatch>();
    const auto* PS=GetPlayerState<APlayerState>();
    if (!Match || !PS) return;
    const int32 AccountId=PS->GetPlayerId();
    if (!Match->Simulation.canPlay(AccountId))
        return ClientFunds(Match->BalanceFor(AccountId),TEXT("Match finished or player eliminated"));
    if (!Match->Simulation.submitTrade(AccountId,TypeKey,Sequence,bRefund))
        ClientFunds(Match->BalanceFor(AccountId),TEXT("Trade rejected: unavailable type, stale request or queue full"));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRTSEconomyTest,"RTS.Foundation.Economy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRTSEconomyTest::RunTest(const FString& Parameters)
{
    rts::Model Model;
    TestTrue(TEXT("Model"),Model.configure(20,rts::prototypeTypes()));
    auto& Bank=Model.economy();
    TestTrue(TEXT("Catalog"),Bank.configure({{1,500,2000},{2,250,1000}},{{5,{{1,300},{2,100}}}}));
    TestTrue(TEXT("Queue"),Bank.open(7) && Bank.submit(7,5,1) && Bank.submit(7,5,2));
    Model.advance(.05);
    const auto Results=Bank.drain();
    TestTrue(TEXT("One reservation only"),Results.size()==2 &&
        Results[0].result==rts::TradeResult::Reserved && Results[1].result==rts::TradeResult::Insufficient);
    return !HasAnyErrors();
}
#endif
