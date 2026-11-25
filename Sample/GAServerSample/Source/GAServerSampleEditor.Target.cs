using UnrealBuildTool;

public class GAServerSampleEditorTarget : TargetRules
{
	public GAServerSampleEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GAServerSample");
	}
}
