// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/MemoryBudget.cpp
#include "RGDE/Core/MemoryBudget.h"

#include <algorithm>

namespace rgde
{
const char* ToString(MemoryPool Pool)
{
    return Pool == MemoryPool::Vram ? "VRAM" : "RAM";
}

MemoryBudget::MemoryBudget(uint64_t RamLimitBytes, uint64_t VramLimitBytes)
    : RamLimit(RamLimitBytes)
    , VramLimit(VramLimitBytes)
{
}

void MemoryBudget::SetLimits(uint64_t RamLimitBytes, uint64_t VramLimitBytes)
{
    RamLimit = RamLimitBytes;
    VramLimit = VramLimitBytes;
}

uint64_t MemoryBudget::Limit(MemoryPool Pool) const
{
    return Pool == MemoryPool::Vram ? VramLimit : RamLimit;
}

uint64_t MemoryBudget::GetLimit(MemoryPool Pool) const
{
    return Limit(Pool);
}

uint64_t MemoryBudget::SumPool(MemoryPool Pool) const
{
    uint64_t Total = 0;
    for (const MemoryAsset& Asset : Assets)
    {
        if (Asset.bResident && Asset.ResidentPool == Pool)
        {
            Total += Asset.Bytes;
        }
    }
    return Total;
}

uint64_t MemoryBudget::GetUsed(MemoryPool Pool) const
{
    return SumPool(Pool);
}

double MemoryBudget::GetUtilization(MemoryPool Pool) const
{
    const uint64_t Cap = Limit(Pool);
    return Cap == 0 ? 0.0 : static_cast<double>(SumPool(Pool)) / static_cast<double>(Cap);
}

int32_t MemoryBudget::IndexOf(const Guid& Id) const
{
    for (size_t Index = 0; Index < Assets.size(); ++Index)
    {
        if (Assets[Index].Id == Id)
        {
            return static_cast<int>(Index);
        }
    }
    return -1;
}

bool MemoryBudget::Register(const MemoryAsset& Asset, FString& OutError)
{
    if (!Asset.Id.IsValid())
    {
        OutError = "memory asset id must be valid";
        return false;
    }
    if (IndexOf(Asset.Id) >= 0)
    {
        OutError = "memory asset already registered: " + Asset.Id.ToString();
        return false;
    }
    MemoryAsset Stored = Asset;
    Stored.bResident = false;
    Assets.push_back(Stored);
    return true;
}

bool MemoryBudget::Unregister(const Guid& Id)
{
    const int32_t Index = IndexOf(Id);
    if (Index < 0)
    {
        return false;
    }
    Assets.erase(Assets.begin() + Index);
    return true;
}

const MemoryAsset* MemoryBudget::Find(const Guid& Id) const
{
    const int32_t Index = IndexOf(Id);
    return Index < 0 ? nullptr : &Assets[static_cast<size_t>(Index)];
}

bool MemoryBudget::Touch(const Guid& Id, uint64_t Tick)
{
    const int32_t Index = IndexOf(Id);
    if (Index < 0)
    {
        return false;
    }
    Assets[static_cast<size_t>(Index)].LastUsedTick = Tick;
    return true;
}

std::vector<Guid> MemoryBudget::PlanEvictions(MemoryPool Pool, uint64_t BytesNeeded) const
{
    std::vector<const MemoryAsset*> Candidates;
    for (const MemoryAsset& Asset : Assets)
    {
        if (Asset.bResident && Asset.ResidentPool == Pool)
        {
            Candidates.push_back(&Asset);
        }
    }

    std::sort(Candidates.begin(), Candidates.end(),
        [](const MemoryAsset* A, const MemoryAsset* B) {
            if (A->Priority != B->Priority)
            {
                return A->Priority < B->Priority;
            }
            if (A->LastUsedTick != B->LastUsedTick)
            {
                return A->LastUsedTick < B->LastUsedTick;
            }
            return A->Id < B->Id;
        });

    std::vector<Guid> Plan;
    uint64_t Freed = 0;
    for (const MemoryAsset* Candidate : Candidates)
    {
        if (Freed >= BytesNeeded)
        {
            break;
        }
        Plan.push_back(Candidate->Id);
        Freed += Candidate->Bytes;
    }
    if (Freed < BytesNeeded)
    {
        return {};
    }
    return Plan;
}

bool MemoryBudget::MakeResident(const Guid& Id, MemoryPool Pool, FString& OutError)
{
    const int32_t Index = IndexOf(Id);
    if (Index < 0)
    {
        OutError = "unknown memory asset: " + Id.ToString();
        return false;
    }
    MemoryAsset& Asset = Assets[static_cast<size_t>(Index)];
    if (Asset.bResident && Asset.ResidentPool == Pool)
    {
        return true;
    }

    const uint64_t Cap = Limit(Pool);
    if (Cap == 0)
    {
        OutError = FString("no budget configured for ") + ToString(Pool);
        return false;
    }
    if (Asset.Bytes > Cap)
    {
        OutError = "asset is larger than the " + FString(ToString(Pool)) + " budget";
        return false;
    }

    if (Asset.bResident)
    {
        // Havuz degisimi: eski havuzdan dus.
        Asset.bResident = false;
    }

    uint64_t Available = Cap > SumPool(Pool) ? Cap - SumPool(Pool) : 0;
    if (Asset.Bytes > Available)
    {
        const uint64_t Needed = Asset.Bytes - Available;
        const std::vector<Guid> Plan = PlanEvictions(Pool, Needed);
        if (Plan.empty())
        {
            OutError = "insufficient " + FString(ToString(Pool))
                + " budget and no evictable assets available";
            return false;
        }
        for (const Guid& Victim : Plan)
        {
            const int32_t VictimIndex = IndexOf(Victim);
            if (VictimIndex >= 0)
            {
                Assets[static_cast<size_t>(VictimIndex)].bResident = false;
            }
        }
        Available = Cap > SumPool(Pool) ? Cap - SumPool(Pool) : 0;
        if (Asset.Bytes > Available)
        {
            OutError = "insufficient " + FString(ToString(Pool)) + " budget after eviction";
            return false;
        }
    }

    Asset.bResident = true;
    Asset.ResidentPool = Pool;
    return true;
}

bool MemoryBudget::Release(const Guid& Id, MemoryPool Pool)
{
    const int32_t Index = IndexOf(Id);
    if (Index < 0)
    {
        return false;
    }
    MemoryAsset& Asset = Assets[static_cast<size_t>(Index)];
    if (!Asset.bResident || Asset.ResidentPool != Pool)
    {
        return false;
    }
    Asset.bResident = false;
    return true;
}
} // namespace rgde
