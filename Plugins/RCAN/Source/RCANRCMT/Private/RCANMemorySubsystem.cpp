// RGDE - RCAN Games Development Engine
// Plugins/RCAN/Source/RCANRCMT/Private/RCANMemorySubsystem.cpp
#include "RCANMemorySubsystem.h"

void URCANMemorySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UE_LOG(LogTemp, Log, TEXT("RCMT: memory budget initialized (RAM %llu MB, VRAM %llu MB)."),
		Budget.GetLimit(rgde::MemoryPool::Ram) / (1024ull * 1024ull),
		Budget.GetLimit(rgde::MemoryPool::Vram) / (1024ull * 1024ull));
}

void URCANMemorySubsystem::Deinitialize()
{
	KeyToGuid.Empty();
	Super::Deinitialize();
}

void URCANMemorySubsystem::SetBudget(uint64_t RamBytes, uint64_t VramBytes)
{
	Budget.SetLimits(RamBytes, VramBytes);
}

void URCANMemorySubsystem::SetBudgetMb(int32 RamMb, int32 VramMb)
{
	Budget.SetLimits(static_cast<uint64_t>(FMath::Max(0, RamMb)) * 1024ull * 1024ull,
		static_cast<uint64_t>(FMath::Max(0, VramMb)) * 1024ull * 1024ull);
}

double URCANMemorySubsystem::GetUtilization(bool bVram) const
{
	return Budget.GetUtilization(bVram ? rgde::MemoryPool::Vram : rgde::MemoryPool::Ram);
}

int64 URCANMemorySubsystem::GetUsedBytes(bool bVram) const
{
	return static_cast<int64>(Budget.GetUsed(bVram ? rgde::MemoryPool::Vram : rgde::MemoryPool::Ram));
}

bool URCANMemorySubsystem::RequestResident(int64 AssetKey, int64 Bytes, int32 Priority, bool bVram, FString& OutError)
{
	rgde::MemoryPool Pool = bVram ? rgde::MemoryPool::Vram : rgde::MemoryPool::Ram;

	rgde::Guid Id;
	if (const rgde::Guid* Existing = KeyToGuid.Find(AssetKey))
	{
		Id = *Existing;
	}
	else
	{
		Id = rgde::Guid::New();
		rgde::MemoryAsset Asset;
		Asset.Id = Id;
		Asset.Path = TCHAR_TO_UTF8(*FString::Printf(TEXT("asset:%lld"), AssetKey));
		Asset.Bytes = static_cast<uint64_t>(FMath::Max<int64>(0, Bytes));
		Asset.Priority = Priority;

		rgde::FString CoreError;
		if (!Budget.Register(Asset, CoreError))
		{
			OutError = FString(UTF8_TO_TCHAR(CoreError.c_str()));
			return false;
		}
		KeyToGuid.Add(AssetKey, Id);
	}

	rgde::FString CoreError;
	if (!Budget.MakeResident(Id, Pool, CoreError))
	{
		OutError = FString(UTF8_TO_TCHAR(CoreError.c_str()));
		return false;
	}
	return true;
}

bool URCANMemorySubsystem::ReleaseAsset(int64 AssetKey, bool bVram)
{
	const rgde::Guid* Id = KeyToGuid.Find(AssetKey);
	if (!Id)
	{
		return false;
	}
	return Budget.Release(*Id, bVram ? rgde::MemoryPool::Vram : rgde::MemoryPool::Ram);
}
