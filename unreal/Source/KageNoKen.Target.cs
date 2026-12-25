using UnrealBuildTool;

public class KageNoKenTarget : TargetRules
{
	public KageNoKenTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("KageNoKen");
	}
}
