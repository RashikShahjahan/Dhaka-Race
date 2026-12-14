using UnrealBuildTool;

public class DhakaRig : ModuleRules
{
    public DhakaRig(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bEnableExceptions = true;
        PrivateDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "DhakaLife", "AnimGraph", "AnimGraphRuntime",
            "AnimationCore", "BlueprintGraph", "UnrealEd", "KismetCompiler", "MeshDescription",
            "StaticMeshDescription", "SkeletalMeshDescription", "MeshConversion",
            "SkeletalMeshUtilitiesCommon", "AssetRegistry"
        });
    }
}
