using UnrealBuildTool;
public class FoldrunnerTarget : TargetRules
{
    public FoldrunnerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Foldrunner");
    }
}