using UnrealBuildTool;

public class FeloniousActivityEditorTarget : TargetRules
{
	public FeloniousActivityEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("FeloniousActivity");
	}
}
