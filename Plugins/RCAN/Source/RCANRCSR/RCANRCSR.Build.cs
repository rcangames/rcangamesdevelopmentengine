// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCSR/RCANRCSR.Build.cs
using UnrealBuildTool;

public class RCANRCSR : ModuleRules
{
	public RCANRCSR(ReadOnlyTargetRules Target) : base(Target)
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
