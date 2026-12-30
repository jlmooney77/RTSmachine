#pragma once
#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

namespace RTSWorkspace
{
TSharedRef<SWidget> PreviewWidget(UObject* Object);
FString CheckSelection(UObject* Object,bool RequireSaved);
FString PreviewArguments(UObject* Object,const FString& Folder,FString& Args);
FProcHandle LaunchPreview(const FString& Args);
}
