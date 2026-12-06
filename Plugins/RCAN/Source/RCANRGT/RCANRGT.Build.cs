// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRGT/RCANRGT.Build.cs
using UnrealBuildTool;

public class RCANRGT : ModuleRules
{
	public RCANRGT(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"RCANCore"
		});
	}
}
