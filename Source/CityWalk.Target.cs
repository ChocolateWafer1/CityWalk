using UnrealBuildTool;
using System.Collections.Generic;

public class CityWalkTarget : TargetRules
{
	public CityWalkTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CityWalk");
	}
}
