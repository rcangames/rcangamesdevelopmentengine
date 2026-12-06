// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/RendererBindings.cpp
#include "RGDE/Core/RendererBindings.h"

#include <algorithm>
#include <cmath>

namespace rgde
{
namespace
{
FString Bool(bool bValue)
{
    return bValue ? "1" : "0";
}

FString Int(int32_t Value)
{
    return std::to_string(Value);
}

// r.ShadowQuality / sg.ShadowQuality 0..5 araligini kullanir; cekirdekteki
// 0..3 kalite adimlarini esit araliklarla esle.
int32_t ShadowQualityCVar(int32_t Quality)
{
    static const int32_t Map[] = { 0, 2, 3, 5 };
    return Map[std::clamp<int32_t>(Quality, 0, 3)];
}

// r.PostProcessAAQuality / sg.PostProcessQuality 0..6 araligini kullanir.
int32_t PostProcessCVar(int32_t Quality)
{
    static const int32_t Map[] = { 0, 2, 4, 6 };
    return Map[std::clamp<int32_t>(Quality, 0, 3)];
}

void Add(std::vector<ConsoleVariableAssignment>& Out, const char* Name, const FString& Value)
{
    Out.push_back({ Name, Value });
}
} // namespace

std::vector<ConsoleVariableAssignment> BuildRendererCVars(const ResolvedProfile& Profile)
{
    const GraphicsSettings& Graphics = Profile.Graphics;
    const ResolutionSettings& Resolution = Profile.Resolution;

    std::vector<ConsoleVariableAssignment> Out;
    Out.reserve(20);

    // Aydinlatma / yansima yontemi. 0 = kapali, 1 = Lumen, 2 = ekran uzayi.
    Add(Out, "r.DynamicGlobalIlluminationMethod", Int(Graphics.bLumen ? 1 : 0));
    Add(Out, "r.Lumen.DiffuseIndirect.Allow", Bool(Graphics.bLumen));
    Add(Out, "r.ReflectionMethod", Int(Graphics.bLumen ? 1 : 2));
    Add(Out, "r.Lumen.Reflections.Allow", Bool(Graphics.bLumen));

    // Geometri.
    Add(Out, "r.Nanite", Bool(Graphics.bNanite));

    // Golgeler.
    Add(Out, "r.Shadow.Virtual.Enable", Bool(Graphics.bVirtualShadowMaps));
    Add(Out, "r.ShadowQuality", Int(ShadowQualityCVar(Graphics.ShadowQuality)));
    Add(Out, "sg.ShadowQuality", Int(std::clamp<int32_t>(Graphics.ShadowQuality, 0, 3)));

    // Donanim isin izleme yalnizca destekleniyorsa acilir; Lumen RT yolu
    // Lumen kapaliyken anlamsizdir.
    const bool bUseHwRayTracing = Graphics.bHardwareRayTracing;
    Add(Out, "r.RayTracing", Bool(bUseHwRayTracing));
    Add(Out, "r.RayTracing.Shadows", Bool(bUseHwRayTracing));
    Add(Out, "r.RayTracing.Reflections", Bool(bUseHwRayTracing));
    Add(Out, "r.Lumen.HardwareRayTracing", Bool(bUseHwRayTracing && Graphics.bLumen));
    Add(Out, "r.PathTracing", Bool(Graphics.bPathTracing));

    // Degisken hizli golgeleme (VRS).
    Add(Out, "r.VRS.Enable", Bool(Graphics.bVariableRateShading));

    // Post-process / anti-aliasing kalitesi.
    Add(Out, "r.PostProcessAAQuality", Int(PostProcessCVar(Graphics.PostProcessQuality)));
    Add(Out, "sg.PostProcessQuality", Int(PostProcessCVar(Graphics.PostProcessQuality)));
    Add(Out, "sg.ReflectionQuality", Int(std::clamp<int32_t>(Graphics.ReflectionQuality, 0, 3)));

    // RCSR: dahili cozunurluk -> r.ScreenPercentage. Olcek 0 ise (gecersiz
    // profil) 100'e dusurulur; ekran yuzdesi 1'in altina inmez.
    const float RenderScale = Resolution.GetRenderScale();
    int32_t ScreenPercentage = 100;
    if (RenderScale > 0.0f)
    {
        ScreenPercentage = static_cast<int32_t>(std::lround(RenderScale * 100.0f));
        ScreenPercentage = std::clamp(ScreenPercentage, 1, 100);
    }
    Add(Out, "r.ScreenPercentage", Int(ScreenPercentage));
    Add(Out, "r.TemporalAA.Upsampling", Bool(Resolution.bTemporalUpscaling));

    return Out;
}

const FString* FindCVarValue(const std::vector<ConsoleVariableAssignment>& Assignments, const FString& Name)
{
    for (const ConsoleVariableAssignment& Assignment : Assignments)
    {
        if (Assignment.Name == Name)
        {
            return &Assignment.Value;
        }
    }
    return nullptr;
}
} // namespace rgde
