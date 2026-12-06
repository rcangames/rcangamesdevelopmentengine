// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRGT/Public/RCANGraphicsSettings.h
//
// RGT (RCAN Graphics Technology) ayar yuzeyi. Cekirdekteki kalite profili
// cozumleyicisi (rgde::ResolveProfile) UE5 tarafina bu sinif uzerinden acilir.
//
// Akis: profil + donanim -> ResolveForHardware (cekirdekteki ResolveProfile) ->
// ApplyToRenderer (cekirdekteki BuildRendererCVars) -> IConsoleManager. Boylece
// esleme tablosu UE5'siz test edilir, uygulama katmani yalnizca CVar yazar.
// RGT'nin kendi render gecisleri sonraki asamalarda eklenecektir.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"

#include "RCANGraphicsSettings.generated.h"

USTRUCT(BlueprintType)
struct FRCANHardwareDesc
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hardware")
	FString GpuName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hardware")
	int64 VramMb = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hardware")
	int32 CpuCores = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hardware")
	bool bSupportsRayTracing = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hardware")
	bool bSupportsFrameGeneration = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hardware")
	bool bIsConsole = false;
};

USTRUCT(BlueprintType)
struct FRCANResolvedGraphics
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	bool bLumen = true;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	bool bNanite = true;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	bool bVirtualShadowMaps = true;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	bool bHardwareRayTracing = false;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	bool bPathTracing = false;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	int32 ShadowQuality = 2;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	int32 PostProcessQuality = 2;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	int32 ReflectionQuality = 2;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	bool bVariableRateShading = false;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	int32 InternalWidth = 1920;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	int32 InternalHeight = 1080;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	int32 OutputWidth = 1920;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	int32 OutputHeight = 1080;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	bool bFrameGeneration = false;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	FString HardwareTier;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved")
	TArray<FString> Notes;
};

// ApplyToRenderer sonucu: hangi CVar'larin uygulandigi ve hangilerinin motorda
// bulunmadigi. Sessiz basarisizlik yok; eksikler arayuz/log tarafindan gorulur.
USTRUCT(BlueprintType)
struct FRCANRendererApplyResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Apply")
	int32 AppliedCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Apply")
	TArray<FString> Applied;

	UPROPERTY(BlueprintReadOnly, Category = "Apply")
	TArray<FString> Missing;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "RCAN Graphics"))
class RCANRGT_API URCANGraphicsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	URCANGraphicsSettings();

	virtual FName GetCategoryName() const override;

	// 0 = Low, 1 = Medium, 2 = High, 3 = Ultra
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Quality", meta = (ClampMin = "0", ClampMax = "3"))
	int32 QualityProfile = 2;

	// RCSR olceklemesinin hedefledigi cikis cozunurlugu (gercek viewport).
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Quality", meta = (ClampMin = "1"))
	int32 OutputWidth = 1920;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Quality", meta = (ClampMin = "1"))
	int32 OutputHeight = 1080;

	// Donanima gore nihai ayarlari cozer. Desteklenmeyen ozellikler kapatilir ve
	// Notes alanina gerekce yazilir.
	UFUNCTION(BlueprintCallable, Category = "RCAN|Graphics")
	FRCANResolvedGraphics ResolveForHardware(const FRCANHardwareDesc& Hardware) const;

	// Cozulen profili UE5 renderer console degiskenlerine uygular. Esleme
	// cekirdekteki rgde::BuildRendererCVars tarafindan uretilir. Uygulanan
	// CVar'larin onceki degerleri saklanir; RevertRenderer ile geri alinir.
	UFUNCTION(BlueprintCallable, Category = "RCAN|Graphics")
	FRCANRendererApplyResult ApplyToRenderer(const FRCANResolvedGraphics& Resolved);

	// Coz + uygula: profil ve donanimdan nihai ayarlari uretip renderer'a yazar.
	UFUNCTION(BlueprintCallable, Category = "RCAN|Graphics")
	FRCANRendererApplyResult ApplyProfileForHardware(const FRCANHardwareDesc& Hardware);

	// ApplyToRenderer ile degistirilen CVar'lari onceki degerlerine dondurur.
	// Geri alinacak kayit yoksa false doner.
	UFUNCTION(BlueprintCallable, Category = "RCAN|Graphics")
	bool RevertRenderer();

	UFUNCTION(BlueprintCallable, Category = "RCAN|Graphics")
	int32 NumAppliedCVars() const { return AppliedOriginalValues.Num(); }

private:
	// CVar adi -> uygulamadan onceki deger.
	TMap<FString, FString> AppliedOriginalValues;
};
