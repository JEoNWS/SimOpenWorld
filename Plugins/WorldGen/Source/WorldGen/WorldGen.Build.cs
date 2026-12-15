using UnrealBuildTool;

public class WorldGen : ModuleRules
{
	public WorldGen(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });

		// M4 (scatter) adds custom PCG nodes; keep the dependency from day one.
		PrivateDependencyModuleNames.AddRange(new string[] { "PCG", "ImageCore" });
	}
}
