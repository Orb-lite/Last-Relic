using UnrealBuildTool;
using System.Collections.Generic;

public class VC_LastRelicEditorTarget : TargetRules
{
	public VC_LastRelicEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		ExtraModuleNames.Add("VC_LastRelic");
	}
}
