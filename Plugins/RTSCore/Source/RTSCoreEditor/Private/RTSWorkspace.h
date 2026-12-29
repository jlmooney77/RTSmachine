#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

namespace RTSWorkspace
{
class SPanel : public SCompoundWidget
{
public:
    virtual UObject* Current() const = 0;
    virtual void Open(UObject* Asset) = 0;
};

TSharedRef<SWidget> Create(TSharedRef<SPanel> Missions,TSharedRef<SPanel> Campaigns,TSharedRef<SPanel> Strategies);
struct FContentReport
{
    int32 Count=0;
    TArray<FString> Errors;
    TArray<FString> Warnings;
    FString Summary() const;
};
FContentReport ValidateContent();
FString ValidateDefinition(UObject* Asset);
FString CheckSavedDependencies(UObject* Root);
}
