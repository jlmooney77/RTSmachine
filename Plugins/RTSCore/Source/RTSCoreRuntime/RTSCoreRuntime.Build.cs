using UnrealBuildTool;
public class RTSCoreRuntime : ModuleRules
{
    public RTSCoreRuntime(ReadOnlyTargetRules target) : base(target)
    {
        PrivateDependencyModuleNames.AddRange(new string[] {"Slate", "SlateCore", "OpenSSL", "ProceduralMeshComponent"});
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "RTSCoreSimulation", "LevelSequence", "MovieScene", "MovieSceneTracks",
            "Core", "CoreUObject", "Engine", "InputCore", "NetCore", "AssetRegistry", "EnhancedInput", "ApplicationCore"
        });
    }
}
