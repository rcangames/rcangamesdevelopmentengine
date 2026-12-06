// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCSR/Private/RCANUpscalerSettings.cpp
#include "RCANUpscalerSettings.h"

#include "RGDE/Core/QualityProfiles.h"

URCANUpscalerSettings::URCANUpscalerSettings()
{
	CategoryName = TEXT("Plugins");
	SectionName = TEXT("RCAN Super Resolution");
}

FName URCANUpscalerSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}

FIntPoint URCANUpscalerSettings::ComputeInternalResolution(FIntPoint OutputResolution) const
{
	rgde::ResolutionSettings Settings;
	Settings.OutputWidth = FMath::Max(1, OutputResolution.X);
	Settings.OutputHeight = FMath::Max(1, OutputResolution.Y);

	rgde::ApplyUpscalerPreset(Settings, UpscalerQuality);
	Settings.Sharpness = Sharpness;
	Settings.bTemporalUpscaling = bTemporalUpscaling;

	return FIntPoint(Settings.InternalWidth, Settings.InternalHeight);
}

float URCANUpscalerSettings::GetRenderScale(FIntPoint OutputResolution) const
{
	const FIntPoint Internal = ComputeInternalResolution(OutputResolution);
	if (OutputResolution.X <= 0)
	{
		return 1.0f;
	}
	return static_cast<float>(Internal.X) / static_cast<float>(OutputResolution.X);
}
