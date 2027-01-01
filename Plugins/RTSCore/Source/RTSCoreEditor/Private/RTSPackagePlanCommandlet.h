#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "RTSPackagePlanCommandlet.generated.h"

UCLASS()
class URTSPackagePlanCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    URTSPackagePlanCommandlet();
    int32 Main(const FString& Params) override;
};
