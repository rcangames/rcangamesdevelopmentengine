// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/QualityProfiles.h
//
// RCAN Graphics (RGT), RCAN Super Resolution (RCSR), RCAN Frame Generation
// (RCFG) ayarlarinin donanima ve secilen kalite profiline gore cozulmesi.
// Desteklenmeyen ozellikler sessizce acilmaz; dusurulur ve gerekce uretilir.
#pragma once

#include "RGDE/Core/Types.h"

#include <vector>

namespace rgde
{
enum class QualityProfile
{
    Low = 0,
    Medium = 1,
    High = 2,
    Ultra = 3
};

const char* ToString(QualityProfile Profile);

enum class HardwareTier
{
    Console,
    HighEnd,   // >= 12 GB VRAM, RT destekli
    MidRange,  // >= 8 GB VRAM
    LowEnd
};

const char* ToString(HardwareTier Tier);

struct HardwareInfo
{
    FString GpuName;
    uint64_t VramMb = 0;
    uint32_t CpuCores = 0;
    bool bSupportsRayTracing = false;
    bool bSupportsFrameGeneration = false;
    bool bIsConsole = false;
};

struct GraphicsSettings
{
    bool bLumen = true;
    bool bNanite = true;
    bool bVirtualShadowMaps = true;
    bool bHardwareRayTracing = false;
    bool bPathTracing = false;
    bool bVariableRateShading = false;

    int32_t ShadowQuality = 2;
    int32_t PostProcessQuality = 2;
    int32_t ReflectionQuality = 2;
};

struct ResolutionSettings
{
    int32_t InternalWidth = 1920;
    int32_t InternalHeight = 1080;
    int32_t OutputWidth = 1920;
    int32_t OutputHeight = 1080;

    // RCSR
    int32_t UpscalerQuality = 2;   // 0=off, 1=performance, 2=balanced, 3=quality, 4=native
    float Sharpness = 0.4f;
    bool bTemporalUpscaling = true;

    // RCFG
    bool bFrameGeneration = false;
    int32_t GeneratedFrameCount = 0;

    // Hesaplanan olcek (InternalWidth / OutputWidth).
    float GetRenderScale() const;
};

struct ResolvedProfile
{
    GraphicsSettings Graphics;
    ResolutionSettings Resolution;
    HardwareInfo Hardware;
    HardwareTier Tier = HardwareTier::MidRange;
    std::vector<FString> Notes; // dusurulen ozelliklerin gerekceleri
};

HardwareTier DetectHardwareTier(const HardwareInfo& Info);

// Profil + donanim -> nihai ayarlar. Desteklenmeyen ozellikler kapatilir ve
// Notes'a gerekce eklenir.
ResolvedProfile ResolveProfile(QualityProfile Profile, const HardwareInfo& Info);

// Cikis cozunurlugu verilen varyant: dahili cozunurluk (RCSR) bu cikisa gore
// hesaplanir. UE5 tarafi gercek viewport boyutunu buradan besler.
ResolvedProfile ResolveProfile(QualityProfile Profile, const HardwareInfo& Info,
    int32_t OutputWidth, int32_t OutputHeight);

// Baslangic dahili cozunurluk tablosu (RCSR olceklemesi icin).
void ApplyUpscalerPreset(ResolutionSettings& Settings, int32_t UpscalerQuality);
} // namespace rgde
