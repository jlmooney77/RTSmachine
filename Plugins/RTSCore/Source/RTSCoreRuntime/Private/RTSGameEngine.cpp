#include "RTSGameEngine.h"
#include "RTSPackageProfile.h"
#include "Engine/World.h"
#include "RTSGameDefinition.h"
#include "RTSGameManifest.h"
#include "RTSWorldDefinition.h"
#include "Kismet/GameplayStatics.h"

void URTSGameEngine::HandleNetworkFailure(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Type,const FString& Error)
{
    const bool Return=!SessionMenu.IsEmpty() && (!bHosting || Type==ENetworkFailure::NetDriverListenFailure);
    Super::HandleNetworkFailure(World,Driver,Type,Error);
    if (Return)
        for (auto& Context:GetWorldContexts())
            if (Context.WorldType==EWorldType::Game && Context.World())
                SetClientTravel(Context.World(),TEXT("?closed"),TRAVEL_Absolute);
}

EBrowseReturnVal::Type URTSGameEngine::Browse(FWorldContext& Context,FURL URL,FString& Error)
{
    if (URL.IsInternal() && !URL.IsLocalInternal())
    {
        const FString Only=URL.GetOption(TEXT("RTSJoinManifest="),TEXT(""));
        URL.Op.RemoveAll([](const FString& Part){
            return Part.StartsWith(TEXT("RTSRegistries=")) || Part.StartsWith(TEXT("RTSJoinManifest="));
        });
        const FString Ids=URTSGameManifest::Advertise(Only);
        if (!Ids.IsEmpty()) URL.AddOption(*(TEXT("RTSRegistries=")+Ids));
    }
    const FString Root=RTSPackage::Setting(TEXT("Manifest"));
    if (!Root.IsEmpty() && URL.IsLocalInternal() && URL.Map==TEXT("/Engine/Maps/Entry"))
    {
        const FString Requested=URL.GetOption(TEXT("RTSManifest="),TEXT(""));
        const FString Fingerprint=URTSGameManifest::RequiredRegistry(Root);
        if (!RTSPackage::ValidId(Root) || RTSPackage::Profile().IsEmpty() || Fingerprint.IsEmpty() ||
            Fingerprint!=RTSPackage::Setting(TEXT("Registry")) ||
            (!Requested.IsEmpty() && !Requested.Equals(Root,ESearchCase::IgnoreCase)))
        {
            Error=TEXT("Invalid package profile, manifest or registry");
            UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
            return EBrowseReturnVal::Failure;
        }
        UE_LOG(LogTemp,Display,TEXT("RTS package root=%s profile=%s registry=%s"),*Root,*RTSPackage::Profile(),*Fingerprint);
        if (!Context.World() || !Context.World()->HasBegunPlay())
            URL.AddOption(*(TEXT("RTSManifest=")+Root));
    }
    const bool Manifest=URL.HasOption(TEXT("RTSManifest")) || URL.GetOption(TEXT("RTSManifest="),nullptr);
    if (!SessionMenu.IsEmpty() && (URL.HasOption(TEXT("closed")) || URL.HasOption(TEXT("failed")) ||
        (URL.IsLocalInternal() && URL.Map==TEXT("/Engine/Maps/Entry") && !URL.HasOption(TEXT("listen")) &&
        !Manifest && !URL.GetOption(TEXT("RTSMenu="),nullptr) && !URL.GetOption(TEXT("RTSGame="),nullptr))))
    {
        CancelPending(Context);
        URL=FURL(nullptr,*(TEXT("/Engine/Maps/Entry?RTSMenu=")+SessionMenu),TRAVEL_Absolute);
        SessionMenu.Reset();
        bRetry=true;
        UE_LOG(LogTemp,Display,TEXT("RTS multiplayer recovery"));
    }
    if (bHosting && !SessionMenu.IsEmpty() && URL.HasOption(TEXT("listen")) && URL.GetOption(TEXT("RTSRoom="),nullptr))
        URL.Port=LastPort;
    if (URL.IsLocalInternal() && URL.Map==TEXT("/Engine/Maps/Entry") &&
        !Manifest && URL.GetOption(TEXT("RTSMenu="),nullptr) && !URL.GetOption(TEXT("RTSGame="),nullptr) &&
        !IsRunningDedicatedServer() && !URL.HasOption(TEXT("listen")))
        URL.AddOption(TEXT("game=/Script/RTSCoreRuntime.RTSFrontEndMode"));
    if (URL.IsLocalInternal() && URL.Map==TEXT("/Engine/Maps/Entry") && (Manifest || URL.GetOption(TEXT("RTSGame="),nullptr)))
    {
        const URTSMapDefinition* Layout=nullptr;
        FString Effective;
        const FString Problem=URTSGameDefinition::ResolveLaunch(FString::Join(URL.Op,TEXT("?")),
            FCommandLine::Get(),IsRunningDedicatedServer() || URL.HasOption(TEXT("listen")),Effective,&Layout);
        // Preserve the existing game-mode error handling on invalid requests.
        if (Manifest && Problem.IsEmpty())
        {
            const FString Options=TEXT("?")+Effective;
            URL.AddOption(*(TEXT("RTSGame=")+UGameplayStatics::ParseOption(Options,TEXT("RTSGame"))));
            URL.AddOption(*(TEXT("RTSEntry=")+UGameplayStatics::ParseOption(Options,TEXT("RTSEntry"))));
        }
        if (Problem.IsEmpty() && Layout)
            URL.Map=Layout->Environment->Level.ToSoftObjectPath().GetLongPackageName();
    }
    return Super::Browse(Context,URL,Error);
}
