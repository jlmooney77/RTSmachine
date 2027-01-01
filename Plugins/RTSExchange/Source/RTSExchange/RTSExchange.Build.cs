using UnrealBuildTool;

public class RTSExchange : ModuleRules
{
    public RTSExchange(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "RTSCoreRuntime" });
    }
}
