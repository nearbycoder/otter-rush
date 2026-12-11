using UnrealBuildTool;

public class OtterRushEditorTarget : TargetRules
{
    public OtterRushEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.AddRange(new[] { "OtterRush", "ReefBake" });
    }
}
