// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/QualityProfiles.cpp
#include "RGDE/Core/QualityProfiles.h"

#include <algorithm>
#include <cmath>

namespace rgde
{
namespace
{
float ScaleForUpscalerQuality(int32_t Quality)
{
    switch (Quality)
    {
    case 0: return 1.0f;   // kapali
    case 1: return 0.50f;  // performance
    case 2: return 0.58f;  // balanced
    case 3: return 0.67f;  // quality
    case 4: return 1.0f;   // native (DLAA benzeri, sadece keskinlestirme)
    default: return 0.58f;
    }
}

void ApplyGraphicsPreset(GraphicsSettings& Graphics, QualityProfile Profile)
{
    switch (Profile)
    {
    case QualityProfile::Low:
        Graphics = GraphicsSettings{};
        Graphics.bLumen = false;
        Graphics.bNanite = false;
        Graphics.bVirtualShadowMaps = false;
        Graphics.bVariableRateShading = true;
        Graphics.ShadowQuality = 1;
        Graphics.PostProcessQuality = 1;
        Graphics.ReflectionQuality = 1;
        break;
    case QualityProfile::Medium:
        Graphics = GraphicsSettings{};
        Graphics.bLumen = false;
        Graphics.bNanite = true;
        Graphics.bVariableRateShading = true;
        Graphics.ShadowQuality = 2;
        Graphics.PostProcessQuality = 2;
        Graphics.ReflectionQuality = 2;
        break;
    case QualityProfile::High:
        Graphics = GraphicsSettings{};
        Graphics.bLumen = true;
        Graphics.bNanite = true;
        Graphics.ShadowQuality = 3;
        Graphics.PostProcessQuality = 3;
        Graphics.ReflectionQuality = 3;
        break;
    case QualityProfile::Ultra:
        Graphics = GraphicsSettings{};
        Graphics.bLumen = true;
        Graphics.bNanite = true;
        Graphics.bHardwareRayTracing = true;
        Graphics.ShadowQuality = 4;
        Graphics.PostProcessQuality = 4;
        Graphics.ReflectionQuality = 4;
        break;
    }
}

int32_t UpscalerQualityFor(QualityProfile Profile)
{
    switch (Profile)
    {
    case QualityProfile::Low: return 1;
    case QualityProfile::Medium: return 2;
    case QualityProfile::High: return 3;
    case QualityProfile::Ultra: return 3;
    }
    return 2;
}
} // namespace

const char* ToString(QualityProfile Profile)
{
    switch (Profile)
    {
    case QualityProfile::Low: return "Low";
    case QualityProfile::Medium: return "Medium";
    case QualityProfile::High: return "High";
    case QualityProfile::Ultra: return "Ultra";
    }
    return "Unknown";
}

const char* ToString(HardwareTier Tier)
{
    switch (Tier)
    {
    case HardwareTier::Console: return "Console";
    case HardwareTier::HighEnd: return "High-End";
    case HardwareTier::MidRange: return "Mid-Range";
    case HardwareTier::LowEnd: return "Low-End";
    }
    return "Unknown";
}

float ResolutionSettings::GetRenderScale() const
{
    if (OutputWidth <= 0)
    {
        return 1.0f;
    }
    return static_cast<float>(InternalWidth) / static_cast<float>(OutputWidth);
}

HardwareTier DetectHardwareTier(const HardwareInfo& Info)
{
    if (Info.bIsConsole)
    {
        return HardwareTier::Console;
    }
    if (Info.VramMb >= 12000 && Info.bSupportsRayTracing)
    {
        return HardwareTier::HighEnd;
    }
    if (Info.VramMb >= 8000)
    {
        return HardwareTier::MidRange;
    }
    return HardwareTier::LowEnd;
}

void ApplyUpscalerPreset(ResolutionSettings& Settings, int32_t UpscalerQuality)
{
    const int32_t Clamped = std::clamp(UpscalerQuality, 0, 4);
    Settings.UpscalerQuality = Clamped;
    Settings.bTemporalUpscaling = Clamped != 0;

    const float Scale = ScaleForUpscalerQuality(Clamped);
    Settings.InternalWidth = static_cast<int32_t>(
        std::lround(static_cast<double>(Settings.OutputWidth) * static_cast<double>(Scale)));
    Settings.InternalHeight = static_cast<int32_t>(
        std::lround(static_cast<double>(Settings.OutputHeight) * static_cast<double>(Scale)));
    Settings.InternalWidth = std::max(1, Settings.InternalWidth);
    Settings.InternalHeight = std::max(1, Settings.InternalHeight);
}

ResolvedProfile ResolveProfile(QualityProfile Profile, const HardwareInfo& Info)
{
    return ResolveProfile(Profile, Info, 1920, 1080);
}

ResolvedProfile ResolveProfile(QualityProfile Profile, const HardwareInfo& Info,
    int32_t OutputWidth, int32_t OutputHeight)
{
    ResolvedProfile Result;
    Result.Hardware = Info;
    Result.Tier = DetectHardwareTier(Info);

    ApplyGraphicsPreset(Result.Graphics, Profile);

    Result.Resolution.OutputWidth = std::max(1, OutputWidth);
    Result.Resolution.OutputHeight = std::max(1, OutputHeight);
    Result.Resolution.Sharpness = Profile == QualityProfile::Low ? 0.55f : 0.35f;
    ApplyUpscalerPreset(Result.Resolution, UpscalerQualityFor(Profile));

    // Path tracing yalnizca Ultra + RT destekli + 16 GB uzeri VRAM'de acilir.
    if (Profile == QualityProfile::Ultra && Info.bSupportsRayTracing && Info.VramMb >= 16000)
    {
        Result.Graphics.bPathTracing = true;
        Result.Notes.push_back("Path tracing etkin: Ultra profil, RT destekli 16 GB uzeri VRAM.");
    }

    if (Profile == QualityProfile::Ultra || Info.bSupportsFrameGeneration)
    {
        // RCFG yalnizca talep varsa ve donanim destekliyorsa.
        Result.Resolution.bFrameGeneration = Info.bSupportsFrameGeneration && Profile != QualityProfile::Low;
        Result.Resolution.GeneratedFrameCount = Result.Resolution.bFrameGeneration ? 1 : 0;
    }

    // --- Donanim kisitlari ve gerekceler ---
    if (Result.Graphics.bPathTracing && !Result.Graphics.bHardwareRayTracing)
    {
        Result.Graphics.bPathTracing = false;
        Result.Notes.push_back("Path tracing kapatildi: donanim isin izleme (RT) desteklemiyor.");
    }
    if (Result.Graphics.bHardwareRayTracing && !Info.bSupportsRayTracing)
    {
        Result.Graphics.bHardwareRayTracing = false;
        Result.Graphics.bPathTracing = false;
        Result.Notes.push_back("Hardware ray tracing kapatildi: GPU destegi yok.");
    }
    if (!Info.bSupportsFrameGeneration && Result.Resolution.bFrameGeneration)
    {
        Result.Resolution.bFrameGeneration = false;
        Result.Resolution.GeneratedFrameCount = 0;
        Result.Notes.push_back("RCFG kapatildi: surucu/GPU frame generation desteklemiyor.");
    }

    if (Result.Tier == HardwareTier::LowEnd)
    {
        if (Result.Graphics.bLumen)
        {
            Result.Graphics.bLumen = false;
            Result.Notes.push_back("Lumen kapatildi: dusuk VRAM siniri (RGT yazilim GI fallback).");
        }
        if (Result.Graphics.bNanite)
        {
            Result.Graphics.bNanite = false;
            Result.Notes.push_back("Nanite kapatildi: dusuk VRAM siniri, klasik LOD kullanilacak.");
        }
        if (Result.Resolution.UpscalerQuality != 1)
        {
            ApplyUpscalerPreset(Result.Resolution, 1);
            Result.Notes.push_back("RCSR performans moduna alindi: dusuk seviye donanim.");
        }
    }

    if (Info.VramMb > 0 && Info.VramMb < 6000 && Result.Graphics.bPathTracing)
    {
        Result.Graphics.bPathTracing = false;
        Result.Notes.push_back("Path tracing kapatildi: 6 GB alti VRAM.");
    }

    if (Result.Resolution.bFrameGeneration && Result.Resolution.UpscalerQuality == 0)
    {
        ApplyUpscalerPreset(Result.Resolution, 2);
        Result.Notes.push_back("RCFG icin RCSR upscaling zorunlu; dengeli moda alindi.");
    }

    return Result;
}
} // namespace rgde
