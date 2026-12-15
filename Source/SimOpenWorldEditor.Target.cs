using UnrealBuildTool;

public class SimOpenWorldEditorTarget : TargetRules
{
	public SimOpenWorldEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("SimOpenWorld");
	}
}
