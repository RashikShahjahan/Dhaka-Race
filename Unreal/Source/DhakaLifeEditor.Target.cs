using UnrealBuildTool;
public class DhakaLifeEditorTarget : TargetRules
{
    public DhakaLifeEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("DhakaLife");
    }
}
