using UnrealBuildTool;
public class FoldrunnerEditorTarget : TargetRules
{
    public FoldrunnerEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Foldrunner");
    }
}