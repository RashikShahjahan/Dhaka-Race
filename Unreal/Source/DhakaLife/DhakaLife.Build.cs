using UnrealBuildTool;

public class DhakaLife : ModuleRules
{
    public DhakaLife(ReadOnlyTargetRules target) : base(target)
    {
        bEnableExceptions = true;
        bUseUnity = false;
        if (target.Platform == UnrealTargetPlatform.Mac && target.Type != TargetType.Game)
        {
            string pg = System.Environment.GetEnvironmentVariable("PG_INCLUDE") ?? "/opt/homebrew/opt/libpq/include";
            if (!System.IO.File.Exists(System.IO.Path.Combine(pg, "libpq-fe.h")))
                pg = "/Library/PostgreSQL/18/include";
            if (System.IO.File.Exists(System.IO.Path.Combine(pg, "libpq-fe.h")))
                PrivateIncludePaths.Add(pg);
        }
        PublicSystemLibraries.Add("z");
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "AnimationCore", "AnimGraphRuntime", "ProceduralMeshComponent"
        });
        PrivateDependencyModuleNames.AddRange(new string[] { "Json", "RHI", "AudioExtensions", "AudioMixer", "MeshDescription", "MeshConversion", "StaticMeshDescription", "ImageWrapper", "ImageCore", "Slate", "SlateCore" });
    }
}
