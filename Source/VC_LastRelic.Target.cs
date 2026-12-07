using UnrealBuildTool;
using System.Collections.Generic;

public class VC_LastRelicTarget : TargetRules
{
	public VC_LastRelicTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		ExtraModuleNames.Add("VC_LastRelic");
	}
}
