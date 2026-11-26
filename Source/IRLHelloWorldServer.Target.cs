using UnrealBuildTool;
using System.Collections.Generic;

[SupportedPlatforms("Windows", "Linux")]
public class IRLHelloWorldServerTarget : TargetRules
{
	public IRLHelloWorldServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("IRLHelloWorld");
	}
}
