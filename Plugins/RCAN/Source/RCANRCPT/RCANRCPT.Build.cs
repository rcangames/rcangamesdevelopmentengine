// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCPT/RCANRCPT.Build.cs
using UnrealBuildTool;

public class RCANRCPT : ModuleRules
{
	public RCANRCPT(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"RHI",
			"RCANCore",
			"RCANRCMT"
		});
	}
}
