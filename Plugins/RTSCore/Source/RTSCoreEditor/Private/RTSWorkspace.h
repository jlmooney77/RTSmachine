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
FString CheckSavedDependencies(UObject* Root);
}
