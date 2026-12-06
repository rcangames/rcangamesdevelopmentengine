// RGDE - RCAN Games Development Engine
// Tools/rgde-cli/main.cpp
//
// Bagimsiz komut satiri araci. Unreal Engine kurulumu olmadan proje
// dosyalarini dogrular, modul yukleme sirasini cozer ve derleme adimlarini
// uretir. Editor ve Build Manager ayni cekirdek fonksiyonlari kullanir.
#include "RGDE/Core/RGDE_Core.h"
#include "RGDE/Core/ModuleCatalog.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace
{
void PrintUsage()
{
    std::printf(
        "RGDE CLI %s\n"
        "Kullanim:\n"
        "  rgde-cli validate <proje.rgdeproj>          Proje dosyasini dogrular\n"
        "  rgde-cli modules <proje.rgdeproj>           Modul yukleme sirasini cozer\n"
        "  rgde-cli catalog                            Bilinen modul katalogunu listeler\n"
        "  rgde-cli build <proje.rgdeproj> [secenekler] Derleme adimlarini uretir\n"
        "      --target=Debug|Development|Shipping    (varsayilan Development)\n"
        "      --platform=Windows|Linux|PS5|XboxSeriesX (varsayilan Windows)\n"
        "      --engine-root=<yol>                    UE5 kok dizini\n"
        "      --console-sdk                          Konsol SDK'sinin kurulu oldugunu bildirir\n"
        "      --no-cook | --no-pak                   Adimlari kapatir\n"
        "  rgde-cli --help\n",
        "0.1.0");
}

rgde::BuildTarget ParseTarget(const std::string& Text)
{
    if (Text == "Debug") return rgde::BuildTarget::Debug;
    if (Text == "Shipping") return rgde::BuildTarget::Shipping;
    return rgde::BuildTarget::Development;
}

rgde::TargetPlatform ParsePlatform(const std::string& Text)
{
    if (Text == "Linux") return rgde::TargetPlatform::Linux;
    if (Text == "PS5") return rgde::TargetPlatform::PS5;
    if (Text == "XboxSeriesX") return rgde::TargetPlatform::XboxSeriesX;
    return rgde::TargetPlatform::Windows;
}

bool StartsWith(const std::string& Text, const std::string& Prefix)
{
    return Text.size() >= Prefix.size() && Text.compare(0, Prefix.size(), Prefix) == 0;
}

std::string ValueAfterEquals(const std::string& Argument)
{
    const size_t Equals = Argument.find('=');
    return Equals == std::string::npos ? std::string() : Argument.substr(Equals + 1);
}

bool FileExists(const std::string& Path)
{
    std::ifstream Stream(Path, std::ios::binary);
    return static_cast<bool>(Stream);
}

// UnrealBuildTool -Project icin .uproject bekler. .rgdeproj verildiginde once
// ayni klasordeki ayni adli .uproject, yoksa depo kokundeki RGDE.uproject
// kullanilir.
std::string ResolveUProjectPath(const std::string& DescriptorPath)
{
    const size_t Slash = DescriptorPath.find_last_of("/\\");
    const std::string Directory = Slash == std::string::npos
        ? std::string(".")
        : DescriptorPath.substr(0, Slash);
    const std::string FileName = Slash == std::string::npos
        ? DescriptorPath
        : DescriptorPath.substr(Slash + 1);
    const size_t Dot = FileName.find_last_of('.');
    const std::string BaseName = Dot == std::string::npos ? FileName : FileName.substr(0, Dot);

    const std::string Candidate = Directory + "/" + BaseName + ".uproject";
    if (FileExists(Candidate))
    {
        return Candidate;
    }
    return "RGDE.uproject";
}

int CommandValidate(const std::string& Path)
{
    const rgde::ProjectLoadResult Result = rgde::LoadProjectDescriptor(Path);
    if (!Result.bOk)
    {
        std::printf("HATA: %s\n", Result.Error.c_str());
        return 1;
    }
    std::printf("Proje: %s (surum %s, UE %s)\n",
        Result.Settings.Name.c_str(),
        Result.Settings.Version.c_str(),
        Result.Settings.EngineAssociation.c_str());
    std::printf("Kalite profili : %s\n", rgde::ToString(Result.Settings.ActiveQualityProfile));
    std::printf("Etkin modul    : %zu\n", Result.Settings.EnabledModules.size());
    std::printf("Hedef platform : ");
    for (const std::string& Platform : Result.Settings.TargetPlatforms)
    {
        std::printf("%s ", Platform.c_str());
    }
    std::printf("\n");
    std::printf("Lumen=%d Nanite=%d RT=%d PathTracing=%d RCFG=%d RCSR=%d\n",
        Result.Settings.bEnableLumen ? 1 : 0,
        Result.Settings.bEnableNanite ? 1 : 0,
        Result.Settings.bEnableRayTracing ? 1 : 0,
        Result.Settings.bEnablePathTracing ? 1 : 0,
        Result.Settings.bEnableFrameGeneration ? 1 : 0,
        Result.Settings.UpscalerQuality);

    for (const std::string& Warning : Result.Warnings)
    {
        std::printf("UYARI: %s\n", Warning.c_str());
    }
    std::printf("SONUC: GECERLI\n");
    return 0;
}

int CommandModules(const std::string& Path)
{
    const rgde::ProjectLoadResult Result = rgde::LoadProjectDescriptor(Path);
    if (!Result.bOk)
    {
        std::printf("HATA: %s\n", Result.Error.c_str());
        return 1;
    }

    std::vector<rgde::ModuleDescriptor> Catalog = rgde::BuildDefaultModuleCatalog();
    std::vector<std::string> Warnings;
    rgde::ApplyProjectModuleSelection(Result.Settings, Catalog, Warnings);

    rgde::ModuleRegistry Registry;
    std::string Error;
    if (!rgde::PopulateRegistry(Registry, Catalog, Error))
    {
        std::printf("HATA: %s\n", Error.c_str());
        return 1;
    }

    const std::vector<std::string> Order = Registry.ResolveLoadOrder(Error);
    if (Order.empty())
    {
        std::printf("HATA (modul sirasi): %s\n", Error.c_str());
        return 1;
    }

    std::printf("Yukleme sirasi (%zu modul):\n", Order.size());
    int32_t Step = 1;
    for (const std::string& Name : Order)
    {
        const rgde::ModuleDescriptor* Descriptor = Registry.Find(Name);
        std::printf("  %2d. %-28s [%s]\n", Step++, Name.c_str(),
            Descriptor ? rgde::ToString(Descriptor->Phase) : "?");
    }
    for (const std::string& Warning : Warnings)
    {
        std::printf("UYARI: %s\n", Warning.c_str());
    }
    return 0;
}

int CommandCatalog()
{
    const std::vector<rgde::ModuleDescriptor> Catalog = rgde::BuildDefaultModuleCatalog();
    std::printf("%-28s %-8s %-7s %s\n", "MODUL", "FAZ", "SAHIP", "BAGIMLILIKLAR");
    for (const rgde::ModuleDescriptor& Descriptor : Catalog)
    {
        std::string Dependencies;
        for (const std::string& Dependency : Descriptor.Dependencies)
        {
            if (!Dependencies.empty())
            {
                Dependencies += ", ";
            }
            Dependencies += Dependency;
        }
        std::printf("%-28s %-8s %-7s %s\n",
            Descriptor.Name.c_str(),
            rgde::ToString(Descriptor.Phase),
            Descriptor.Owner.c_str(),
            Dependencies.empty() ? "-" : Dependencies.c_str());
    }
    return 0;
}

int CommandBuild(const std::string& Path, int ArgCount, char** Args)
{
    const rgde::ProjectLoadResult Result = rgde::LoadProjectDescriptor(Path);
    if (!Result.bOk)
    {
        std::printf("HATA: %s\n", Result.Error.c_str());
        return 1;
    }

    rgde::BuildRequest Request;
    Request.ProjectName = Result.Settings.Name;
    Request.ProjectFilePath = ResolveUProjectPath(Path);
    Request.Target = rgde::BuildTarget::Development;
    Request.Platform = rgde::TargetPlatform::Windows;

    for (int Index = 0; Index < ArgCount; ++Index)
    {
        const std::string Argument = Args[Index];
        if (StartsWith(Argument, "--target="))
        {
            Request.Target = ParseTarget(ValueAfterEquals(Argument));
        }
        else if (StartsWith(Argument, "--platform="))
        {
            Request.Platform = ParsePlatform(ValueAfterEquals(Argument));
        }
        else if (StartsWith(Argument, "--engine-root="))
        {
            Request.EngineRoot = ValueAfterEquals(Argument);
        }
        else if (Argument == "--console-sdk")
        {
            Request.bConsoleSdkAvailable = true;
        }
        else if (Argument == "--no-cook")
        {
            Request.bCook = false;
        }
        else if (Argument == "--no-pak")
        {
            Request.bPakAssets = false;
        }
    }

    const rgde::BuildValidation Validation = rgde::ValidateBuildRequest(Request);
    for (const std::string& Warning : Validation.Warnings)
    {
        std::printf("UYARI: %s\n", Warning.c_str());
    }
    for (const std::string& Error : Validation.Errors)
    {
        std::printf("HATA: %s\n", Error.c_str());
    }
    if (!Validation.bOk)
    {
        std::printf("SONUC: DERLEME ADIMLARI URETILMEDI\n");
        return 2;
    }

    std::printf("Derleme: %s / %s / %s\n",
        Request.ProjectName.c_str(),
        rgde::ToString(Request.Target),
        rgde::ToString(Request.Platform));
    int32_t Step = 1;
    for (const std::string& Command : rgde::GenerateBuildSteps(Request))
    {
        std::printf("  %d) %s\n", Step++, Command.c_str());
    }
    return 0;
}
} // namespace

int main(int ArgCount, char** Args)
{
    if (ArgCount < 2 || std::strcmp(Args[1], "--help") == 0 || std::strcmp(Args[1], "-h") == 0)
    {
        PrintUsage();
        return ArgCount < 2 ? 1 : 0;
    }

    const std::string Command = Args[1];
    if (Command == "catalog")
    {
        return CommandCatalog();
    }
    if (ArgCount < 3)
    {
        std::printf("HATA: '%s' icin proje dosyasi gerekli.\n", Command.c_str());
        return 1;
    }

    const std::string Path = Args[2];
    if (Command == "validate")
    {
        return CommandValidate(Path);
    }
    if (Command == "modules")
    {
        return CommandModules(Path);
    }
    if (Command == "build")
    {
        return CommandBuild(Path, ArgCount - 3, Args + 3);
    }

    std::printf("HATA: bilinmeyen komut '%s'\n", Command.c_str());
    PrintUsage();
    return 1;
}
