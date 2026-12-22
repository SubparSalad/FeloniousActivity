// Build settings for the FeloniousSimTests module: the tests that run inside the
// Unreal Editor, under Tools > Test Automation. It is an editor module, so none of
// it is in the packaged game. docs/guides/tests-in-unreal.md says how to switch it
// on (build week 1) and how to run it.

using UnrealBuildTool;

public class FeloniousSimTests : ModuleRules
{
	public FeloniousSimTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false; // as in FeloniousSim.Build.cs

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"CQTest", // Unreal's own helper that makes a small world for a test
			"FeloniousSim",
		});
	}
}
