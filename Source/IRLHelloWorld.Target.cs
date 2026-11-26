using UnrealBuildTool;
using System.Collections.Generic;

public class IRLHelloWorldTarget : TargetRules
{
	public IRLHelloWorldTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("IRLHelloWorld");
	}
}
