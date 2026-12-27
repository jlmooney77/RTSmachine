#include "RTSSequencer.h"
#include "RTSMatch.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "Misc/PackageName.h"
#include "Tracks/MovieScene3DTransformTrack.h"
#include "Sections/MovieScene3DTransformSection.h"

namespace
{
// Only a camera transform may be driven. Ignore map bindings by overriding
// the sole possessable with a local, transient camera for this controller.
bool CameraBinding(ULevelSequence* Asset,FGuid& Binding,double& Duration)
{
    UMovieScene* Scene=Asset ? Asset->GetMovieScene() : nullptr;
    if (!Scene || Scene->GetPossessableCount()!=1 || Scene->GetSpawnableCount() ||
        Scene->GetTracks().Num() || Scene->GetCameraCutTrack()) return false;
    const auto& Possessed=Scene->GetPossessable(0);
    // Possessed class metadata is editor-only. Validate the cooked binding and track instead.
    const auto& Bindings=static_cast<const UMovieScene*>(Scene)->GetBindings();
    if (Bindings.Num()!=1 || Bindings[0].GetObjectGuid()!=Possessed.GetGuid() ||
        Bindings[0].GetTracks().Num()!=1) return false;
    const auto* Track=Cast<UMovieScene3DTransformTrack>(Bindings[0].GetTracks()[0]);
    const auto Range=Scene->GetPlaybackRange();
    if (!Track || Track->GetAllSections().IsEmpty() || !Range.HasLowerBound() ||
        !Range.HasUpperBound() || !Scene->GetTickResolution().IsValid()) return false;
    Duration=(double(Range.GetUpperBoundValue().Value)-Range.GetLowerBoundValue().Value)/
        Scene->GetTickResolution().AsDecimal();
    Binding=Possessed.GetGuid();
    return Binding.IsValid() && Duration>=.25 && Duration<=60;
}

ULevelSequence* ResolveSequence(const FString& Id)
{
    if (!rts::missionName(TCHAR_TO_UTF8(*Id))) return nullptr;
    const FString Package=TEXT("/Game/Cinematics/")+Id;
    if (!FPackageName::DoesPackageExist(Package)) return nullptr;
    return LoadObject<ULevelSequence>(nullptr,*(Package+TEXT(".")+Id),nullptr,LOAD_NoWarn);
}
}

void ARTSCommander::RTSSequencePreview(const FString& Id)
{
    if (Cinematic.active()) return SpatialMessage(TEXT("Camera shot rejected"));
    if (!PlaySequence(Id)) SpatialMessage(TEXT("Sequencer unavailable id=")+Id);
}

bool ARTSCommander::PlaySequence(const FString& Id)
{
    if (!IsLocalController() || Cinematic.active()) return false;
    ULevelSequence* Asset=ResolveSequence(Id);
    double Duration=0;
    FGuid Binding;
    if (!CameraBinding(Asset,Binding,Duration)) return false;
    if (PlaybackToken.IsValid() && !FMath::IsNearlyEqual(Duration,PlaybackDuration,0.001)) return false;
    if (bDialoguePlaying && !rts::validDialogue(OpeningDialogue,Duration)) return false;

    FMovieSceneSequencePlaybackSettings Settings;
    Settings.bDisableCameraCuts=true;
    Settings.bPauseAtEnd=true;
    ALevelSequenceActor* Actor=nullptr;
    auto* Playback=ULevelSequencePlayer::CreateLevelSequencePlayer(this,Asset,Settings,Actor);
    SequenceActor=Actor;
    FActorSpawnParameters Spawn;
    Spawn.ObjectFlags|=RF_Transient;
    if (Playback && Actor) SequenceCamera=GetWorld()->SpawnActor<ACameraActor>(Spawn);
    if (!IsValid(SequenceCamera))
    {
        ReleaseSequence();
        return false;
    }
    auto* Camera=SequenceCamera->GetCameraComponent();
    Camera->bConstrainAspectRatio=false;
    Camera->SetFieldOfView(65.f);
    Actor->SetBinding(UE::MovieScene::FRelativeObjectBindingID(Binding),{SequenceCamera.Get()});
    Playback->Play();
    if (!Playback->IsPlaying())
    {
        ReleaseSequence();
        return false;
    }
    if (PlaybackToken.IsValid()) Playback->Pause();
    // For local playback the native player owns time. The tactical override only holds input and
    // the saved rig until native completion, cancellation or watchdog expiry.
    StartCinematic({{1,Rig.yaw,Rig.pitch,Rig.distance,75}});
    if (!Cinematic.active())
    {
        ReleaseSequence();
        return false;
    }
    SequenceTimeout=Duration+2;
    SequenceStart=SequenceCamera->GetActorLocation();
    bSequenceMoved=false;
    UE_LOG(LogTemp,Display,TEXT("Sequencer playing id=%s duration=%.2f"),*Id,Duration);
    return true;
}

