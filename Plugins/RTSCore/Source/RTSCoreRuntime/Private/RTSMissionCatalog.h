#pragma once
#include "CoreMinimal.h"
#include "RTSMission.h"

FString ReadMission(const FString& Id,rts::MissionDefinition& Out);
