using UnrealBuildTool;
public class RTSmachineTarget : TargetRules
{
    public RTSmachineTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("RTSmachine");
    }
}
