#pragma once
#include "CoreMinimal.h"
#include "RTSEconomy.h"
#include "RTSExtensions.generated.h"

USTRUCT()
struct RTSCORERUNTIME_API FRTSExtensionSpec
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Extension")
    FString Provider;
    UPROPERTY(EditAnywhere,Category="Extension")
    int32 Revision=1;
    UPROPERTY(EditAnywhere,Category="Extension")
    bool bRequired=false;
    UPROPERTY(EditAnywhere,Category="Extension")
    int32 CommandId=0;
    UPROPERTY(EditAnywhere,Category="Extension")
    TMap<FString,int32> Parameters;
};

// Game-thread only. Providers must be pure and remain registered throughout compilation.
class IRTSConversionProvider
{
public:
    virtual ~IRTSConversionProvider()=default;
    virtual bool Compile(const TMap<FString,int32>& Parameters,rts::Conversion& Rate) const=0;
};

class RTSCORERUNTIME_API FRTSExtensions
{
public:
    static constexpr int32 ApiVersion=1;
    static bool Register(const FString& Id,int32 Api,int32 Revision,const IRTSConversionProvider& Owner);
    static bool Unregister(const FString& Id,const IRTSConversionProvider& Owner);
    static FString Compile(const TArray<FRTSExtensionSpec>& Specs,rts::Conversions& Out);
};
