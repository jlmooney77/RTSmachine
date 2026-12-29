#pragma once

#include "CoreMinimal.h"
#include "Engine/GameEngine.h"
#include "RTSGameEngine.generated.h"

// Route only local game entry launches before the engine creates a world or net driver.
UCLASS()
class RTSCORERUNTIME_API URTSGameEngine : public UGameEngine
{
    GENERATED_BODY()
public:
    virtual EBrowseReturnVal::Type Browse(FWorldContext& Context,FURL URL,FString& Error) override;
};