void ARTSCommander::TickSequence(float DeltaTime)
{
    auto* Playback=IsValid(SequenceActor) ? SequenceActor->GetSequencePlayer() : nullptr;
    if (PlaybackToken.IsValid() && IsValid(Playback) && IsValid(SequenceCamera))
    {
        const float Time=static_cast<float>(Playback->GetStartTime().AsSeconds()+PlaybackElapsed);
        Playback->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Time,EUpdatePositionMethod::Jump));
        if (!bSequenceMoved && FVector::DistSquared(SequenceCamera->GetActorLocation(),SequenceStart)>10000)
        {
            bSequenceMoved=true;
            UE_LOG(LogTemp,Display,TEXT("Sequencer camera moved"));
        }
        return;
    }
    SequenceTimeout-=DeltaTime;
    if (!IsValid(Playback) || !IsValid(SequenceCamera) || SequenceTimeout<=0)
        return StopCinematic(rts::CameraState::Interrupted);
    if (bDialoguePlaying)
        UpdateDialogue(Playback->GetCurrentTime().AsSeconds()-Playback->GetStartTime().AsSeconds());
    if (!bSequenceMoved && FVector::DistSquared(SequenceCamera->GetActorLocation(),SequenceStart)>10000)
    {
        bSequenceMoved=true;
        UE_LOG(LogTemp,Display,TEXT("Sequencer camera moved"));
    }
    if (!Playback->IsPlaying())
        StopCinematic(Playback->IsPaused()?rts::CameraState::Completed:rts::CameraState::Interrupted);
}

void ARTSCommander::ReleaseSequence()
{
    if (SequenceTimeout!=0 || SequenceActor || SequenceCamera)
        UE_LOG(LogTemp,Display,TEXT("Sequencer release state=%s"),UTF8_TO_TCHAR(rts::cameraStateName(Cinematic.status())));
    SequenceTimeout=0;
    if (IsValid(SequenceActor))
    {
        if (auto* Playback=SequenceActor->GetSequencePlayer()) Playback->StopAtCurrentTime();
        SequenceActor->Destroy();
    }
    if (IsValid(SequenceCamera)) SequenceCamera->Destroy();
    SequenceCamera=nullptr;
    SequenceActor=nullptr;
}

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "AssetRegistry/AssetRegistryModule.h"
#include "Channels/MovieSceneDoubleChannel.h"
#include "Channels/MovieSceneChannelProxy.h"
#include "UObject/SavePackage.h"

bool CreateRTSSequenceExample()
{
    const FString Path=TEXT("/Game/Cinematics/Approach");
    if (FPackageName::DoesPackageExist(Path)) return true;
    auto* Package=CreatePackage(*Path);
    auto* Asset=NewObject<ULevelSequence>(Package,TEXT("Approach"),RF_Public|RF_Standalone);
    Asset->Initialize();
    auto* Scene=Asset->GetMovieScene();
    const int32 End=Scene->GetTickResolution().AsFrameNumber(6.).Value;
    Scene->SetPlaybackRange(0,End);
    const auto Id=Scene->AddPossessable(TEXT("ApproachCamera"),ACameraActor::StaticClass());
    auto* Track=Scene->AddTrack<UMovieScene3DTransformTrack>(Id);
    if (!Track) return false;
    auto* Section=CastChecked<UMovieScene3DTransformSection>(Track->CreateNewSection());
    Section->SetRange(Scene->GetPlaybackRange());
    Track->AddSection(*Section);
    const auto Channels=Section->GetChannelProxy().GetChannels<FMovieSceneDoubleChannel>();
    if (Channels.Num()<9) return false;
    // Dolly from the southwest toward the checkpoint, keeping the origin framed.
    for (int32 I=0;I<=24;++I)
    {
        const double Alpha=I/24.;
        const FVector Eye=FMath::Lerp(FVector(-1900,-1600,2400),FVector(-950,500,850),Alpha);
        const FRotator Aim=(-Eye).Rotation();
        const double Values[]={Eye.X,Eye.Y,Eye.Z,Aim.Roll,Aim.Pitch,Aim.Yaw,1.,1.,1.};
        for (int32 J=0;J<9;++J) Channels[J]->AddLinearKey(FFrameNumber(End*I/24),Values[J]);
    }
    FAssetRegistryModule::AssetCreated(Asset);
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Asset,*File,Save);
}
#endif
