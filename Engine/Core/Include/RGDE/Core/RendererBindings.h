// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/RendererBindings.h
//
// Cozulen kalite profilini (RGT/RCSR) UE5 renderer console degiskenlerine
// cevirir. Ceviri motor-bagimsizdir: isim/deger ciftleri burada uretilir,
// UE5 tarafi bunlari IConsoleManager ile uygular. Boylece esleme tablosu
// UE5 olmadan test edilebilir ve tek dogruluk kaynagi olarak kalir.
//
// Kapsam disi: RCFG (kare uretimi) bir motor CVar'i degil, surucu/API
// entegrasyonudur; bu yuzden burada sahte bir CVar uretilmez.
#pragma once

#include "RGDE/Core/QualityProfiles.h"

#include <vector>

namespace rgde
{
struct ConsoleVariableAssignment
{
    FString Name;   // ornek: "r.Nanite"
    FString Value;  // ornek: "1"
};

// ResolvedProfile -> UE5 console degisken listesi. Sira baglayicidir: bagimli
// bir CVar (or. r.Lumen.HardwareRayTracing) onkosulundan sonra gelir.
std::vector<ConsoleVariableAssignment> BuildRendererCVars(const ResolvedProfile& Profile);

// Listede verilen isimde bir atama varsa degerini dondurur; yoksa nullptr.
const FString* FindCVarValue(const std::vector<ConsoleVariableAssignment>& Assignments, const FString& Name);
} // namespace rgde
