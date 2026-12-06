// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/BuildConfig.h
//
// Derleme hedefi/platform dogrulamasi ve UnrealBuildTool/RunUAT komut dizisi
// uretimi. Konsol platformlari yalnizca ilgili SDK ve gelistirici yetkisi
// mevcut oldugunda gecerlidir; bu katman bunu zorunlu tutar.
#pragma once

#include "RGDE/Core/Types.h"

#include <vector>

namespace rgde
{
enum class BuildTarget
{
    Debug,
    Development,
    Shipping
};

const char* ToString(BuildTarget Target);

enum class TargetPlatform
{
    Windows,
    Linux,
    PS5,
    XboxSeriesX
};

const char* ToString(TargetPlatform Platform);
const char* ToUnrealPlatformId(TargetPlatform Platform); // "Win64", "Linux", "PS5", "XSX"

struct BuildRequest
{
    FString ProjectName = "RGDE";
    FString ProjectFilePath;       // "RGDE.uproject"
    FString EngineRoot;            // UE5 kok dizini
    BuildTarget Target = BuildTarget::Development;
    TargetPlatform Platform = TargetPlatform::Windows;
    bool bCook = true;
    bool bPakAssets = true;
    bool bUseIoStore = true;
    bool bArchive = true;
    FString ArchiveDirectory = "Build/Packaged";
    bool bConsoleSdkAvailable = false; // ilgili platform SDK'si kurulu mu
    bool bIncludeDebugSymbols = false;
};

struct BuildValidation
{
    bool bOk = false;
    std::vector<FString> Errors;
    std::vector<FString> Warnings;
};

BuildValidation ValidateBuildRequest(const BuildRequest& Request);

// BuildCookRun adim listesini uretir (kabuk betigi olarak calistirilabilir).
std::vector<FString> GenerateBuildSteps(const BuildRequest& Request);

// Editor ikili dosyasini derlemek icin UBT komutu.
FString GenerateEditorBuildCommand(const BuildRequest& Request);
} // namespace rgde
