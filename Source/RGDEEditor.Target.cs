// RGDE - RCAN Games Development Engine
// Source/RGDEEditor.Target.cs
using UnrealBuildTool;
using System.Collections.Generic;

public class RGDEEditorTarget : TargetRules
{
	public RGDEEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;

		ExtraModuleNames.AddRange(new string[] { "RGDE" });
	}
}
