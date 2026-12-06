// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/ProjectDescriptor.h
//
// .rgdeproj proje tanimlayicisi: proje adi, surum, etkin RCAN modulleri, hedef
// platformlar ve grafik ozellik bayraklari. Editor ve Build Manager bu dosyayi
// tek dogruluk kaynagi olarak kullanir.
#pragma once

#include "RGDE/Core/QualityProfiles.h"
#include "RGDE/Core/Types.h"

#include <vector>

namespace rgde
{
struct ProjectSettings
{
    FString Name = "Untitled";
    FString Version = "0.1.0";
    FString EngineAssociation = "5.4";
    FString DefaultMap = "/Game/Maps/Main";

    std::vector<FString> EnabledModules;      // Modul adlari (ModuleRegistry ile ayni)
    std::vector<FString> TargetPlatforms;     // "Windows", "PS5", "XboxSeriesX"
    std::vector<FString> ExtraContentPaths;   // "/Game", "/RCAN/Content"

    QualityProfile ActiveQualityProfile = QualityProfile::High;
    bool bEnableLumen = true;
    bool bEnableNanite = true;
    bool bEnableRayTracing = false;
    bool bEnablePathTracing = false;
    bool bEnableFrameGeneration = false;
    int32_t UpscalerQuality = 2;
};

struct ProjectLoadResult
{
    bool bOk = false;
    FString Error;
    std::vector<FString> Warnings; // bilinmeyen alanlar, dusurulen degerler
    ProjectSettings Settings;
};

// JSON metninden ayristirir ve dogrular.
ProjectLoadResult ParseProjectDescriptor(const FString& JsonText);

// Dosyadan okur.
ProjectLoadResult LoadProjectDescriptor(const FString& Path);

// Proje tanimlayicisini JSON metnine cevirir.
FString SerializeProjectDescriptor(const ProjectSettings& Settings);

bool SaveProjectDescriptor(const FString& Path, const ProjectSettings& Settings, FString& OutError);

// Yeni proje icin varsayilan tanimlayici (Templates/ ile ayni alanlar).
ProjectSettings MakeDefaultProjectSettings(const FString& InName);
} // namespace rgde
