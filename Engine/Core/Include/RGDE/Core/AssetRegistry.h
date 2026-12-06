// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/AssetRegistry.h
//
// Varlik (asset) kayit defteri: varlik turu siniflandirma, bagimlilik grafigi,
// eksik bagimlilik tespiti, icerik ozdesligi ile kopya tespiti ve tur bazli
// ozet. Editor icerik tarayicisi (Content Browser) ve Build Manager bu katmani
// kullanir.
#pragma once

#include "RGDE/Core/Types.h"

#include <map>
#include <vector>

namespace rgde
{
enum class AssetType
{
    Unknown,
    Mesh,
    Texture,
    Audio,
    Video,
    Animation,
    Material,
    Blueprint,
    Scene,
    Font
};

const char* ToString(AssetType Type);

// Dosya uzantisina gore varlik turu (desteklenen import formatlari dahil).
AssetType ClassifyAssetPath(const FString& Path);
bool IsSupportedAssetExtension(const FString& Path);

struct AssetRecord
{
    Guid Id;
    FString Path;              // proje-ici goreli yol ("/Game/Props/Crate")
    FString SourceFile;        // kaynak dosya ("Content/Props/Crate.fbx")
    AssetType Type = AssetType::Unknown;
    uint64_t SizeBytes = 0;
    uint64_t ContentHash = 0;  // icerik ozdesligi (kopya tespiti)
    int32_t LodCount = 1;
    bool bStreamable = false;
    std::vector<Guid> Dependencies;
};

struct AssetTypeSummary
{
    AssetType Type = AssetType::Unknown;
    size_t Count = 0;
    uint64_t TotalBytes = 0;
};

class AssetRegistry
{
public:
    bool Register(const AssetRecord& Record, FString& OutError);
    bool Remove(const Guid& Id);
    const AssetRecord* Find(const Guid& Id) const;
    const AssetRecord* FindByPath(const FString& Path) const;

    size_t Num() const { return Records.size(); }
    std::vector<Guid> AllIds() const;

    // Var olan bir kayda bagimlilik ekler (kayit yoksa false).
    bool AddDependency(const Guid& From, const Guid& To);

    // Kayitli olmayan varliklara isaret eden bagimliliklar (Id + eksik hedef).
    std::vector<Guid> FindDanglingDependencies() const;

    // Ayni ContentHash'e sahip varlik gruplari (yalnizca >1 elemanli gruplar).
    std::vector<std::vector<Guid>> FindDuplicateContent() const;

    // Ayni SourceFile'i paylasan kayitlar (cift import tespiti).
    std::vector<std::vector<Guid>> FindDuplicateSources() const;

    // Verilen varligin dogrudan ve dolayli bagimliliklari (tekrarsiz).
    std::vector<Guid> GetTransitiveDependencies(const Guid& Root) const;

    // Root'a bagimli olan varliklar (silme oncesi kontrol icin).
    std::vector<Guid> GetReferencers(const Guid& Target) const;

    std::vector<AssetTypeSummary> SummarizeByType() const;

    void Clear();

private:
    std::vector<AssetRecord> Records;
    int32_t IndexOf(const Guid& Id) const;
};
} // namespace rgde
