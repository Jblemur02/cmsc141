using UnrealBuildTool;

public class AfterbellEditorTarget : TargetRules
{
	public AfterbellEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "AfterbellRules", "Afterbell", "AfterbellEditor" });
	}
}
