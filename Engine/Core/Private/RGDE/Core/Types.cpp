// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/Types.cpp
#include "RGDE/Core/Types.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <random>

namespace rgde
{
FString Guid::ToString() const
{
    char Buffer[40];
    std::snprintf(Buffer, sizeof(Buffer), "%016llx%016llx",
        static_cast<unsigned long long>(High),
        static_cast<unsigned long long>(Low));
    return FString(Buffer);
}

Guid Guid::New()
{
    static std::mt19937_64 Rng(std::random_device{}());
    Guid Result;
    Result.High = Rng();
    Result.Low = Rng();
    if (!Result.IsValid())
    {
        Result.Low = 1;
    }
    return Result;
}

Guid Guid::FromString(const FString& In)
{
    Guid Result;
    if (In.size() != 32)
    {
        return Result;
    }

    auto ParseHalf = [](const FString& Text) -> uint64_t {
        uint64_t Value = 0;
        for (const char C : Text)
        {
            int32_t Digit = 0;
            if (C >= '0' && C <= '9') Digit = C - '0';
            else if (C >= 'a' && C <= 'f') Digit = C - 'a' + 10;
            else if (C >= 'A' && C <= 'F') Digit = C - 'A' + 10;
            else return 0;
            Value = (Value << 4) | static_cast<uint64_t>(Digit);
        }
        return Value;
    };

    Result.High = ParseHalf(In.substr(0, 16));
    Result.Low = ParseHalf(In.substr(16, 16));
    return Result;
}

FString ToLower(FString In)
{
    std::transform(In.begin(), In.end(), In.begin(),
        [](unsigned char C) { return static_cast<char>(std::tolower(C)); });
    return In;
}

FString ToUpper(FString In)
{
    std::transform(In.begin(), In.end(), In.begin(),
        [](unsigned char C) { return static_cast<char>(std::toupper(C)); });
    return In;
}

bool EndsWith(const FString& In, const FString& Suffix)
{
    return In.size() >= Suffix.size()
        && In.compare(In.size() - Suffix.size(), Suffix.size(), Suffix) == 0;
}

bool StartsWith(const FString& In, const FString& Prefix)
{
    return In.size() >= Prefix.size() && In.compare(0, Prefix.size(), Prefix) == 0;
}
} // namespace rgde
