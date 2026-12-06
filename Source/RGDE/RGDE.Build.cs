// RGDE - RCAN Games Development Engine
// Source/RGDE/RGDE.Build.cs
using UnrealBuildTool;

public class RGDE : ModuleRules
{
	public RGDE(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"RCANCore",
			"RCANRCPT"
		});
	}
}
