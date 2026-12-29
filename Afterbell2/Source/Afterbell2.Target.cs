using UnrealBuildTool;

public class Afterbell2Target : TargetRules
{
	public Afterbell2Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "AfterbellRules", "Afterbell" });
	}
}
