// Build settings for the FeloniousSim module: the game's simulation models and
// the components that run them on the server.

using UnrealBuildTool;

public class FeloniousSim : ModuleRules
{
	public FeloniousSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"NetCore", // push-model replication
		});
	}
}
