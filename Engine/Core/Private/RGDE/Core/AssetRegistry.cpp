// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/AssetRegistry.cpp
#include "RGDE/Core/AssetRegistry.h"

#include <algorithm>
#include <map>

namespace rgde
{
namespace
{
FString ExtensionOf(const FString& Path)
{
    const size_t Dot = Path.find_last_of('.');
    if (Dot == FString::npos || Dot + 1 >= Path.size())
    {
        return FString();
    }
    return ToLower(Path.substr(Dot + 1));
}
} // namespace

const char* ToString(AssetType Type)
{
    switch (Type)
    {
    case AssetType::Unknown: return "Unknown";
    case AssetType::Mesh: return "Mesh";
    case AssetType::Texture: return "Texture";
    case AssetType::Audio: return "Audio";
    case AssetType::Video: return "Video";
    case AssetType::Animation: return "Animation";
    case AssetType::Material: return "Material";
    case AssetType::Blueprint: return "Blueprint";
    case AssetType::Scene: return "Scene";
    case AssetType::Font: return "Font";
    }
    return "Unknown";
}

AssetType ClassifyAssetPath(const FString& Path)
{
    const FString Extension = ExtensionOf(Path);

    // 3B modeller
    if (Extension == "fbx" || Extension == "obj" || Extension == "gltf" || Extension == "glb")
        return AssetType::Mesh;

    // Dokular
    if (Extension == "png" || Extension == "jpg" || Extension == "jpeg" || Extension == "tga"
        || Extension == "exr" || Extension == "hdr" || Extension == "dds" || Extension == "bmp")
        return AssetType::Texture;

    // Ses
    if (Extension == "wav" || Extension == "ogg" || Extension == "mp3" || Extension == "flac")
        return AssetType::Audio;

    // Video / sinematik
    if (Extension == "mp4" || Extension == "mov" || Extension == "webm")
        return AssetType::Video;

    // Animasyon
    if (Extension == "anim" || Extension == "psa" || Extension == "fbxanim")
        return AssetType::Animation;

    // Materyal
    if (Extension == "mat" || Extension == "material")
        return AssetType::Material;

    // Gorsel programlama
    if (Extension == "bp" || Extension == "blueprint")
        return AssetType::Blueprint;

    // Sahne / harita
    if (Extension == "umap" || Extension == "level" || Extension == "scene" || Extension == "rgdescene")
        return AssetType::Scene;

    // Font
    if (Extension == "ttf" || Extension == "otf")
        return AssetType::Font;

    return AssetType::Unknown;
}

bool IsSupportedAssetExtension(const FString& Path)
{
    return ClassifyAssetPath(Path) != AssetType::Unknown;
}

int32_t AssetRegistry::IndexOf(const Guid& Id) const
{
    for (size_t Index = 0; Index < Records.size(); ++Index)
    {
        if (Records[Index].Id == Id)
        {
            return static_cast<int>(Index);
        }
    }
    return -1;
}

bool AssetRegistry::Register(const AssetRecord& Record, FString& OutError)
{
    if (!Record.Id.IsValid())
    {
        OutError = "asset id must be valid";
        return false;
    }
    if (Record.Path.empty())
    {
        OutError = "asset path must not be empty";
        return false;
    }
    if (IndexOf(Record.Id) >= 0)
    {
        OutError = "asset id already registered: " + Record.Id.ToString();
        return false;
    }
    for (const AssetRecord& Existing : Records)
    {
        if (Existing.Path == Record.Path)
        {
            OutError = "asset path already registered: " + Record.Path;
            return false;
        }
    }
    Records.push_back(Record);
    return true;
}

bool AssetRegistry::Remove(const Guid& Id)
{
    const int32_t Index = IndexOf(Id);
    if (Index < 0)
    {
        return false;
    }
    Records.erase(Records.begin() + Index);
    for (AssetRecord& Record : Records)
    {
        Record.Dependencies.erase(
            std::remove(Record.Dependencies.begin(), Record.Dependencies.end(), Id),
            Record.Dependencies.end());
    }
    return true;
}

const AssetRecord* AssetRegistry::Find(const Guid& Id) const
{
    const int32_t Index = IndexOf(Id);
    return Index < 0 ? nullptr : &Records[static_cast<size_t>(Index)];
}

const AssetRecord* AssetRegistry::FindByPath(const FString& Path) const
{
    for (const AssetRecord& Record : Records)
    {
        if (Record.Path == Path)
        {
            return &Record;
        }
    }
    return nullptr;
}

std::vector<Guid> AssetRegistry::AllIds() const
{
    std::vector<Guid> Ids;
    Ids.reserve(Records.size());
    for (const AssetRecord& Record : Records)
    {
        Ids.push_back(Record.Id);
    }
    return Ids;
}

bool AssetRegistry::AddDependency(const Guid& From, const Guid& To)
{
    const int32_t Index = IndexOf(From);
    if (Index < 0 || From == To)
    {
        return false;
    }
    AssetRecord& Record = Records[static_cast<size_t>(Index)];
    if (std::find(Record.Dependencies.begin(), Record.Dependencies.end(), To) != Record.Dependencies.end())
    {
        return false;
    }
    Record.Dependencies.push_back(To);
    return true;
}

std::vector<Guid> AssetRegistry::FindDanglingDependencies() const
{
    std::vector<Guid> Sources;
    for (const AssetRecord& Record : Records)
    {
        for (const Guid& Dependency : Record.Dependencies)
        {
            if (IndexOf(Dependency) < 0)
            {
                Sources.push_back(Record.Id);
                break;
            }
        }
    }
    return Sources;
}

std::vector<std::vector<Guid>> AssetRegistry::FindDuplicateContent() const
{
    std::map<uint64_t, std::vector<Guid>> Groups;
    for (const AssetRecord& Record : Records)
    {
        if (Record.ContentHash != 0)
        {
            Groups[Record.ContentHash].push_back(Record.Id);
        }
    }
    std::vector<std::vector<Guid>> Result;
    for (auto& Pair : Groups)
    {
        if (Pair.second.size() > 1)
        {
            Result.push_back(Pair.second);
        }
    }
    return Result;
}

std::vector<std::vector<Guid>> AssetRegistry::FindDuplicateSources() const
{
    std::map<FString, std::vector<Guid>> Groups;
    for (const AssetRecord& Record : Records)
    {
        if (!Record.SourceFile.empty())
        {
            Groups[Record.SourceFile].push_back(Record.Id);
        }
    }
    std::vector<std::vector<Guid>> Result;
    for (auto& Pair : Groups)
    {
        if (Pair.second.size() > 1)
        {
            Result.push_back(Pair.second);
        }
    }
    return Result;
}

std::vector<Guid> AssetRegistry::GetTransitiveDependencies(const Guid& Root) const
{
    std::vector<Guid> Result;
    std::vector<Guid> Stack;
    const AssetRecord* RootRecord = Find(Root);
    if (!RootRecord)
    {
        return Result;
    }
    Stack = RootRecord->Dependencies;

    while (!Stack.empty())
    {
        const Guid Current = Stack.back();
        Stack.pop_back();
        if (Current == Root)
        {
            continue;
        }
        if (std::find(Result.begin(), Result.end(), Current) != Result.end())
        {
            continue;
        }
        Result.push_back(Current);
        const AssetRecord* Record = Find(Current);
        if (Record)
        {
            for (const Guid& Child : Record->Dependencies)
            {
                Stack.push_back(Child);
            }
        }
    }
    return Result;
}

std::vector<Guid> AssetRegistry::GetReferencers(const Guid& Target) const
{
    std::vector<Guid> Referencers;
    for (const AssetRecord& Record : Records)
    {
        if (std::find(Record.Dependencies.begin(), Record.Dependencies.end(), Target) != Record.Dependencies.end())
        {
            Referencers.push_back(Record.Id);
        }
    }
    return Referencers;
}

std::vector<AssetTypeSummary> AssetRegistry::SummarizeByType() const
{
    std::map<AssetType, AssetTypeSummary> Summary;
    for (const AssetRecord& Record : Records)
    {
        AssetTypeSummary& Entry = Summary[Record.Type];
        Entry.Type = Record.Type;
        Entry.Count += 1;
        Entry.TotalBytes += Record.SizeBytes;
    }
    std::vector<AssetTypeSummary> Result;
    Result.reserve(Summary.size());
    for (auto& Pair : Summary)
    {
        Result.push_back(Pair.second);
    }
    return Result;
}

void AssetRegistry::Clear()
{
    Records.clear();
}
} // namespace rgde
