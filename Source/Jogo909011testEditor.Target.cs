using UnrealBuildTool;
using System.Collections.Generic;

public class Jogo909011testEditorTarget : TargetRules
{
	public Jogo909011testEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Jogo909011test");
	}
}
