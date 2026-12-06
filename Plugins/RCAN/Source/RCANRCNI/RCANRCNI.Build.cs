// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCNI/RCANRCNI.Build.cs
using UnrealBuildTool;

public class RCANRCNI : ModuleRules
{
	public RCANRCNI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"RCANCore"
		});
	}
}
