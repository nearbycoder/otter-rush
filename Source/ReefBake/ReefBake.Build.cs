using UnrealBuildTool;

public class ReefBake : ModuleRules
{
    public ReefBake(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "AssetRegistry", "MeshDescription",
            "StaticMeshDescription", "ImageCore", "MaterialEditor"
        });
    }
}
