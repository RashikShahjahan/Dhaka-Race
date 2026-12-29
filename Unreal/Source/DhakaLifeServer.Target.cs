using UnrealBuildTool;

public class DhakaLifeServerTarget : TargetRules
{
    public DhakaLifeServerTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("DhakaLife");
    }
}
