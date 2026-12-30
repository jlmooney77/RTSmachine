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
    // Local menu state survives travel. Never store credentials or a server-provided URL.
    FString SessionMenu,LastAddress=TEXT("127.0.0.1"),LastRoom=TEXT("Arena");
    int32 LastPort=7777;
    bool bHosting=false,bWatching=false,bRetry=false;
#if WITH_DEV_AUTOMATION_TESTS
    bool bRoomRetryTested=false;
#endif
    virtual void HandleNetworkFailure(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Type,const FString& Error) override;
    virtual EBrowseReturnVal::Type Browse(FWorldContext& Context,FURL URL,FString& Error) override;
};
