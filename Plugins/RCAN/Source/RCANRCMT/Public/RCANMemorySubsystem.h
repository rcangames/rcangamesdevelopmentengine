// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCMT/Public/RCANMemorySubsystem.h
//
// RCMT (RCAN Memory Technology) calisma zamani koprusu: RAM/VRAM butcesi,
// varlik yerlestirme ve tahliye planlama.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"

#include "RGDE/Core/MemoryBudget.h"

#include "RCANMemorySubsystem.generated.h"

UCLASS()
class RCANRCMT_API URCANMemorySubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	// Varsayilan butce: 8 GB RAM, 8 GB VRAM. Oyun baslangicinda donanima gore
	// SetBudget ile guncellenmelidir.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Memory")
	void SetBudget(uint64_t RamBytes, uint64_t VramBytes);

	UFUNCTION(BlueprintCallable, Category = "RCAN|Memory")
	void SetBudgetMb(int32 RamMb, int32 VramMb);

	UFUNCTION(BlueprintCallable, Category = "RCAN|Memory")
	double GetUtilization(bool bVram) const;

	UFUNCTION(BlueprintCallable, Category = "RCAN|Memory")
	int64 GetUsedBytes(bool bVram) const;

	// Yerlesik olmayan bir varligi butce icinde yerlestirir; gerekirse en dusuk
	// oncelikli varliklari tahliye eder.
	UFUNCTION(BlueprintCallable, Category = "RCAN|Memory")
	bool RequestResident(int64 AssetKey, int64 Bytes, int32 Priority, bool bVram, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "RCAN|Memory")
	bool ReleaseAsset(int64 AssetKey, bool bVram);

private:
	TMap<int64, rgde::Guid> KeyToGuid;
	rgde::MemoryBudget Budget{ 8ull * 1024 * 1024 * 1024, 8ull * 1024 * 1024 * 1024 };
};
