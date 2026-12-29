using UnrealBuildTool;

public class Afterbell2EditorTarget : TargetRules
{
	public Afterbell2EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "AfterbellRules", "Afterbell", "AfterbellEditor" });
	}
}
