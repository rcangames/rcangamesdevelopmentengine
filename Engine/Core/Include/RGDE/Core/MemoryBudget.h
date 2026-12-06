// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/MemoryBudget.h
//
// RCAN Memory Technology (RCMT) cekirdegi: RAM/VRAM butce takibi, akilli varlik
// yerlestirme (resident) ve tahliye (eviction) planlama. Tahliye sirasi:
// once dusuk oncelik, sonra en eski kullanim (LRU).
#pragma once

#include "RGDE/Core/Types.h"

#include <vector>

namespace rgde
{
enum class MemoryPool
{
    Ram,
    Vram
};

const char* ToString(MemoryPool Pool);

struct MemoryAsset
{
    Guid Id;
    FString Path;
    uint64_t Bytes = 0;
    int32_t Priority = 0;        // yuksek = daha onemli
    uint64_t LastUsedTick = 0;
    bool bResident = false;
    MemoryPool ResidentPool = MemoryPool::Ram;
};

class MemoryBudget
{
public:
    MemoryBudget(uint64_t RamLimitBytes, uint64_t VramLimitBytes);

    void SetLimits(uint64_t RamLimitBytes, uint64_t VramLimitBytes);
    uint64_t GetLimit(MemoryPool Pool) const;
    uint64_t GetUsed(MemoryPool Pool) const;
    double GetUtilization(MemoryPool Pool) const; // 0..1 (limit 0 ise 0)

    bool Register(const MemoryAsset& Asset, FString& OutError);
    bool Unregister(const Guid& Id);

    const MemoryAsset* Find(const Guid& Id) const;
    size_t Num() const { return Assets.size(); }

    // Kullanildi olarak isaretler (LRU zamani guncellenir).
    bool Touch(const Guid& Id, uint64_t Tick);

    // Varligi ilgili havuza yerlestirir. Butce yetersizse dusuk oncelikli /
    // eski varliklari tahliye eder. Bosaltilamazsa false doner ve hicbir sey
    // degismez.
    bool MakeResident(const Guid& Id, MemoryPool Pool, FString& OutError);
    bool Release(const Guid& Id, MemoryPool Pool);

    // Verilen bayt ihtiyaci icin tahliye edilecek varliklarin plani (uygulanmaz).
    std::vector<Guid> PlanEvictions(MemoryPool Pool, uint64_t BytesNeeded) const;

private:
    uint64_t Limit(MemoryPool Pool) const;
    uint64_t SumPool(MemoryPool Pool) const;

    uint64_t RamLimit = 0;
    uint64_t VramLimit = 0;
    std::vector<MemoryAsset> Assets;
    int32_t IndexOf(const Guid& Id) const;
};
} // namespace rgde
