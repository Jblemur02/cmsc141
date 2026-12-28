using UnrealBuildTool;

public class AfterbellTarget : TargetRules
{
	public AfterbellTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "AfterbellRules", "Afterbell" });
	}
}
