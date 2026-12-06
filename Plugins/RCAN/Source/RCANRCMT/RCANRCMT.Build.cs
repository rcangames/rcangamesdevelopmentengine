// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCMT/RCANRCMT.Build.cs
using UnrealBuildTool;

public class RCANRCMT : ModuleRules
{
	public RCANRCMT(ReadOnlyTargetRules Target) : base(Target)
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
