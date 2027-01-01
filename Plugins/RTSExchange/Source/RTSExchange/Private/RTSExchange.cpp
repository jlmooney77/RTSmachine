#include "RTSExtensions.h"
#include "Modules/ModuleManager.h"

class FRTSExchangeModule final : public IModuleInterface, public IRTSConversionProvider
{
    bool bRegistered=false;
public:
    void StartupModule() override
    {
        bRegistered=FRTSExtensions::Register(TEXT("Exchange"),1,1,*this);
        if (!bRegistered) UE_LOG(LogTemp,Error,TEXT("Cannot register Exchange provider v1"));
    }

    void ShutdownModule() override
    {
        if (bRegistered) FRTSExtensions::Unregister(TEXT("Exchange"),*this);
    }

    bool Compile(const TMap<FString,int32>& Params,rts::Conversion& Rate) const override
    {
        const int64 Batches=Params.FindRef(TEXT("Batches"));
        const int64 Units=Batches*Params.FindRef(TEXT("Units"));
        const int64 Yield=Batches*Params.FindRef(TEXT("Yield"));
        if (Params.Num()!=5 || Batches<=0 || Units<=0 || Yield<=0 || Units>MAX_int32 || Yield>MAX_int32)
            return false;
        Rate.input=Params.FindRef(TEXT("Input"));
        Rate.output=Params.FindRef(TEXT("Output"));
        Rate.units=static_cast<int32>(Units);
        Rate.yield=static_cast<int32>(Yield);
        return true;
    }
};

IMPLEMENT_MODULE(FRTSExchangeModule,RTSExchange)
