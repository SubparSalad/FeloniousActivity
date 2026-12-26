// The game's own module. The simulations live in Plugins/FeloniousSim.
using UnrealBuildTool;

public class FeloniousActivity : ModuleRules
{
	public FeloniousActivity(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "FeloniousSim" });
	}
}
