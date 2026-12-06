// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCPT/Public/RCANPerformanceSubsystem.h
//
// RCPT (RCAN Performance Technology) calisma zamani koprusu.
//
// Olcum kaynaklari (STATS global'lerine bagimli DEGIL):
//   - Kare suresi      : FApp::GetDeltaTime()
//   - Oyun is parcacigi: FCoreDelegates::OnBeginFrame -> OnEndFrame arasi
//                        gercek sure (FPlatformTime)
//   - GPU              : GGPUFrameTime (RHI'nin son kare GPU suresi, CPU
//                        cevrimi birimiyle; FPlatformTime::ToMilliseconds ile
//                        ms'e cevrilir)
//   - RAM              : FPlatformMemory::GetStats().UsedPhysical
//   - Render thread / draw call / ucgen / VRAM: bu ortamda guvenilir, STATS'siz
//     bir kaynak yok. Bu alanlar 0 olarak degil, GECERSIZ olarak isaretlenir;
//     cekirdek istatistigi "bilinmiyor" dondurur. Platform profiler entegre
//     edilince `SetExternalTimings` ile gercek deger beslenebilir.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"

#include "RGDE/Core/PerformanceMonitor.h"

#include "RCANPerformanceSubsystem.generated.h"

UCLASS()
class RCANRCPT_API URCANPerformanceSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	// UEngineSubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	void SetMonitoringEnabled(bool bEnabled) { bMonitoring = bEnabled; }

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	bool IsMonitoringEnabled() const { return bMonitoring; }

	// Kare suresi olcumu var mi? Yoksa FPS/P95 anlamli degildir.
	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	bool HasFrameTimeMeasurement() const;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	bool HasCpuMeasurement() const;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	bool HasGpuMeasurement() const;

	// Olcum yoksa 0 doner; anlamli olup olmadigini Has*Measurement ile kontrol edin.
	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	float GetAverageFps() const;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	float GetAverageFrameTimeMs() const;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	float GetP95FrameTimeMs() const;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	float GetAverageCpuMs() const;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	float GetAverageGpuMs() const;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	int32 GetBottleneck() const;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	TArray<FString> GetRecommendations() const;

	// Arayuz icin: hangi metriklerin olculdugunu / bilinmedigini tek satirda yazar.
	UFUNCTION(BlueprintCallable, Category = "RCAN|Performance")
	FString GetMeasurementStatus() const;

	// Platforma ozel bir profiler GPU veya render thread suresini olcuyorsa
	// buradan beslenir. Gecersiz/negatif deger yok sayilir ve metrik bilinmiyor
	// kalir; 0 "olcum yok" demektir.
	void SetExternalTimings(double InRenderThreadMs, double InGpuMs, uint32_t InDrawCalls,
		uint64_t InTriangles, double InVramMb);

	const rgde::PerformanceMonitor& GetMonitor() const { return Monitor; }

private:
	void HandleBeginFrame();
	void HandleEndFrame();

	rgde::PerformanceMonitor Monitor{ 240 };
	bool bMonitoring = true;

	double FrameStartSeconds = 0.0;
	FDelegateHandle BeginFrameHandle;
	FDelegateHandle EndFrameHandle;

	// Dis kaynakli (varsa) olcumler.
	bool bHasExternalRenderThread = false;
	bool bHasExternalGpu = false;
	bool bHasExternalDrawCalls = false;
	bool bHasExternalTriangles = false;
	bool bHasExternalVram = false;
	double ExternalRenderThreadMs = 0.0;
	double ExternalGpuMs = 0.0;
	uint32_t ExternalDrawCalls = 0;
	uint64_t ExternalTriangles = 0;
	double ExternalVramMb = 0.0;
};
