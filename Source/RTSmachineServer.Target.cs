using UnrealBuildTool;
public class RTSmachineServerTarget : TargetRules
{
    public RTSmachineServerTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("RTSmachine");
    }
}
