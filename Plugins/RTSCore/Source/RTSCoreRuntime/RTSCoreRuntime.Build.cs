using UnrealBuildTool;
public class RTSCoreRuntime : ModuleRules
{
    public RTSCoreRuntime(ReadOnlyTargetRules target) : base(target)
    {
        PrivateDependencyModuleNames.Add("OpenSSL");
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "LevelSequence", "MovieScene", "MovieSceneTracks",
            "Core", "CoreUObject", "Engine", "InputCore", "NetCore", "AssetRegistry", "EnhancedInput", "ApplicationCore"
        });
    }
}
