using UnrealBuildTool;

public class VC_LastRelic : ModuleRules
{
	public VC_LastRelic(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"SlateCore",
			"Slate",
			"UMG",
			"AIModule",
			"GameplayTasks",
			"ImageWrapper"
		});
	}
}
