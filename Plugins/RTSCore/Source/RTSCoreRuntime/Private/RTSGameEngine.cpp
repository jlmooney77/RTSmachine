#include "RTSGameEngine.h"
#include "RTSGameDefinition.h"
#include "RTSWorldDefinition.h"

EBrowseReturnVal::Type URTSGameEngine::Browse(FWorldContext& Context,FURL URL,FString& Error)
{
    if (URL.IsLocalInternal() && URL.Map==TEXT("/Engine/Maps/Entry") &&
        URL.GetOption(TEXT("RTSMenu="),nullptr) && !URL.GetOption(TEXT("RTSGame="),nullptr) &&
        !IsRunningDedicatedServer() && !URL.HasOption(TEXT("listen")))
        URL.AddOption(TEXT("game=/Script/RTSCoreRuntime.RTSFrontEndMode"));
    if (URL.IsLocalInternal() && URL.Map==TEXT("/Engine/Maps/Entry") && URL.GetOption(TEXT("RTSGame="),nullptr))
    {
        const URTSMapDefinition* Layout=nullptr;
        FString Effective;
        const FString Problem=URTSGameDefinition::ResolveLaunch(FString::Join(URL.Op,TEXT("?")),
            FCommandLine::Get(),IsRunningDedicatedServer() || URL.HasOption(TEXT("listen")),Effective,&Layout);
        // Preserve the existing game-mode error handling on invalid requests.
        if (Problem.IsEmpty() && Layout)
            URL.Map=Layout->Environment->Level.ToSoftObjectPath().GetLongPackageName();
    }
    return Super::Browse(Context,URL,Error);
}
