// The game's own module. The simulations live in Plugins/FeloniousSim.
using UnrealBuildTool;

public class FeloniousActivity : ModuleRules
{
	public FeloniousActivity(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "FeloniousSim",
			"GameplayAbilities", "GameplayTags", "GameplayTasks" });
		PrivateDependencyModuleNames.AddRange(new string[] { "AudioMixer", "Slate", "SlateCore" });

		// Unreal's helper that makes a small world for a test. Editor builds only, so it is never packaged.
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.Add("CQTest");
		}
	}
}
