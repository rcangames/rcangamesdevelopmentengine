// RGDE - RCAN Games Development Engine
// Engine/Core/Private/RGDE/Core/Json.cpp
#include "RGDE/Core/Json.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

namespace rgde
{
namespace
{
bool IsWhitespace(char C)
{
    return C == ' ' || C == '\t' || C == '\n' || C == '\r';
}

FString EscapeString(const FString& In)
{
    FString Out;
    Out.reserve(In.size() + 2);
    Out.push_back('"');
    for (const char C : In)
    {
        switch (C)
        {
        case '"': Out += "\\\""; break;
        case '\\': Out += "\\\\"; break;
        case '\n': Out += "\\n"; break;
        case '\r': Out += "\\r"; break;
        case '\t': Out += "\\t"; break;
        default:
            if (static_cast<unsigned char>(C) < 0x20)
            {
                char Buffer[8];
                std::snprintf(Buffer, sizeof(Buffer), "\\u%04x", static_cast<unsigned>(C));
                Out += Buffer;
            }
            else
            {
                Out.push_back(C);
            }
            break;
        }
    }
    Out.push_back('"');
    return Out;
}

void AppendUtf8(FString& Out, uint32_t CodePoint)
{
    if (CodePoint < 0x80)
    {
        Out.push_back(static_cast<char>(CodePoint));
    }
    else if (CodePoint < 0x800)
    {
        Out.push_back(static_cast<char>(0xC0 | (CodePoint >> 6)));
        Out.push_back(static_cast<char>(0x80 | (CodePoint & 0x3F)));
    }
    else
    {
        Out.push_back(static_cast<char>(0xE0 | (CodePoint >> 12)));
        Out.push_back(static_cast<char>(0x80 | ((CodePoint >> 6) & 0x3F)));
        Out.push_back(static_cast<char>(0x80 | (CodePoint & 0x3F)));
    }
}
} // namespace

struct JsonParser
{
    const FString& Text;
    size_t Pos = 0;

    explicit JsonParser(const FString& InText) : Text(InText) {}

    FString MakeError(const FString& Message) const
    {
        return Message + " (offset " + std::to_string(Pos) + ")";
    }

    void SkipWhitespace()
    {
        while (Pos < Text.size() && IsWhitespace(Text[Pos]))
        {
            ++Pos;
        }
    }

    bool MatchLiteral(const char* Literal)
    {
        const size_t Length = std::strlen(Literal);
        if (Text.compare(Pos, Length, Literal) == 0)
        {
            Pos += Length;
            return true;
        }
        return false;
    }

    bool ParseDocument(JsonValue& Out, FString& OutError)
    {
        SkipWhitespace();
        if (!ParseValue(Out, OutError))
        {
            return false;
        }
        SkipWhitespace();
        if (Pos != Text.size())
        {
            OutError = MakeError("trailing characters after document");
            return false;
        }
        return true;
    }

    bool ParseValue(JsonValue& Out, FString& OutError)
    {
        SkipWhitespace();
        if (Pos >= Text.size())
        {
            OutError = MakeError("unexpected end of input");
            return false;
        }

        switch (Text[Pos])
        {
        case '{': return ParseObject(Out, OutError);
        case '[': return ParseArray(Out, OutError);
        case '"':
        {
            FString Value;
            if (!ParseString(Value, OutError)) return false;
            Out = JsonValue::MakeString(Value);
            return true;
        }
        case 't':
            if (MatchLiteral("true")) { Out = JsonValue::MakeBool(true); return true; }
            OutError = MakeError("invalid literal, expected 'true'");
            return false;
        case 'f':
            if (MatchLiteral("false")) { Out = JsonValue::MakeBool(false); return true; }
            OutError = MakeError("invalid literal, expected 'false'");
            return false;
        case 'n':
            if (MatchLiteral("null")) { Out = JsonValue(); return true; }
            OutError = MakeError("invalid literal, expected 'null'");
            return false;
        default:
            return ParseNumber(Out, OutError);
        }
    }

    bool ParseNumber(JsonValue& Out, FString& OutError)
    {
        const char* Start = Text.c_str() + Pos;
        char* End = nullptr;
        const double Value = std::strtod(Start, &End);
        if (End == Start)
        {
            OutError = MakeError("invalid number");
            return false;
        }
        Pos += static_cast<size_t>(End - Start);
        Out = JsonValue::MakeNumber(Value);
        return true;
    }

