using UnrealBuildTool;

// The engine-independent rules. Only AfterbellRulesModule.cpp may include an Unreal header, so the same
// files also build and run in the offline tests under Tools/Offline.
public class AfterbellRules : ModuleRules
{
	public AfterbellRules(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		CppStandard = CppStandardVersion.Cpp20;
		PrivateDefinitions.Add("AFTERBELLRULES_BUILD=1");
		PublicDependencyModuleNames.Add("Core");
	}
}
