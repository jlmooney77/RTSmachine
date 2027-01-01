#pragma once
#include "RTSPackageProfile.h"
#include "RTSSimulationArchive.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace RTSAuthorityFiles
{
inline FString HistoryPath(const FString& Slot)
{
    return RTSPackage::Saved()/TEXT("CommandHistory")/(TEXT("history_")+Slot.ToLower()+TEXT(".rtsh"));
}

inline bool ValidSlot(const FString& Slot)
{
    return Slot.Len()<=32 && rts::missionName(TCHAR_TO_UTF8(*Slot));
}

inline bool Read(const FString& Path,rts::SimulationArchive::Bytes& Bytes,size_t MaxBytes)
{
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
    if (!Reader) return false;
    const int64 Size=Reader->TotalSize();
    if (Size<=0 || Size>int64(MaxBytes)) return false;
    Bytes.resize(size_t(Size));
    Reader->Serialize(Bytes.data(),Size);
    return !Reader->IsError() && Reader->Close();
}

inline bool Write(const FString& Path,const rts::SimulationArchive::Bytes& Bytes)
{
    auto& Files=IFileManager::Get();
    if (!Files.MakeDirectory(*FPaths::GetPath(Path),true)) return false;
    const FString Temp=Path+TEXT(".tmp");
    const FString Backup=Path+TEXT(".bak");
    rts::SimulationArchive::Bytes Readback;
    if (!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Bytes.data(),int64(Bytes.size())),*Temp) ||
        !Read(Temp,Readback,Bytes.size()) || Readback!=Bytes)
    {
        Files.Delete(*Temp);
        return false;
    }
    const bool Existing=Files.FileExists(*Path);
    if (Existing && !Files.Move(*Backup,*Path,true))
    {
        Files.Delete(*Temp);
        return false;
    }
    if (Files.Move(*Path,*Temp,false)) return true;
    if (Existing) Files.Move(*Path,*Backup,false);
    Files.Delete(*Temp);
    return false;
}
}