    bool ParseHex4(uint32_t& Out)
    {
        if (Pos + 4 > Text.size())
        {
            return false;
        }
        uint32_t Value = 0;
        for (int32_t Index = 0; Index < 4; ++Index)
        {
            const char C = Text[Pos + static_cast<size_t>(Index)];
            uint32_t Digit = 0;
            if (C >= '0' && C <= '9') Digit = static_cast<uint32_t>(C - '0');
            else if (C >= 'a' && C <= 'f') Digit = static_cast<uint32_t>(C - 'a' + 10);
            else if (C >= 'A' && C <= 'F') Digit = static_cast<uint32_t>(C - 'A' + 10);
            else return false;
            Value = (Value << 4) | Digit;
        }
        Pos += 4;
        Out = Value;
        return true;
    }

    bool ParseString(FString& Out, FString& OutError)
    {
        if (Pos >= Text.size() || Text[Pos] != '"')
        {
            OutError = MakeError("expected string");
            return false;
        }
        ++Pos;
        Out.clear();
        while (Pos < Text.size())
        {
            const char C = Text[Pos];
            if (C == '"')
            {
                ++Pos;
                return true;
            }
            if (C == '\\')
            {
                ++Pos;
                if (Pos >= Text.size())
                {
                    break;
                }
                const char Escape = Text[Pos++];
                switch (Escape)
                {
                case '"': Out.push_back('"'); break;
                case '\\': Out.push_back('\\'); break;
                case '/': Out.push_back('/'); break;
                case 'b': Out.push_back('\b'); break;
                case 'f': Out.push_back('\f'); break;
                case 'n': Out.push_back('\n'); break;
                case 'r': Out.push_back('\r'); break;
                case 't': Out.push_back('\t'); break;
                case 'u':
                {
                    uint32_t CodePoint = 0;
                    if (!ParseHex4(CodePoint))
                    {
                        OutError = MakeError("invalid \\u escape");
                        return false;
                    }
                    AppendUtf8(Out, CodePoint);
                    break;
                }
                default:
                    OutError = MakeError("invalid escape sequence");
                    return false;
                }
                continue;
            }
            Out.push_back(C);
            ++Pos;
        }
        OutError = MakeError("unterminated string");
        return false;
    }

    bool ParseArray(JsonValue& Out, FString& OutError)
    {
        ++Pos; // '['
        Out = JsonValue::MakeArray();
        SkipWhitespace();
        if (Pos < Text.size() && Text[Pos] == ']')
        {
            ++Pos;
            return true;
        }
        while (true)
        {
            JsonValue Item;
            if (!ParseValue(Item, OutError)) return false;
            Out.AddItem(Item);
            SkipWhitespace();
            if (Pos >= Text.size())
            {
                OutError = MakeError("unterminated array");
                return false;
            }
            if (Text[Pos] == ',')
            {
                ++Pos;
                continue;
            }
            if (Text[Pos] == ']')
            {
                ++Pos;
                return true;
            }
            OutError = MakeError("expected ',' or ']'");
            return false;
        }
    }

