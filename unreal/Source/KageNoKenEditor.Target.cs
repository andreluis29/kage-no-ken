using UnrealBuildTool;

public class KageNoKenEditorTarget : TargetRules
{
	public KageNoKenEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("KageNoKen");
	}
}
