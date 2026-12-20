using UnrealBuildTool;
public class RTSmachineEditorTarget : TargetRules
{
    public RTSmachineEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("RTSmachine");
    }
}
