#pragma once

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

namespace RTSExamples
{
template<class T,class Configure>
bool Save(const FString& Folder,const FString& Id,Configure Setup)
{
    const FString Path=TEXT("/Game/")+Folder+TEXT("/")+Id;
    if (FPackageName::DoesPackageExist(Path)) return true;
    auto* Package=CreatePackage(*Path);
    T* Asset=NewObject<T>(Package,*Id,RF_Public|RF_Standalone);
    Setup(*Asset);
    FAssetRegistryModule::AssetCreated(Asset);
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Asset,*File,Args);
}

}
#endif
