// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/BuildConfig.cpp
#include "RGDE/Core/BuildConfig.h"

namespace rgde
{
namespace
{
FString Quote(const FString& In)
{
    return "\"" + In + "\"";
}

FString EngineRootOrPlaceholder(const BuildRequest& Request)
{
    return Request.EngineRoot.empty() ? FString("<UE5_ROOT>") : Request.EngineRoot;
}
} // namespace

const char* ToString(BuildTarget Target)
{
    switch (Target)
    {
    case BuildTarget::Debug: return "Debug";
    case BuildTarget::Development: return "Development";
    case BuildTarget::Shipping: return "Shipping";
    }
    return "Development";
}

const char* ToString(TargetPlatform Platform)
{
    switch (Platform)
    {
    case TargetPlatform::Windows: return "Windows";
    case TargetPlatform::Linux: return "Linux";
    case TargetPlatform::PS5: return "PS5";
    case TargetPlatform::XboxSeriesX: return "XboxSeriesX";
    }
    return "Unknown";
}

const char* ToUnrealPlatformId(TargetPlatform Platform)
{
    switch (Platform)
    {
    case TargetPlatform::Windows: return "Win64";
    case TargetPlatform::Linux: return "Linux";
    case TargetPlatform::PS5: return "PS5";
    case TargetPlatform::XboxSeriesX: return "XSX";
    }
    return "Win64";
}

BuildValidation ValidateBuildRequest(const BuildRequest& Request)
{
    BuildValidation Result;

    if (Request.ProjectName.empty())
    {
        Result.Errors.push_back("Proje adi bos olamaz.");
    }
    if (Request.ProjectFilePath.empty())
    {
        Result.Errors.push_back("Proje dosyasi (.uproject) belirtilmeli.");
    }

    const bool bConsole = Request.Platform == TargetPlatform::PS5
        || Request.Platform == TargetPlatform::XboxSeriesX;
    if (bConsole && !Request.bConsoleSdkAvailable)
    {
        Result.Errors.push_back(
            FString(ToString(Request.Platform))
            + " derlemesi icin platform ureticisinin SDK'si ve gelistirici yetkisi gerekir. "
              "SDK kurulmadan bu hedef derlenemez.");
    }

    if (Request.bPakAssets && !Request.bCook)
    {
        Result.Errors.push_back("Varlik paketleme (pak) icin cook adimi zorunludur.");
    }

    if (Request.Target == BuildTarget::Shipping && Request.bIncludeDebugSymbols)
    {
        Result.Warnings.push_back(
            "Shipping hedefinde debug sembolleri ayri arsivde tutulmalidir; paket boyutu artar.");
    }
    if (Request.Target == BuildTarget::Debug && Request.bPakAssets)
    {
        Result.Warnings.push_back(
            "Debug hedefinde paketleme yavastir; gelistirme icin Development onerilir.");
    }
    if (Request.EngineRoot.empty())
    {
        Result.Warnings.push_back(
            "EngineRoot bos: komutlarda <UE5_ROOT> yer tutucusu kullanilacak.");
    }

    Result.bOk = Result.Errors.empty();
    return Result;
}

FString GenerateEditorBuildCommand(const BuildRequest& Request)
{
    const FString Root = EngineRootOrPlaceholder(Request);
    const FString Project = Request.ProjectFilePath;

    if (Request.Platform == TargetPlatform::Linux)
    {
        return Quote(Root + "/Engine/Build/BatchFiles/Linux/Build.sh")
            + " RGDEEditor Linux Development -Project=" + Quote(Project) + " -WaitMutex";
    }

    return Quote(Root + "/Engine/Build/BatchFiles/Build.bat")
        + " RGDEEditor " + ToUnrealPlatformId(Request.Platform)
        + " Development -Project=" + Quote(Project) + " -WaitMutex";
}

std::vector<FString> GenerateBuildSteps(const BuildRequest& Request)
{
    std::vector<FString> Steps;
    const FString Root = EngineRootOrPlaceholder(Request);

    Steps.push_back(GenerateEditorBuildCommand(Request));

    const bool bLinux = Request.Platform == TargetPlatform::Linux;
    const FString Uat = bLinux
        ? Root + "/Engine/Build/BatchFiles/RunUAT.sh"
        : Root + "/Engine/Build/BatchFiles/RunUAT.bat";

    FString Command = Quote(Uat) + " BuildCookRun"
        + " -project=" + Quote(Request.ProjectFilePath)
        + " -noP4"
        + " -platform=" + ToUnrealPlatformId(Request.Platform)
        + " -clientconfig=" + ToString(Request.Target)
        + " -build";

    if (Request.bCook)
    {
        Command += " -cook";
    }
    if (Request.bPakAssets)
    {
        Command += " -pak";
    }
    if (Request.bUseIoStore)
    {
        Command += " -iostore";
    }
    if (Request.bArchive)
    {
        Command += " -stage -archive -archivedirectory=" + Quote(Request.ArchiveDirectory);
    }

    Steps.push_back(Command);
    return Steps;
}
} // namespace rgde
