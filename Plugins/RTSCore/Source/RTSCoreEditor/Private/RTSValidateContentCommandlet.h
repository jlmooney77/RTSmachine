#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "RTSValidateContentCommandlet.generated.h"

UCLASS()
class URTSValidateContentCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    URTSValidateContentCommandlet();
    int32 Main(const FString& Params) override;
};
