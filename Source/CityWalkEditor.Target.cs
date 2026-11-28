using UnrealBuildTool;
using System.Collections.Generic;

public class CityWalkEditorTarget : TargetRules
{
	public CityWalkEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CityWalk");
	}
}
