using UnrealBuildTool;

public class GAServerSampleTarget : TargetRules
{
	public GAServerSampleTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GAServerSample");
	}
}
