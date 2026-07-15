#pragma once

#include <charconv>
#include <cctype>
#include <cstdio>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace parse
{

class JsonValue
{
public:
    using Array = std::vector<JsonValue>;
    using Object = std::map<std::string, JsonValue>;
    using Value = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;

    JsonValue() = default;
    explicit JsonValue(std::nullptr_t) {}
    explicit JsonValue(bool value) : value_(value) {}
    explicit JsonValue(double value) : value_(value) {}
    explicit JsonValue(int value) : value_(static_cast<double>(value)) {}
    explicit JsonValue(std::string value) : value_(std::move(value)) {}
    explicit JsonValue(Array value) : value_(std::move(value)) {}
    explicit JsonValue(Object value) : value_(std::move(value)) {}

    bool IsNull() const { return std::holds_alternative<std::nullptr_t>(value_); }
    bool IsBool() const { return std::holds_alternative<bool>(value_); }
    bool IsNumber() const { return std::holds_alternative<double>(value_); }
    bool IsString() const { return std::holds_alternative<std::string>(value_); }
    bool IsArray() const { return std::holds_alternative<Array>(value_); }
    bool IsObject() const { return std::holds_alternative<Object>(value_); }

    bool AsBool() const { return std::get<bool>(value_); }
    double AsNumber() const { return std::get<double>(value_); }
    const std::string& AsString() const { return std::get<std::string>(value_); }
    const Array& AsArray() const { return std::get<Array>(value_); }
    Array& AsArray() { return std::get<Array>(value_); }
    const Object& AsObject() const { return std::get<Object>(value_); }
    Object& AsObject() { return std::get<Object>(value_); }

    const JsonValue* Find(const std::string& key) const
    {
        if (!IsObject())
        {
            return nullptr;
        }
        const Object& obj = AsObject();
        auto it = obj.find(key);
        return it == obj.end() ? nullptr : &it->second;
    }

    const JsonValue& operator[](const std::string& key) const
    {
        const JsonValue* found = Find(key);
        if (found == nullptr)
        {
            throw std::out_of_range("Json key not found: " + key);
        }
        return *found;
    }

    const JsonValue& operator[](size_t index) const
    {
        return AsArray().at(index);
    }

    static std::optional<JsonValue> Parse(std::string_view text)
    {
        Cursor cursor{text};
        cursor.SkipWhitespace();
        std::optional<JsonValue> value = ParseValue(cursor);
        if (!value)
        {
            return std::nullopt;
        }
        cursor.SkipWhitespace();
        return cursor.Eof() ? value : std::nullopt;
    }

    static std::string Serialize(const JsonValue& value, bool pretty = false)
    {
        std::ostringstream out;
        Write(out, value, pretty, 0);
        return out.str();
    }

private:
    struct Cursor
    {
        std::string_view text;
        size_t pos = 0;

        char Peek() const { return pos < text.size() ? text[pos] : '\0'; }
        char Next() { return pos < text.size() ? text[pos++] : '\0'; }
        bool Eof() const { return pos >= text.size(); }

        void SkipWhitespace()
        {
            while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos])))
            {
                ++pos;
            }
        }
    };

    static std::optional<JsonValue> ParseValue(Cursor& cursor)
    {
        cursor.SkipWhitespace();
        if (cursor.Eof())
        {
            return std::nullopt;
        }
        char ch = cursor.Peek();
        if (ch == '{')
        {
            return ParseObject(cursor);
        }
        if (ch == '[')
        {
            return ParseArray(cursor);
        }
        if (ch == '"')
        {
            auto str = ParseString(cursor);
            return str ? JsonValue(std::move(*str)) : std::nullopt;
        }
        if (ch == 't' || ch == 'f')
        {
            return ParseBool(cursor);
        }
        if (ch == 'n')
        {
            return ParseNull(cursor);
        }
        if (ch == '-' || std::isdigit(static_cast<unsigned char>(ch)))
        {
            return ParseNumber(cursor);
        }
        return std::nullopt;
    }

    static std::optional<JsonValue> ParseObject(Cursor& cursor)
    {
        cursor.Next();
        Object obj;
        cursor.SkipWhitespace();
        if (cursor.Peek() == '}')
        {
            cursor.Next();
            return JsonValue(std::move(obj));
        }

        while (!cursor.Eof())
        {
            cursor.SkipWhitespace();
            auto key = ParseString(cursor);
            if (!key)
            {
                return std::nullopt;
            }
            cursor.SkipWhitespace();
            if (cursor.Next() != ':')
            {
                return std::nullopt;
            }
            auto value = ParseValue(cursor);
            if (!value)
            {
                return std::nullopt;
            }
            obj[std::move(*key)] = std::move(*value);
            cursor.SkipWhitespace();
            char ch = cursor.Next();
            if (ch == ',')
            {
                continue;
            }
            if (ch == '}')
            {
                return JsonValue(std::move(obj));
            }
            return std::nullopt;
        }
        return std::nullopt;
    }

    static std::optional<JsonValue> ParseArray(Cursor& cursor)
    {
        cursor.Next();
        Array arr;
        cursor.SkipWhitespace();
        if (cursor.Peek() == ']')
        {
            cursor.Next();
            return JsonValue(std::move(arr));
        }

        while (!cursor.Eof())
        {
            auto value = ParseValue(cursor);
            if (!value)
            {
                return std::nullopt;
            }
            arr.push_back(std::move(*value));
            cursor.SkipWhitespace();
            char ch = cursor.Next();
            if (ch == ',')
            {
                continue;
            }
            if (ch == ']')
            {
                return JsonValue(std::move(arr));
            }
            return std::nullopt;
        }
        return std::nullopt;
    }

    static std::optional<std::string> ParseString(Cursor& cursor)
    {
        if (cursor.Next() != '"')
        {
            return std::nullopt;
        }
        std::string out;
        while (!cursor.Eof())
        {
            char ch = cursor.Next();
            if (ch == '"')
            {
                return out;
            }
            if (ch != '\\')
            {
                out += ch;
                continue;
            }
            char esc = cursor.Next();
            switch (esc)
            {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u':
            {
                uint32_t code = 0;
                for (int i = 0; i < 4; ++i)
                {
                    char hex = cursor.Next();
                    code <<= 4;
                    if (hex >= '0' && hex <= '9') code |= static_cast<uint32_t>(hex - '0');
                    else if (hex >= 'a' && hex <= 'f') code |= static_cast<uint32_t>(hex - 'a' + 10);
                    else if (hex >= 'A' && hex <= 'F') code |= static_cast<uint32_t>(hex - 'A' + 10);
                    else return std::nullopt;
                }
                EncodeUtf8(out, code);
                break;
            }
            default:
                return std::nullopt;
            }
        }
        return std::nullopt;
    }

    static void EncodeUtf8(std::string& out, uint32_t code)
    {
        if (code < 0x80)
        {
            out += static_cast<char>(code);
        }
        else if (code < 0x800)
        {
            out += static_cast<char>(0xC0 | (code >> 6));
            out += static_cast<char>(0x80 | (code & 0x3F));
        }
        else
        {
            out += static_cast<char>(0xE0 | (code >> 12));
            out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (code & 0x3F));
        }
    }

    static std::optional<JsonValue> ParseBool(Cursor& cursor)
    {
        if (cursor.text.substr(cursor.pos, 4) == "true")
        {
            cursor.pos += 4;
            return JsonValue(true);
        }
        if (cursor.text.substr(cursor.pos, 5) == "false")
        {
            cursor.pos += 5;
            return JsonValue(false);
        }
        return std::nullopt;
    }

    static std::optional<JsonValue> ParseNull(Cursor& cursor)
    {
        if (cursor.text.substr(cursor.pos, 4) == "null")
        {
            cursor.pos += 4;
            return JsonValue(nullptr);
        }
        return std::nullopt;
    }

    static std::optional<JsonValue> ParseNumber(Cursor& cursor)
    {
        size_t start = cursor.pos;
        if (cursor.Peek() == '-')
        {
            cursor.Next();
        }
        while (std::isdigit(static_cast<unsigned char>(cursor.Peek())))
        {
            cursor.Next();
        }
        if (cursor.Peek() == '.')
        {
            cursor.Next();
            while (std::isdigit(static_cast<unsigned char>(cursor.Peek())))
            {
                cursor.Next();
            }
        }
        char ch = cursor.Peek();
        if (ch == 'e' || ch == 'E')
        {
            cursor.Next();
            if (cursor.Peek() == '+' || cursor.Peek() == '-')
            {
                cursor.Next();
            }
            while (std::isdigit(static_cast<unsigned char>(cursor.Peek())))
            {
                cursor.Next();
            }
        }

        std::string token(cursor.text.substr(start, cursor.pos - start));
        double value = 0.0;
        auto [_, ec] = std::from_chars(token.data(), token.data() + token.size(), value);
        if (ec != std::errc())
        {
            return std::nullopt;
        }
        return JsonValue(value);
    }

    static void Write(std::ostream& out, const JsonValue& value, bool pretty, int indent)
    {
        std::visit([&](auto&& arg)
        {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::nullptr_t>)
            {
                out << "null";
            }
            else if constexpr (std::is_same_v<T, bool>)
            {
                out << (arg ? "true" : "false");
            }
            else if constexpr (std::is_same_v<T, double>)
            {
                out << arg;
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                WriteString(out, arg);
            }
            else if constexpr (std::is_same_v<T, Array>)
            {
                WriteArray(out, arg, pretty, indent);
            }
            else if constexpr (std::is_same_v<T, Object>)
            {
                WriteObject(out, arg, pretty, indent);
            }
        }, value.value_);
    }

    static void WriteString(std::ostream& out, const std::string& str)
    {
        out << '"';
        for (char ch : str)
        {
            switch (ch)
            {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (static_cast<unsigned char>(ch) < 0x20)
                {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(ch));
                    out << buf;
                }
                else
                {
                    out << ch;
                }
            }
        }
        out << '"';
    }

    static void Indent(std::ostream& out, int level)
    {
        for (int i = 0; i < level; ++i)
        {
            out << "  ";
        }
    }

    static void WriteArray(std::ostream& out, const Array& arr, bool pretty, int indent)
    {
        if (arr.empty())
        {
            out << "[]";
            return;
        }
        if (pretty)
        {
            out << "[";
            for (size_t i = 0; i < arr.size(); ++i)
            {
                out << "\n";
                Indent(out, indent + 1);
                Write(out, arr[i], true, indent + 1);
                if (i + 1 < arr.size())
                {
                    out << ",";
                }
            }
            out << "\n";
            Indent(out, indent);
            out << "]";
        }
        else
        {
            out << "[";
            for (size_t i = 0; i < arr.size(); ++i)
            {
                if (i > 0)
                {
                    out << ",";
                }
                Write(out, arr[i], false, indent + 1);
            }
            out << "]";
        }
    }

    static void WriteObject(std::ostream& out, const Object& obj, bool pretty, int indent)
    {
        if (obj.empty())
        {
            out << "{}";
            return;
        }
        if (pretty)
        {
            out << "{";
            size_t i = 0;
            for (const auto& [key, value] : obj)
            {
                out << "\n";
                Indent(out, indent + 1);
                WriteString(out, key);
                out << ": ";
                Write(out, value, true, indent + 1);
                if (i + 1 < obj.size())
                {
                    out << ",";
                }
                ++i;
            }
            out << "\n";
            Indent(out, indent);
            out << "}";
        }
        else
        {
            out << "{";
            size_t i = 0;
            for (const auto& [key, value] : obj)
            {
                if (i > 0)
                {
                    out << ",";
                }
                WriteString(out, key);
                out << ":";
                Write(out, value, false, indent + 1);
                ++i;
            }
            out << "}";
        }
    }

    Value value_;
};

} // namespace parse
