// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANCore/RCANCore.Build.cs
//
// RCANCore, motor-bagimsiz cekirdegi (Engine/Core) UE5'e baglar. Cekirdek
// kaynaklari UBT tarafindan derlenmedigi icin onceden derlenmis statik
// kutuphane olarak linklenir:
//   Windows : Scripts/BuildCore.bat  -> Build/Native/Win64/RGDE_CORE.lib
//   Linux   : Scripts/BuildCore.sh   -> Build/Native/Linux/libRGDE_CORE.a
using System.IO;
using UnrealBuildTool;

public class RCANCore : ModuleRules
{
	public RCANCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core" });

		// Depo koku: Plugins/RCAN/Source/RCANCore -> 4 seviye yukari.
		string RepoRoot = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "..", ".."));

		string CoreInclude = Path.Combine(RepoRoot, "Engine", "Core", "Include");
		if (Directory.Exists(CoreInclude))
		{
			PublicIncludePaths.Add(CoreInclude);
		}
		else
		{
			Log.LogError("RGDE core headers not found at '{0}'.", CoreInclude);
		}

		string LibraryDirectory = Path.Combine(RepoRoot, "Build", "Native", Target.Platform.ToString());
		string LibraryName = Target.Platform == UnrealTargetPlatform.Win64 ? "RGDE_CORE.lib" : "libRGDE_CORE.a";
		string LibraryPath = Path.Combine(LibraryDirectory, LibraryName);

		if (File.Exists(LibraryPath))
		{
			PublicAdditionalLibraries.Add(LibraryPath);
		}
		else
		{
			Log.LogWarning("RGDE core library not found at '{0}'. Run Scripts/BuildCore before building UE targets.", LibraryPath);
		}
	}
}
