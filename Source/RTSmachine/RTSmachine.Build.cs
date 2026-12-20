using UnrealBuildTool;
public class RTSmachine : ModuleRules
{
    public RTSmachine(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "RTSCoreRuntime"
        });
    }
}
