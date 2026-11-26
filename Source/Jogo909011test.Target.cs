using UnrealBuildTool;
using System.Collections.Generic;

public class Jogo909011testTarget : TargetRules
{
	public Jogo909011testTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Jogo909011test");
	}
}
