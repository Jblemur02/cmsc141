using UnrealBuildTool;

public class AfterbellEditor : ModuleRules
{
	public AfterbellEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppStandard = CppStandardVersion.Cpp20;
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "UnrealEd", "AssetRegistry", "MeshDescription", "StaticMeshDescription",
			"SkeletalMeshDescription", "SkeletalMeshUtilitiesCommon", "AnimationCore", "RenderCore", "PhysicsCore", "Afterbell", "AfterbellRules"
		});
	}
}
