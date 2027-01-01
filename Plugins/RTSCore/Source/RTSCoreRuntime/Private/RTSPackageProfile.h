#pragma once
#include "CoreMinimal.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

namespace RTSPackage
{
inline FString Setting(const TCHAR* Key)
{
    FString Value;
    if (GConfig) GConfig->GetString(TEXT("RTS.Package"),Key,Value,GGameIni);
    return Value;
}

inline bool ValidId(const FString& Id)
{
    if (Id.IsEmpty() || Id.Len()>48) return false;
    for (const TCHAR C:Id)
        if (!(C>='A' && C<='Z') && !(C>='a' && C<='z') && !(C>='0' && C<='9') && C!='_') return false;
    return true;
}

inline FString Profile()
{
    const FString Id=Setting(TEXT("Profile"));
    return ValidId(Id) ? TEXT("game_")+Id.ToLower() : FString();
}

inline FString Saved()
{
    const FString Id=Profile();
    return Id.IsEmpty() ? FPaths::ProjectSavedDir() : FPaths::ProjectSavedDir()/TEXT("Profiles")/Id;
}

inline FString Section(const TCHAR* Base)
{
    const FString Id=Profile();
    return Id.IsEmpty() ? FString(Base) : FString(Base)+TEXT(".")+Id;
}
}
