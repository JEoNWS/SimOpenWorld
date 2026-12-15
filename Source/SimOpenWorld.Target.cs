using UnrealBuildTool;

public class SimOpenWorldTarget : TargetRules
{
	public SimOpenWorldTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("SimOpenWorld");
	}
}
