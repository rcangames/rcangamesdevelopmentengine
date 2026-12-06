// RGDE - RCAN Games Development Engine
// Plugins/RGDEEditor/Source/RGDEEditor/RGDEEditor.Build.cs
using UnrealBuildTool;

public class RGDEEditor : ModuleRules
{
	public RGDEEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			"DeveloperSettings"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",
			"EditorStyle",
			"EditorFramework",
			"ToolMenus",
			"WorkspaceMenuStructure",
			"Projects",
			"RCANCore",
			"RCANRGT",
			"RCANRCSR",
			"RCANRCPT",
			"RCANRCMT"
		});
	}
}
