using UnrealBuildTool;

// Dedicated server target; needs an engine built from source (launcher builds cannot build
// Server targets). Use "Play as dedicated server" in the editor with launcher builds.
public class GAServerSampleServerTarget : TargetRules
{
	public GAServerSampleServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GAServerSample");
	}
}
