// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCSR/Public/RCANUpscalerSettings.h
//
// RCSR (RCAN Super Resolution) ayar yuzeyi: dahili cozunurluk, upscaling
// modu ve keskinlik. Nihai olcekleme cekirdekteki ApplyUpscalerPreset ile
// hesaplanir; UE5'te bu deger r.ScreenPercentage'e baglanir.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"

#include "RCANUpscalerSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "RCAN Super Resolution"))
class RCANRCSR_API URCANUpscalerSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	URCANUpscalerSettings();

	virtual FName GetCategoryName() const override;

	// 0 = kapali, 1 = performance, 2 = balanced, 3 = quality, 4 = native
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Upscaling", meta = (ClampMin = "0", ClampMax = "4"))
	int32 UpscalerQuality = 3;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Upscaling", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Sharpness = 0.35f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Upscaling")
	bool bTemporalUpscaling = true;

	// Verilen cikis cozunurlugu icin dahili render cozunurlugu.
	UFUNCTION(BlueprintCallable, Category = "RCAN|RCSR")
	FIntPoint ComputeInternalResolution(FIntPoint OutputResolution) const;

	// Dahili cozunurlugun cikisa orani (0..1).
	UFUNCTION(BlueprintCallable, Category = "RCAN|RCSR")
	float GetRenderScale(FIntPoint OutputResolution) const;
};
