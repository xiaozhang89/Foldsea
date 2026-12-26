using UnrealBuildTool;
public class Foldrunner : ModuleRules
{
    public Foldrunner(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent",
            "Slate", "SlateCore", "RenderCore", "RHI", "ApplicationCore", "Projects"
        });
    }
}