using UnrealBuildTool;
using System.Collections.Generic;

[SupportedPlatforms("Win64", "Linux")]
public class IRLHelloWorldServerTarget : TargetRules
{
	public IRLHelloWorldServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("IRLHelloWorld");
	}
}