    bool ParseObject(JsonValue& Out, FString& OutError)
    {
        ++Pos; // '{'
        Out = JsonValue::MakeObject();
        SkipWhitespace();
        if (Pos < Text.size() && Text[Pos] == '}')
        {
            ++Pos;
            return true;
        }
        while (true)
        {
            SkipWhitespace();
            FString Key;
            if (!ParseString(Key, OutError)) return false;
            SkipWhitespace();
            if (Pos >= Text.size() || Text[Pos] != ':')
            {
                OutError = MakeError("expected ':' after object key");
                return false;
            }
            ++Pos;
            JsonValue Value;
            if (!ParseValue(Value, OutError)) return false;
            Out.SetField(Key, Value);
            SkipWhitespace();
            if (Pos >= Text.size())
            {
                OutError = MakeError("unterminated object");
                return false;
            }
            if (Text[Pos] == ',')
            {
                ++Pos;
                continue;
            }
            if (Text[Pos] == '}')
            {
                ++Pos;
                return true;
            }
            OutError = MakeError("expected ',' or '}'");
            return false;
        }
    }
};

JsonValue JsonValue::MakeObject()
{
    JsonValue Value;
    Value.ValueType = Type::Object;
    return Value;
}

JsonValue JsonValue::MakeArray()
{
    JsonValue Value;
    Value.ValueType = Type::Array;
    return Value;
}

JsonValue JsonValue::MakeBool(bool Value)
{
    JsonValue Result;
    Result.ValueType = Type::Bool;
    Result.BoolValue = Value;
    return Result;
}

JsonValue JsonValue::MakeNumber(double Value)
{
    JsonValue Result;
    Result.ValueType = Type::Number;
    Result.NumberValue = Value;
    return Result;
}

JsonValue JsonValue::MakeString(const FString& Value)
{
    JsonValue Result;
    Result.ValueType = Type::String;
    Result.StringValue = Value;
    return Result;
}

bool JsonValue::AsBool(bool Default) const
{
    return ValueType == Type::Bool ? BoolValue : Default;
}

double JsonValue::AsNumber(double Default) const
{
    return ValueType == Type::Number ? NumberValue : Default;
}

FString JsonValue::AsString(const FString& Default) const
{
    return ValueType == Type::String ? StringValue : Default;
}

bool JsonValue::HasField(const FString& Key) const
{
    return ValueType == Type::Object && ObjectFields.find(Key) != ObjectFields.end();
}

const JsonValue* JsonValue::FindField(const FString& Key) const
{
    if (ValueType != Type::Object)
    {
        return nullptr;
    }
    const auto It = ObjectFields.find(Key);
    return It == ObjectFields.end() ? nullptr : &It->second;
}

void JsonValue::SetField(const FString& Key, JsonValue Value)
{
    if (ValueType != Type::Object)
    {
        ValueType = Type::Object;
    }
    ObjectFields[Key] = Value;
}

std::vector<FString> JsonValue::FieldNames() const
{
    std::vector<FString> Names;
    Names.reserve(ObjectFields.size());
    for (const auto& Pair : ObjectFields)
    {
        Names.push_back(Pair.first);
    }
    return Names;
}

FString JsonValue::GetStringOr(const FString& Key, const FString& Default) const
{
    const JsonValue* Field = FindField(Key);
    return Field ? Field->AsString(Default) : Default;
}

double JsonValue::GetNumberOr(const FString& Key, double Default) const
{
    const JsonValue* Field = FindField(Key);
    return Field ? Field->AsNumber(Default) : Default;
}

bool JsonValue::GetBoolOr(const FString& Key, bool Default) const
{
    const JsonValue* Field = FindField(Key);
    return Field ? Field->AsBool(Default) : Default;
}

void JsonValue::AddItem(JsonValue Value)
{
    if (ValueType != Type::Array)
    {
        ValueType = Type::Array;
    }
    ArrayItems.push_back(Value);
}

FString JsonValue::ToString(int Indent) const
{
    const FString Padding(static_cast<size_t>(std::max(0, Indent)), ' ');
    switch (ValueType)
    {
    case Type::Null:
        return "null";
    case Type::Bool:
        return BoolValue ? "true" : "false";
    case Type::Number:
    {
        std::ostringstream Stream;
        if (NumberValue == std::floor(NumberValue) && std::fabs(NumberValue) < 1e15)
        {
            Stream << static_cast<long long>(NumberValue);
        }
        else
        {
            Stream << NumberValue;
        }
        return Stream.str();
    }
    case Type::String:
        return EscapeString(StringValue);
    case Type::Array:
    {
        if (ArrayItems.empty())
        {
            return "[]";
        }
        FString Out = "[\n";
        for (size_t Index = 0; Index < ArrayItems.size(); ++Index)
        {
            Out += Padding + "  " + ArrayItems[Index].ToString(Indent + 2);
            Out += Index + 1 < ArrayItems.size() ? ",\n" : "\n";
        }
        Out += Padding + "]";
        return Out;
    }
    case Type::Object:
    {
        if (ObjectFields.empty())
        {
            return "{}";
        }
        FString Out = "{\n";
        size_t Emitted = 0;
        for (const auto& Pair : ObjectFields)
        {
            Out += Padding + "  " + EscapeString(Pair.first) + ": " + Pair.second.ToString(Indent + 2);
            Out += ++Emitted < ObjectFields.size() ? ",\n" : "\n";
        }
        Out += Padding + "}";
        return Out;
    }
    }
    return "null";
}

bool JsonValue::Parse(const FString& Text, JsonValue& Out, FString& OutError)
{
    JsonParser Parser(Text);
    return Parser.ParseDocument(Out, OutError);
}

bool JsonValue::ParseFile(const FString& Path, JsonValue& Out, FString& OutError)
{
    std::ifstream Stream(Path, std::ios::binary);
    if (!Stream)
    {
        OutError = "cannot open file: " + Path;
        return false;
    }
    std::ostringstream Buffer;
    Buffer << Stream.rdbuf();
    return Parse(Buffer.str(), Out, OutError);
}

bool JsonValue::SaveFile(const FString& Path, const JsonValue& Value, FString& OutError)
{
    std::ofstream Stream(Path, std::ios::binary);
    if (!Stream)
    {
        OutError = "cannot write file: " + Path;
        return false;
    }
    Stream << Value.ToString(0) << '\n';
    if (!Stream)
    {
        OutError = "write failed: " + Path;
        return false;
    }
    return true;
}
} // namespace rgde
