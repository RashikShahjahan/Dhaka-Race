using UnrealBuildTool;
public class DhakaLifeTarget : TargetRules
{
    public DhakaLifeTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("DhakaLife");
    }
}
