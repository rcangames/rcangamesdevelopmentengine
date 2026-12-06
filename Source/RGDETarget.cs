// RGDE - RCAN Games Development Engine
// Source/RGDETarget.cs
using UnrealBuildTool;
using System.Collections.Generic;

public class RGDETarget : TargetRules
{
	public RGDETarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;

		ExtraModuleNames.AddRange(new string[] { "RGDE" });
	}
}
