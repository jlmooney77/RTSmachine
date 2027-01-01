#include "RTSExtensions.h"

namespace
{
struct FConversionBinding
{
    int32 Revision;
    const IRTSConversionProvider* Owner;
};
TMap<FString,FConversionBinding> ConversionProviders;

bool ValidProviderId(const FString& Id)
{
    if (Id.IsEmpty() || Id.Len()>48) return false;
    for (TCHAR C:Id)
        if (!(C>='a' && C<='z') && !(C>='A' && C<='Z') && !(C>='0' && C<='9') && C!='_') return false;
    return true;
}
}

bool FRTSExtensions::Register(const FString& Id,int32 Api,int32 Revision,const IRTSConversionProvider& Owner)
{
    if (!IsInGameThread() || Api!=ApiVersion || Revision<=0 || !ValidProviderId(Id) ||
        ConversionProviders.Contains(Id.ToLower())) return false;
    ConversionProviders.Add(Id.ToLower(),FConversionBinding{Revision,&Owner});
    return true;
}

bool FRTSExtensions::Unregister(const FString& Id,const IRTSConversionProvider& Owner)
{
    if (!IsInGameThread()) return false;
    const auto* Binding=ConversionProviders.Find(Id.ToLower());
    if (!Binding || Binding->Owner!=&Owner) return false;
    ConversionProviders.Remove(Id.ToLower());
    return true;
}

FString FRTSExtensions::Compile(const TArray<FRTSExtensionSpec>& Specs,rts::Conversions& Out)
{
    if (!IsInGameThread() || Specs.Num()>32) return TEXT("Invalid extension context or count");
    rts::Conversions Draft;
    TSet<int32> Commands;
    for (const auto& Spec:Specs)
    {
        if (!ValidProviderId(Spec.Provider) || Spec.Revision<=0 || Spec.CommandId<=0 ||
            Commands.Contains(Spec.CommandId) || Spec.Parameters.Num()>32)
            return TEXT("Invalid extension or duplicate command for ")+Spec.Provider;
        Commands.Add(Spec.CommandId);
        const FString Key=Spec.Provider.ToLower();
        const auto* Binding=ConversionProviders.Find(Key);
        if (!Binding && !Spec.bRequired) continue;
        if (!Binding) return TEXT("Missing required provider ")+Key;
        if (Binding->Revision!=Spec.Revision) return TEXT("Unsupported provider revision for ")+Key;
        rts::Conversion Rate;
        if (!Binding->Owner->Compile(Spec.Parameters,Rate) || Rate.input<=0 || Rate.output<=0 ||
            Rate.input==Rate.output || Rate.units<=0 || Rate.yield<=0)
            return TEXT("Invalid conversion for ")+Key;
        Rate.provider=TCHAR_TO_UTF8(*Key);
        Rate.revision=Spec.Revision;
        Draft.emplace(-Spec.CommandId,MoveTemp(Rate));
    }
    Out=MoveTemp(Draft);
    return {};
}
