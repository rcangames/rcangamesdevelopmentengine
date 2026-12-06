// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/ModuleRegistry.cpp
#include "RGDE/Core/ModuleRegistry.h"

#include <algorithm>
#include <functional>

namespace rgde
{
const char* ToString(ModulePhase Phase)
{
    switch (Phase)
    {
    case ModulePhase::Core: return "Core";
    case ModulePhase::Runtime: return "Runtime";
    case ModulePhase::Editor: return "Editor";
    }
    return "Unknown";
}

const char* ToStringPhaseId(ModulePhase Phase)
{
    return ToString(Phase);
}

const char* ToString(ModuleStatus Status)
{
    switch (Status)
    {
    case ModuleStatus::Registered: return "Registered";
    case ModuleStatus::Initialized: return "Initialized";
    case ModuleStatus::Failed: return "Failed";
    case ModuleStatus::ShutDown: return "ShutDown";
    }
    return "Unknown";
}

int ModuleRegistry::IndexOf(const FString& Name) const
{
    for (size_t Index = 0; Index < Modules.size(); ++Index)
    {
        if (Modules[Index].Desc.Name == Name)
        {
            return static_cast<int>(Index);
        }
    }
    return -1;
}

bool ModuleRegistry::Register(const ModuleDescriptor& Descriptor,
    ModuleInitFn OnInit,
    ModuleShutdownFn OnShutdown,
    FString& OutError)
{
    if (Descriptor.Name.empty())
    {
        OutError = "module name must not be empty";
        return false;
    }
    if (IndexOf(Descriptor.Name) >= 0)
    {
        OutError = "module '" + Descriptor.Name + "' is already registered";
        return false;
    }
    Entry NewEntry;
    NewEntry.Desc = Descriptor;
    NewEntry.Init = std::move(OnInit);
    NewEntry.Shutdown = std::move(OnShutdown);
    NewEntry.Status = ModuleStatus::Registered;
    Modules.push_back(std::move(NewEntry));
    return true;
}

bool ModuleRegistry::BuildOrder(FString& OutError, std::vector<FString>& OutOrder) const
{
    std::vector<int> Roots;
    Roots.reserve(Modules.size());
    for (size_t Index = 0; Index < Modules.size(); ++Index)
    {
        if (Modules[Index].Desc.bEnabled)
        {
            Roots.push_back(static_cast<int>(Index));
        }
    }

    // Deterministik baslangic sirasi: once faz, sonra alfabetik.
    std::sort(Roots.begin(), Roots.end(), [this](int A, int B) {
        if (Modules[A].Desc.Phase != Modules[B].Desc.Phase)
        {
            return Modules[A].Desc.Phase < Modules[B].Desc.Phase;
        }
        return Modules[A].Desc.Name < Modules[B].Desc.Name;
    });

    std::vector<int> Color(Modules.size(), 0); // 0: yok, 1: isleniyor, 2: bitti
    OutOrder.clear();
    OutOrder.reserve(Roots.size());

    std::function<bool(int)> Visit = [&](int Index) -> bool {
        if (Color[Index] == 2)
        {
            return true;
        }
        if (Color[Index] == 1)
        {
            OutError = "cyclic dependency detected at module '" + Modules[Index].Desc.Name + "'";
            return false;
        }
        Color[Index] = 1;
        for (const FString& Dependency : Modules[Index].Desc.Dependencies)
        {
            const int DependencyIndex = IndexOf(Dependency);
            if (DependencyIndex < 0)
            {
                OutError = "module '" + Modules[Index].Desc.Name
                    + "' depends on unknown module '" + Dependency + "'";
                return false;
            }
            if (!Modules[DependencyIndex].Desc.bEnabled)
            {
                OutError = "module '" + Modules[Index].Desc.Name
                    + "' depends on disabled module '" + Dependency + "'";
                return false;
            }
            if (!Visit(DependencyIndex))
            {
                return false;
            }
        }
        Color[Index] = 2;
        OutOrder.push_back(Modules[Index].Desc.Name);
        return true;
    };

    for (const int Root : Roots)
    {
        if (!Visit(Root))
        {
            return false;
        }
    }
    return true;
}

std::vector<FString> ModuleRegistry::ResolveLoadOrder(FString& OutError) const
{
    std::vector<FString> Order;
    if (!BuildOrder(OutError, Order))
    {
        return {};
    }
    return Order;
}

bool ModuleRegistry::InitializeAll(FString& OutError)
{
    if (bInitialized)
    {
        OutError = "module registry is already initialized";
        return false;
    }

    std::vector<FString> Order;
    if (!BuildOrder(OutError, Order))
    {
        return false;
    }

    for (const FString& Name : Order)
    {
        const int Index = IndexOf(Name);
        Entry& Current = Modules[static_cast<size_t>(Index)];

        FString ModuleError;
        bool bSucceeded = true;
        if (Current.Init)
        {
            bSucceeded = Current.Init(ModuleError);
        }

        if (!bSucceeded)
        {
            Current.Status = ModuleStatus::Failed;
            OutError = "module '" + Name + "' failed to initialize";
            if (!ModuleError.empty())
            {
                OutError += ": " + ModuleError;
            }

            // Geri alma: baslatilanlari ters sirada kapat.
            for (auto It = InitializedOrder.rbegin(); It != InitializedOrder.rend(); ++It)
            {
                const int PreviousIndex = IndexOf(*It);
                if (PreviousIndex < 0)
                {
                    continue;
                }
                Entry& Previous = Modules[static_cast<size_t>(PreviousIndex)];
                if (Previous.Shutdown)
                {
                    Previous.Shutdown();
                }
                Previous.Status = ModuleStatus::ShutDown;
            }
            InitializedOrder.clear();
            return false;
        }

        Current.Status = ModuleStatus::Initialized;
        InitializedOrder.push_back(Name);
    }

    bInitialized = true;
    return true;
}

void ModuleRegistry::ShutdownAll()
{
    for (auto It = InitializedOrder.rbegin(); It != InitializedOrder.rend(); ++It)
    {
        const int Index = IndexOf(*It);
        if (Index < 0)
        {
            continue;
        }
        Entry& Current = Modules[static_cast<size_t>(Index)];
        if (Current.Shutdown)
        {
            Current.Shutdown();
        }
        Current.Status = ModuleStatus::ShutDown;
    }
    InitializedOrder.clear();
    bInitialized = false;
}

const ModuleDescriptor* ModuleRegistry::Find(const FString& Name) const
{
    const int Index = IndexOf(Name);
    return Index < 0 ? nullptr : &Modules[static_cast<size_t>(Index)].Desc;
}

ModuleStatus ModuleRegistry::GetStatus(const FString& Name) const
{
    const int Index = IndexOf(Name);
    return Index < 0 ? ModuleStatus::Registered : Modules[static_cast<size_t>(Index)].Status;
}

bool ModuleRegistry::IsInitialized(const FString& Name) const
{
    return GetStatus(Name) == ModuleStatus::Initialized;
}

std::vector<FString> ModuleRegistry::Names() const
{
    std::vector<FString> Result;
    Result.reserve(Modules.size());
    for (const Entry& Item : Modules)
    {
        Result.push_back(Item.Desc.Name);
    }
    return Result;
}

void ModuleRegistry::Reset()
{
    ShutdownAll();
    Modules.clear();
}
} // namespace rgde
