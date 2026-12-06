// RGDE - RCAN Games Development Engine
// Engine/Core/Include/RGDE/Core/Json.h
//
// Bagimliliksiz minimal JSON okuyucu/yazici. .rgdeproj proje dosyalari ve
// platform konfigurasyonlari bu katman uzerinden okunur. Harici kutuphane
// kullanilmaz; boylece cekirdek her platformda ayni sekilde derlenir.
#pragma once

#include "RGDE/Core/Types.h"

#include <map>
#include <vector>

namespace rgde
{
struct JsonParser;

class JsonValue
{
public:
    enum class Type
    {
        Null,
        Bool,
        Number,
        String,
        Array,
        Object
    };

    JsonValue() = default;

    static JsonValue MakeObject();
    static JsonValue MakeArray();
    static JsonValue MakeBool(bool Value);
    static JsonValue MakeNumber(double Value);
    static JsonValue MakeString(const FString& Value);

    Type GetType() const { return ValueType; }
    bool IsNull() const { return ValueType == Type::Null; }
    bool IsObject() const { return ValueType == Type::Object; }
    bool IsArray() const { return ValueType == Type::Array; }
    bool IsString() const { return ValueType == Type::String; }
    bool IsNumber() const { return ValueType == Type::Number; }
    bool IsBool() const { return ValueType == Type::Bool; }

    bool AsBool(bool Default = false) const;
    double AsNumber(double Default = 0.0) const;
    FString AsString(const FString& Default = FString()) const;

    // Nesne alanlari
    bool HasField(const FString& Key) const;
    const JsonValue* FindField(const FString& Key) const;
    void SetField(const FString& Key, JsonValue Value);
    std::vector<FString> FieldNames() const;

    // Kolaylik okuyuculari: alan yoksa veya tip uyusmuyorsa Default doner.
    FString GetStringOr(const FString& Key, const FString& Default = FString()) const;
    double GetNumberOr(const FString& Key, double Default = 0.0) const;
    bool GetBoolOr(const FString& Key, bool Default = false) const;

    // Dizi elemanlari
    void AddItem(JsonValue Value);
    const std::vector<JsonValue>& Items() const { return ArrayItems; }
    size_t Num() const { return ArrayItems.size(); }

    // Serilestirme
    FString ToString(int Indent = 0) const;

    // Ayristirma
    static bool Parse(const FString& Text, JsonValue& Out, FString& OutError);
    static bool ParseFile(const FString& Path, JsonValue& Out, FString& OutError);
    static bool SaveFile(const FString& Path, const JsonValue& Value, FString& OutError);

private:
    friend struct JsonParser;

    Type ValueType = Type::Null;
    bool BoolValue = false;
    double NumberValue = 0.0;
    FString StringValue;
    std::vector<JsonValue> ArrayItems;
    std::map<FString, JsonValue> ObjectFields;
};
} // namespace rgde
