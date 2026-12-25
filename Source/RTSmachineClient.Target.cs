using UnrealBuildTool;
public class RTSmachineClientTarget : TargetRules
{
    public RTSmachineClientTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Client;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("RTSmachine");
    }
}
