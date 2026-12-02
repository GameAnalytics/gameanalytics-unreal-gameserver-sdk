using UnrealBuildTool;

public class GAServerSample : ModuleRules
{
	public GAServerSample(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "Json", "GameAnalytics" });
	}
}
