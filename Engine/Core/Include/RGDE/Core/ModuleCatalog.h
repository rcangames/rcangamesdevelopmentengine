// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/ModuleCatalog.h
//
// RGDE modul katalogu: motorun bildigi tum moduller, fazlari ve bagimliliklari.
// Proje tanimlayicisindaki 'modules' listesi bu katalog uzerinden cozulur.
// UE5 tarafinda ayni katalog RGDEEditor modulunun acilis sirasini belirler.
#pragma once

#include "RGDE/Core/ModuleRegistry.h"
#include "RGDE/Core/ProjectDescriptor.h"

#include <vector>

namespace rgde
{
// Tum RGDE modullerinin varsayilan tanimi (hepsi etkin).
std::vector<ModuleDescriptor> BuildDefaultModuleCatalog();

// Projedeki 'modules' listesine gore katalogdaki bEnabled bayraklarini ayarlar.
// Projede olmayan katalog modulleri devre disi kalir; projede olup katalogda
// bulunmayan adlar OutWarnings'e eklenir.
void ApplyProjectModuleSelection(const ProjectSettings& Settings,
    std::vector<ModuleDescriptor>& Catalog,
    std::vector<FString>& OutWarnings);

// Katalogu bir ModuleRegistry'ye (baslatma fonksiyonlari olmadan) aktarir.
bool PopulateRegistry(ModuleRegistry& Registry,
    const std::vector<ModuleDescriptor>& Catalog,
    FString& OutError);
} // namespace rgde
