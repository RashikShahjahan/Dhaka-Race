using UnrealBuildTool;

public class DhakaLife : ModuleRules
{
    public DhakaLife(ReadOnlyTargetRules target) : base(target)
    {
        bEnableExceptions = true;
        bUseUnity = false;
        PublicSystemLibraries.Add("z");
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "AnimationCore", "AnimGraphRuntime", "ProceduralMeshComponent"
        });
        PrivateDependencyModuleNames.AddRange(new string[] { "Json", "RHI", "AudioExtensions", "AudioMixer", "MeshDescription", "MeshConversion", "StaticMeshDescription", "ImageWrapper", "ImageCore", "Slate", "SlateCore" });
    }
}
