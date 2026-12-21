// Build settings for the FeloniousSim module: the game's simulation models and
// the components that run them on the server.

using UnrealBuildTool;

public class FeloniousSim : ModuleRules
{
	public FeloniousSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Build each file on its own. Unreal can glue a module's files together once
		// there are enough of them, and small helpers with the same name in two files
		// (such as HasRowType in the DataRows files) would then stop the build.
		bUseUnity = false;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"NetCore", // push-model replication
		});
	}
}
