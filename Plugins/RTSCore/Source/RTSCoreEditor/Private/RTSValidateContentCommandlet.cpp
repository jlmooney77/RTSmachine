#include "RTSValidateContentCommandlet.h"
#include "RTSWorkspace.h"
#include "Misc/FileHelper.h"

URTSValidateContentCommandlet::URTSValidateContentCommandlet()
{
    IsClient=false;
    IsServer=false;
    IsEditor=true;
    LogToConsole=true;
}

int32 URTSValidateContentCommandlet::Main(const FString& Params)
{
    const auto Report=RTSWorkspace::ValidateContent();
    TArray<FString> Lines;
    for (const auto& Error:Report.Errors)
    {
        Lines.Add(TEXT("ERROR ")+Error);
        UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
    }
    for (const auto& Warning:Report.Warnings)
    {
        Lines.Add(TEXT("WARNING ")+Warning);
        UE_LOG(LogTemp,Warning,TEXT("%s"),*Warning);
    }
    Lines.Add(Report.Summary());
    const FString File=FPaths::ProjectSavedDir()/TEXT("ContentValidation.txt");
    if (!FFileHelper::SaveStringArrayToFile(Lines,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    {
        UE_LOG(LogTemp,Error,TEXT("Cannot write %s"),*File);
        return 2;
    }
    UE_LOG(LogTemp,Display,TEXT("%s"),*Report.Summary());
    return Report.Errors.IsEmpty() ? 0 : 1;
}
