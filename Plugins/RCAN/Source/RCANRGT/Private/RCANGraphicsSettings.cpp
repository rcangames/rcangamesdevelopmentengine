// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRGT/Private/RCANGraphicsSettings.cpp
#include "RCANGraphicsSettings.h"

#include "HAL/IConsoleManager.h"

#include "RGDE/Core/QualityProfiles.h"
#include "RGDE/Core/RendererBindings.h"

namespace
{
	rgde::QualityProfile ToCoreProfile(int32 Index)
	{
		switch (FMath::Clamp(Index, 0, 3))
		{
		case 0: return rgde::QualityProfile::Low;
		case 1: return rgde::QualityProfile::Medium;
		case 3: return rgde::QualityProfile::Ultra;
		default: return rgde::QualityProfile::High;
		}
	}

	// Cozulen profil -> cekirdek profili. CVar eslemesi yalnizca Graphics ve
	// Resolution alanlarini kullanir; HardwareTier/Notes bilgi amaclidir.
	rgde::ResolvedProfile ToCoreResolved(const FRCANResolvedGraphics& In)
	{
		rgde::ResolvedProfile Core;

		Core.Graphics.bLumen = In.bLumen;
		Core.Graphics.bNanite = In.bNanite;
		Core.Graphics.bVirtualShadowMaps = In.bVirtualShadowMaps;
		Core.Graphics.bHardwareRayTracing = In.bHardwareRayTracing;
		Core.Graphics.bPathTracing = In.bPathTracing;
		Core.Graphics.bVariableRateShading = In.bVariableRateShading;
		Core.Graphics.ShadowQuality = In.ShadowQuality;
		Core.Graphics.PostProcessQuality = In.PostProcessQuality;
		Core.Graphics.ReflectionQuality = In.ReflectionQuality;

		Core.Resolution.InternalWidth = FMath::Max(1, In.InternalWidth);
		Core.Resolution.InternalHeight = FMath::Max(1, In.InternalHeight);
		Core.Resolution.OutputWidth = FMath::Max(1, In.OutputWidth);
		Core.Resolution.OutputHeight = FMath::Max(1, In.OutputHeight);
		Core.Resolution.bFrameGeneration = In.bFrameGeneration;
		Core.Resolution.GeneratedFrameCount = In.bFrameGeneration ? 1 : 0;

		for (const FString& Note : In.Notes)
		{
			Core.Notes.push_back(TCHAR_TO_UTF8(*Note));
		}
		return Core;
	}
}

URCANGraphicsSettings::URCANGraphicsSettings()
{
	CategoryName = TEXT("Plugins");
	SectionName = TEXT("RCAN Graphics");
}

FName URCANGraphicsSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}

FRCANResolvedGraphics URCANGraphicsSettings::ResolveForHardware(const FRCANHardwareDesc& Hardware) const
{
	rgde::HardwareInfo CoreHardware;
	CoreHardware.GpuName = TCHAR_TO_UTF8(*Hardware.GpuName);
	CoreHardware.VramMb = static_cast<uint64_t>(FMath::Max<int64>(0, Hardware.VramMb));
	CoreHardware.CpuCores = static_cast<uint32_t>(FMath::Max(0, Hardware.CpuCores));
	CoreHardware.bSupportsRayTracing = Hardware.bSupportsRayTracing;
	CoreHardware.bSupportsFrameGeneration = Hardware.bSupportsFrameGeneration;
	CoreHardware.bIsConsole = Hardware.bIsConsole;

	const rgde::ResolvedProfile Resolved = rgde::ResolveProfile(
		ToCoreProfile(QualityProfile), CoreHardware,
		FMath::Max(1, OutputWidth), FMath::Max(1, OutputHeight));

	FRCANResolvedGraphics Result;
	Result.bLumen = Resolved.Graphics.bLumen;
	Result.bNanite = Resolved.Graphics.bNanite;
	Result.bVirtualShadowMaps = Resolved.Graphics.bVirtualShadowMaps;
	Result.bHardwareRayTracing = Resolved.Graphics.bHardwareRayTracing;
	Result.bPathTracing = Resolved.Graphics.bPathTracing;
	Result.ShadowQuality = Resolved.Graphics.ShadowQuality;
	Result.PostProcessQuality = Resolved.Graphics.PostProcessQuality;
	Result.ReflectionQuality = Resolved.Graphics.ReflectionQuality;
	Result.bVariableRateShading = Resolved.Graphics.bVariableRateShading;
	Result.InternalWidth = Resolved.Resolution.InternalWidth;
	Result.InternalHeight = Resolved.Resolution.InternalHeight;
	Result.OutputWidth = Resolved.Resolution.OutputWidth;
	Result.OutputHeight = Resolved.Resolution.OutputHeight;
	Result.bFrameGeneration = Resolved.Resolution.bFrameGeneration;
	Result.HardwareTier = FString(UTF8_TO_TCHAR(rgde::ToString(Resolved.Tier)));

	for (const rgde::FString& Note : Resolved.Notes)
	{
		Result.Notes.Add(FString(UTF8_TO_TCHAR(Note.c_str())));
	}

	UE_LOG(LogTemp, Log, TEXT("RGT: profile %d resolved (tier %s, internal %dx%d of %dx%d, lumen=%d, nanite=%d, RT=%d)."),
		QualityProfile, *Result.HardwareTier, Result.InternalWidth, Result.InternalHeight,
		Result.OutputWidth, Result.OutputHeight,
		Result.bLumen ? 1 : 0, Result.bNanite ? 1 : 0, Result.bHardwareRayTracing ? 1 : 0);

	return Result;
}

