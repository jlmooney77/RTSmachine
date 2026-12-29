#include "RTSAnimation.h"
#include "RTSModel.h"

FTransform FRTSMotionClip::Sample(uint64 Age) const
{
    // Recoil and impacts play once. Loops meet at rest with zero velocity.
    const bool Pulse=State==ERTSMotion::Fire || State==ERTSMotion::Hit;
    if (DurationTicks<2 || (Pulse && Age>=uint64(DurationTicks))) return FTransform::Identity;
    const double Phase=double(Age%DurationTicks)/DurationTicks;
    const double Weight=Pulse ? FMath::Sin(UE_DOUBLE_PI*FMath::Sqrt(Phase)) :
        .5-.5*FMath::Cos(2.*UE_DOUBLE_PI*Phase);
    return FTransform(Rotation*Weight,TravelCm*Weight);
}

const FRTSMotionClip* URTSAnimationProfile::Find(ERTSMotion State) const
{
    return Clips.FindByPredicate([State](const auto& Clip){ return Clip.State==State; });
}

FString URTSAnimationProfile::ValidateAnimation() const
{
    if (!rts::missionName(TCHAR_TO_UTF8(*AnimationId)) || Clips.IsEmpty())
        return TEXT("Expected an animation ID and at least one clip");
    TSet<ERTSMotion> Seen;
    for (const auto& Clip:Clips)
    {
        if (Clip.State>ERTSMotion::Hit || Seen.Contains(Clip.State))
            return TEXT("Unknown or duplicate animation state");
        Seen.Add(Clip.State);
        const auto& R=Clip.Rotation;
        if (Clip.DurationTicks<2 || Clip.DurationTicks>1200 || Clip.TravelCm.ContainsNaN() ||
            Clip.TravelCm.Size()>200. || R.ContainsNaN() ||
            FMath::Max3(FMath::Abs(R.Pitch),FMath::Abs(R.Roll),FMath::Abs(R.Yaw))>180.)
            return TEXT("Expected 2-1200 ticks, travel up to 200 cm and rotation within 180 degrees per axis");
    }
    return {};
}
