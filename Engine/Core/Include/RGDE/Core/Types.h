// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/Types.h
//
// Motor-bagimsiz (host-independent) temel tipler. Bu katman Unreal Engine'e
// bagimli degildir; hem UE modulleri hem de bagimsiz araclar (rgde-cli) ayni
// tipleri kullanir. Boylece cekirdek mantik UE5 olmadan test edilebilir.
#pragma once

#include <cstdint>
#include <string>

namespace rgde
{
using FString = std::string;

// 128-bit kimlik. GUID'ler kalici varlik kimligi icin kullanilir.
struct Guid
{
    uint64_t High = 0;
    uint64_t Low = 0;

    bool IsValid() const { return High != 0 || Low != 0; }
    bool operator==(const Guid& Other) const { return High == Other.High && Low == Other.Low; }
    bool operator!=(const Guid& Other) const { return !(*this == Other); }
    bool operator<(const Guid& Other) const
    {
        return High != Other.High ? High < Other.High : Low < Other.Low;
    }

    // "0123456789abcdef0123456789abcdef" biciminde 32 karakterlik onaltilik metin.
    FString ToString() const;

    // Sifir olmayan rastgele kimlik uretir.
    static Guid New();

    // 32 karakterlik onaltilik metni cozer. Gecersiz girdide gecersiz (0) Guid doner.
    static Guid FromString(const FString& In);
};

// Unreal'in FString'i yerine motor-bagimsiz katmanda kullanilan yardimcilar.
FString ToLower(FString In);
FString ToUpper(FString In);
bool EndsWith(const FString& In, const FString& Suffix);
bool StartsWith(const FString& In, const FString& Prefix);
} // namespace rgde
