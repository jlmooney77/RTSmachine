using UnrealBuildTool;
using System.IO;

// Header-only C++17 library. No Unreal module startup or engine dependencies.
public class RTSCoreSimulation : ModuleRules
{
    public RTSCoreSimulation(ReadOnlyTargetRules target) : base(target)
    {
        Type = ModuleType.External;
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public"));
    }
}