FRCANRendererApplyResult URCANGraphicsSettings::ApplyToRenderer(const FRCANResolvedGraphics& Resolved)
{
	FRCANRendererApplyResult Result;

	const std::vector<rgde::ConsoleVariableAssignment> Assignments =
		rgde::BuildRendererCVars(ToCoreResolved(Resolved));

	IConsoleManager& ConsoleManager = IConsoleManager::Get();
	for (const rgde::ConsoleVariableAssignment& Assignment : Assignments)
	{
		const FString CVarName = FString(UTF8_TO_TCHAR(Assignment.Name.c_str()));
		const FString CVarValue = FString(UTF8_TO_TCHAR(Assignment.Value.c_str()));

		IConsoleVariable* CVar = ConsoleManager.FindConsoleVariable(*CVarName);
		if (CVar == nullptr)
		{
			// Motor/eklenti bu CVar'i kaydetmemis (or. kapali bir ozellik).
			// Sessizce yutma: hem sonuca hem loga yaz.
			Result.Missing.Add(CVarName);
			UE_LOG(LogTemp, Warning, TEXT("RGT: CVar '%s' bulunamadi; atlandi (deger: %s)."),
				*CVarName, *CVarValue);
			continue;
		}

		// Ilk uygulamada onceki degeri sakla; sonraki cagrilarla ezilmesin.
		if (!AppliedOriginalValues.Contains(CVarName))
		{
			AppliedOriginalValues.Add(CVarName, CVar->GetString());
		}

		CVar->Set(*CVarValue, ECVF_SetByProjectSetting);
		Result.Applied.Add(CVarName);
		++Result.AppliedCount;
	}

	UE_LOG(LogTemp, Log, TEXT("RGT: renderer'a %d CVar uygulandi, %d CVar motorda bulunamadi."),
		Result.AppliedCount, Result.Missing.Num());

	// RCFG bir CVar degildir; uygulanmadigini acikca belirt.
	if (Resolved.bFrameGeneration)
	{
		UE_LOG(LogTemp, Warning, TEXT("RGT: RCFG (frame generation) istendi ancak CVar ile uygulanamaz; "
			"sürücü/eklenti entegrasyonu gerekir."));
	}

	return Result;
}

FRCANRendererApplyResult URCANGraphicsSettings::ApplyProfileForHardware(const FRCANHardwareDesc& Hardware)
{
	return ApplyToRenderer(ResolveForHardware(Hardware));
}

bool URCANGraphicsSettings::RevertRenderer()
{
	if (AppliedOriginalValues.Num() == 0)
	{
		return false;
	}

	IConsoleManager& ConsoleManager = IConsoleManager::Get();
	int32 Reverted = 0;
	for (const TPair<FString, FString>& Pair : AppliedOriginalValues)
	{
		if (IConsoleVariable* CVar = ConsoleManager.FindConsoleVariable(*Pair.Key))
		{
			CVar->Set(*Pair.Value, ECVF_SetByProjectSetting);
			++Reverted;
		}
	}

	UE_LOG(LogTemp, Log, TEXT("RGT: %d CVar onceki degerine donduruldu."), Reverted);
	AppliedOriginalValues.Reset();
	return Reverted > 0;
}
