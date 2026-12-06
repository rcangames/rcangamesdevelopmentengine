// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/ProjectDescriptor.cpp
#include "RGDE/Core/ProjectDescriptor.h"

#include "RGDE/Core/Json.h"

#include <algorithm>

namespace rgde
{
namespace
{
bool IsKnownTopLevelKey(const FString& Key)
{
    static const char* const Known[] = {
        "name", "version", "engineAssociation", "defaultMap",
        "modules", "targetPlatforms", "contentPaths",
        "qualityProfile", "rendering"
    };
    for (const char* Candidate : Known)
    {
        if (Key == Candidate)
        {
            return true;
        }
    }
    return false;
}

bool ParseQualityProfile(const FString& Text, QualityProfile& Out)
{
    const FString Normalized = ToLower(Text);
    if (Normalized == "low") { Out = QualityProfile::Low; return true; }
    if (Normalized == "medium") { Out = QualityProfile::Medium; return true; }
    if (Normalized == "high") { Out = QualityProfile::High; return true; }
    if (Normalized == "ultra") { Out = QualityProfile::Ultra; return true; }
    return false;
}

void ReadStringArray(const JsonValue& Root, const char* Key, std::vector<FString>& Out)
{
    const JsonValue* Array = Root.FindField(Key);
    if (!Array || !Array->IsArray())
    {
        return;
    }
    for (const JsonValue& Item : Array->Items())
    {
        if (Item.IsString())
        {
            Out.push_back(Item.AsString());
        }
    }
}
} // namespace

ProjectLoadResult ParseProjectDescriptor(const FString& JsonText)
{
    ProjectLoadResult Result;

    JsonValue Root;
    FString ParseError;
    if (!JsonValue::Parse(JsonText, Root, ParseError))
    {
        Result.Error = "JSON ayristirma hatasi: " + ParseError;
        return Result;
    }
    if (!Root.IsObject())
    {
        Result.Error = "Proje dosyasi bir JSON nesnesi olmali.";
        return Result;
    }

    ProjectSettings Settings;

    for (const FString& Key : Root.FieldNames())
    {
        if (!IsKnownTopLevelKey(Key))
        {
            Result.Warnings.push_back("Bilinmeyen alan yok sayildi: '" + Key + "'");
        }
    }

    Settings.Name = Root.GetStringOr("name");
    if (Settings.Name.empty())
    {
        Result.Error = "Proje dosyasinda zorunlu 'name' alani eksik.";
        return Result;
    }

    Settings.Version = Root.GetStringOr("version", Settings.Version);
    Settings.EngineAssociation = Root.GetStringOr("engineAssociation", Settings.EngineAssociation);
    Settings.DefaultMap = Root.GetStringOr("defaultMap", Settings.DefaultMap);

    ReadStringArray(Root, "modules", Settings.EnabledModules);
    ReadStringArray(Root, "targetPlatforms", Settings.TargetPlatforms);
    ReadStringArray(Root, "contentPaths", Settings.ExtraContentPaths);

    if (Root.HasField("qualityProfile"))
    {
        const FString ProfileText = Root.GetStringOr("qualityProfile");
        if (!ParseQualityProfile(ProfileText, Settings.ActiveQualityProfile))
        {
            Result.Warnings.push_back("Gecersiz qualityProfile '" + ProfileText
                + "'; varsayilan High kullanildi.");
        }
    }

    const JsonValue* Rendering = Root.FindField("rendering");
    if (Rendering && Rendering->IsObject())
    {
        Settings.bEnableLumen = Rendering->GetBoolOr("lumen", Settings.bEnableLumen);
        Settings.bEnableNanite = Rendering->GetBoolOr("nanite", Settings.bEnableNanite);
        Settings.bEnableRayTracing = Rendering->GetBoolOr("rayTracing", Settings.bEnableRayTracing);
        Settings.bEnablePathTracing = Rendering->GetBoolOr("pathTracing", Settings.bEnablePathTracing);
        Settings.bEnableFrameGeneration =
            Rendering->GetBoolOr("frameGeneration", Settings.bEnableFrameGeneration);

        if (Rendering->HasField("upscalerQuality"))
        {
            const double Raw = Rendering->GetNumberOr("upscalerQuality", Settings.UpscalerQuality);
            const int32_t Clamped = static_cast<int32_t>(std::clamp(Raw, 0.0, 4.0));
            if (Raw < 0.0 || Raw > 4.0)
            {
                Result.Warnings.push_back("upscalerQuality 0-4 araligina kirpildi.");
            }
            Settings.UpscalerQuality = Clamped;
        }
    }
    else if (Rendering)
    {
        Result.Warnings.push_back("'rendering' alani nesne olmali; yok sayildi.");
    }

    // Tutarlilik: path tracing hardware ray tracing gerektirir.
    if (Settings.bEnablePathTracing && !Settings.bEnableRayTracing)
    {
        Settings.bEnableRayTracing = true;
        Result.Warnings.push_back(
            "pathTracing=true iken rayTracing otomatik etkinlestirildi.");
    }
    // RCFG RCSR upscaling gerektirir.
    if (Settings.bEnableFrameGeneration && Settings.UpscalerQuality == 0)
    {
        Settings.UpscalerQuality = 2;
        Result.Warnings.push_back(
            "frameGeneration=true iken upscalerQuality dengeli moda (2) alindi.");
    }

    if (Settings.EnabledModules.empty())
    {
        Result.Warnings.push_back("'modules' bos: yalnizca Engine.Core yuklenecek.");
    }
    if (Settings.TargetPlatforms.empty())
    {
        Result.Warnings.push_back("'targetPlatforms' bos: varsayilan olarak Windows kabul edildi.");
        Settings.TargetPlatforms.push_back("Windows");
    }

    Result.bOk = true;
    Result.Settings = Settings;
    return Result;
}

ProjectLoadResult LoadProjectDescriptor(const FString& Path)
{
    ProjectLoadResult Result;

    JsonValue Root;
    FString ReadError;
    if (!JsonValue::ParseFile(Path, Root, ReadError))
    {
        Result.Error = ReadError;
        return Result;
    }

    return ParseProjectDescriptor(Root.ToString(0));
}

FString SerializeProjectDescriptor(const ProjectSettings& Settings)
{
    JsonValue Root = JsonValue::MakeObject();
    Root.SetField("name", JsonValue::MakeString(Settings.Name));
    Root.SetField("version", JsonValue::MakeString(Settings.Version));
    Root.SetField("engineAssociation", JsonValue::MakeString(Settings.EngineAssociation));
    Root.SetField("defaultMap", JsonValue::MakeString(Settings.DefaultMap));

    JsonValue Modules = JsonValue::MakeArray();
    for (const FString& Module : Settings.EnabledModules)
    {
        Modules.AddItem(JsonValue::MakeString(Module));
    }
    Root.SetField("modules", Modules);

    JsonValue Platforms = JsonValue::MakeArray();
    for (const FString& Platform : Settings.TargetPlatforms)
    {
        Platforms.AddItem(JsonValue::MakeString(Platform));
    }
    Root.SetField("targetPlatforms", Platforms);

    JsonValue ContentPaths = JsonValue::MakeArray();
    for (const FString& Path : Settings.ExtraContentPaths)
    {
        ContentPaths.AddItem(JsonValue::MakeString(Path));
    }
    Root.SetField("contentPaths", ContentPaths);

    Root.SetField("qualityProfile", JsonValue::MakeString(ToString(Settings.ActiveQualityProfile)));

    JsonValue Rendering = JsonValue::MakeObject();
    Rendering.SetField("lumen", JsonValue::MakeBool(Settings.bEnableLumen));
    Rendering.SetField("nanite", JsonValue::MakeBool(Settings.bEnableNanite));
    Rendering.SetField("rayTracing", JsonValue::MakeBool(Settings.bEnableRayTracing));
    Rendering.SetField("pathTracing", JsonValue::MakeBool(Settings.bEnablePathTracing));
    Rendering.SetField("frameGeneration", JsonValue::MakeBool(Settings.bEnableFrameGeneration));
    Rendering.SetField("upscalerQuality", JsonValue::MakeNumber(Settings.UpscalerQuality));
    Root.SetField("rendering", Rendering);

    return Root.ToString(0);
}

bool SaveProjectDescriptor(const FString& Path, const ProjectSettings& Settings, FString& OutError)
{
    JsonValue Root;
    FString ParseError;
    if (!JsonValue::Parse(SerializeProjectDescriptor(Settings), Root, ParseError))
    {
        OutError = "Serilestirme hatasi: " + ParseError;
        return false;
    }
    return JsonValue::SaveFile(Path, Root, OutError);
}

ProjectSettings MakeDefaultProjectSettings(const FString& InName)
{
    ProjectSettings Settings;
    Settings.Name = InName;
    Settings.EnabledModules = {
        "Engine.Core",
        "RCAN.RGT",
        "RCAN.RCSR",
        "RCAN.RCNI",
        "RCAN.RCPS",
        "RCAN.RCWT",
        "RCAN.RCAT",
        "RCAN.RCMT",
        "RCAN.RCPT",
        "Editor.UI",
        "Editor.Viewport",
        "Editor.ContentBrowser",
        "Editor.PerformanceMonitor",
        "Editor.BuildManager"
    };
    Settings.TargetPlatforms = {"Windows"};
    Settings.ExtraContentPaths = {"/Game", "/RCAN/Content"};
    Settings.ActiveQualityProfile = QualityProfile::High;
    return Settings;
}
} // namespace rgde
