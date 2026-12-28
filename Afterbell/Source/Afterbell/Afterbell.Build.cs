using UnrealBuildTool;

public class Afterbell : ModuleRules
{
	public Afterbell(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppStandard = CppStandardVersion.Cpp20;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "EnhancedInput", "GameplayTags", "DeveloperSettings",
			"MotionWarping", "Niagara", "ProceduralMeshComponent", "UMG", "Slate", "SlateCore", "AfterbellRules"
		});
	}
}
