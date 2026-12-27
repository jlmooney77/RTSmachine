using UnrealBuildTool;

public class RTSCoreEditor : ModuleRules
{
    public RTSCoreEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore",
            "AssetRegistry", "UnrealEd", "PropertyEditor", "WorkspaceMenuStructure", "RTSCoreRuntime"
        });
    }
}
