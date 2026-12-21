using UnrealBuildTool;
public class RTSmachineTarget : TargetRules
{
    public RTSmachineTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("RTSmachine");
    }
}
