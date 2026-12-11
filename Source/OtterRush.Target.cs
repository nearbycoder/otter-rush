using UnrealBuildTool;

public class OtterRushTarget : TargetRules
{
    public OtterRushTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("OtterRush");
    }
}
