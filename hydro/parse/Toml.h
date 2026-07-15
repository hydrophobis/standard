#pragma once

#include <cctype>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace parse
{

struct TomlValue
{
    using Value = std::variant<std::nullptr_t, bool, int64_t, double, std::string, std::vector<TomlValue>>;
    Value data;

    TomlValue() = default;
    explicit TomlValue(std::nullptr_t) {}
    explicit TomlValue(bool v) : data(v) {}
    explicit TomlValue(int64_t v) : data(v) {}
    explicit TomlValue(double v) : data(v) {}
    explicit TomlValue(std::string v) : data(std::move(v)) {}
    explicit TomlValue(std::vector<TomlValue> v) : data(std::move(v)) {}

    bool IsBool() const { return std::holds_alternative<bool>(data); }
    bool IsInt() const { return std::holds_alternative<int64_t>(data); }
    bool IsDouble() const { return std::holds_alternative<double>(data); }
    bool IsString() const { return std::holds_alternative<std::string>(data); }
    bool IsArray() const { return std::holds_alternative<std::vector<TomlValue>>(data); }

    bool AsBool() const { return std::get<bool>(data); }
    int64_t AsInt() const { return std::get<int64_t>(data); }
    double AsDouble() const { return std::get<double>(data); }
    const std::string& AsString() const { return std::get<std::string>(data); }
    const std::vector<TomlValue>& AsArray() const { return std::get<std::vector<TomlValue>>(data); }
};

class TomlTable
{
public:
    bool Has(const std::string& key) const
    {
        return values_.find(key) != values_.end();
    }

    const TomlValue* Get(const std::string& key) const
    {
        auto it = values_.find(key);
        return it == values_.end() ? nullptr : &it->second;
    }

    const TomlTable* Section(const std::string& name) const
    {
        auto it = sections_.find(name);
        return it == sections_.end() ? nullptr : &it->second;
    }

    TomlTable* Section(const std::string& name)
    {
        auto it = sections_.find(name);
        return it == sections_.end() ? nullptr : &it->second;
    }

    template<typename T>
    T GetOr(const std::string& key, const T& fallback) const
    {
        const TomlValue* value = Get(key);
        if (value == nullptr)
        {
            return fallback;
        }
        if constexpr (std::is_same_v<T, bool>)
        {
            return value->IsBool() ? value->AsBool() : fallback;
        }
        else if constexpr (std::is_same_v<T, std::string>)
        {
            return value->IsString() ? value->AsString() : fallback;
        }
        else if constexpr (std::is_integral_v<T>)
        {
            return value->IsInt() ? static_cast<T>(value->AsInt()) : fallback;
        }
        else if constexpr (std::is_floating_point_v<T>)
        {
            if (value->IsDouble())
            {
                return static_cast<T>(value->AsDouble());
            }
            if (value->IsInt())
            {
                return static_cast<T>(value->AsInt());
            }
            return fallback;
        }
        return fallback;
    }

    const std::unordered_map<std::string, TomlValue>& Values() const
    {
        return values_;
    }

    const std::unordered_map<std::string, TomlTable>& Sections() const
    {
        return sections_;
    }

    static TomlTable Parse(std::string_view text)
    {
        TomlTable root;
        TomlTable* current = &root;
        std::vector<std::string> lines = SplitLines(text);

        for (const std::string& raw : lines)
        {
            std::string_view line = Strip(raw);
            if (line.empty() || line[0] == '#')
            {
                continue;
            }

            if (line.front() == '[')
            {
                size_t end = line.find(']');
                if (end == std::string_view::npos)
                {
                    throw std::runtime_error("Toml: unterminated section header");
                }
                std::string section(line.substr(1, end - 1));
                current = &Navigate(root, section);
                continue;
            }

            size_t eq = line.find('=');
            if (eq == std::string_view::npos)
            {
                throw std::runtime_error("Toml: line without '='");
            }
            std::string key = std::string(Strip(line.substr(0, eq)));
            std::string_view rest = Strip(line.substr(eq + 1));
            current->values_[std::move(key)] = ParseValue(rest);
        }
        return root;
    }

    static TomlTable ParseFile(const std::filesystem::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            throw std::runtime_error("Could not open file: " + path.string());
        }
        std::stringstream ss;
        ss << file.rdbuf();
        return Parse(ss.str());
    }

private:
    static std::vector<std::string> SplitLines(std::string_view text)
    {
        std::vector<std::string> lines;
        std::string current;
        for (size_t i = 0; i < text.size(); ++i)
        {
            char ch = text[i];
            if (ch == '\n')
            {
                if (!current.empty() && current.back() == '\r')
                {
                    current.pop_back();
                }
                lines.push_back(std::move(current));
                current.clear();
            }
            else
            {
                current += ch;
            }
        }
        if (!current.empty())
        {
            if (!current.empty() && current.back() == '\r')
            {
                current.pop_back();
            }
            lines.push_back(std::move(current));
        }
        return lines;
    }

    static std::string_view Strip(std::string_view in)
    {
        size_t start = 0;
        while (start < in.size() && std::isspace(static_cast<unsigned char>(in[start])))
        {
            ++start;
        }
        size_t end = in.size();
        while (end > start && std::isspace(static_cast<unsigned char>(in[end - 1])))
        {
            --end;
        }
        return in.substr(start, end - start);
    }

    static TomlTable& Navigate(TomlTable& root, std::string_view section)
    {
        TomlTable* node = &root;
        size_t start = 0;
        while (start < section.size())
        {
            size_t dot = section.find('.', start);
            std::string part;
            if (dot == std::string_view::npos)
            {
                part = std::string(Strip(section.substr(start)));
                start = section.size();
            }
            else
            {
                part = std::string(Strip(section.substr(start, dot - start)));
                start = dot + 1;
            }
            if (!part.empty() && part.front() == '"' && part.back() == '"')
            {
                part = part.substr(1, part.size() - 2);
            }
            node = &node->sections_[part];
        }
        return *node;
    }

    static TomlValue ParseValue(std::string_view& rest)
    {
        rest = Strip(rest);
        if (rest.empty())
        {
            throw std::runtime_error("Toml: empty value");
        }
        char ch = rest.front();
        if (ch == '"')
        {
            return ParseString(rest);
        }
        if (ch == '\'')
        {
            return ParseLiteralString(rest);
        }
        if (ch == '[')
        {
            return ParseArray(rest);
        }
        if (rest.substr(0, 4) == "true")
        {
            rest = rest.substr(4);
            StripComment(rest);
            return TomlValue(true);
        }
        if (rest.substr(0, 5) == "false")
        {
            rest = rest.substr(5);
            StripComment(rest);
            return TomlValue(false);
        }
        return ParseNumber(rest);
    }

    static void StripComment(std::string_view& rest)
    {
        rest = Strip(rest);
        if (!rest.empty() && rest.front() == '#')
        {
            rest = std::string_view();
        }
    }

    static TomlValue ParseString(std::string_view& rest)
    {
        if (rest.size() >= 3 && rest.substr(0, 3) == "\"\"\"")
        {
            rest = rest.substr(3);
            std::string out;
            while (!rest.empty())
            {
                if (rest.size() >= 3 && rest.substr(0, 3) == "\"\"\"")
                {
                    rest = rest.substr(3);
                    break;
                }
                out += rest.front();
                rest = rest.substr(1);
            }
            return TomlValue(std::move(out));
        }
        rest = rest.substr(1);
        std::string out;
        while (!rest.empty() && rest.front() != '"')
        {
            if (rest.front() == '\\' && rest.size() > 1)
            {
                char esc = rest[1];
                switch (esc)
                {
                case 'n': out += '\n'; break;
                case 't': out += '\t'; break;
                case 'r': out += '\r'; break;
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                default: out += esc; break;
                }
                rest = rest.substr(2);
            }
            else
            {
                out += rest.front();
                rest = rest.substr(1);
            }
        }
        if (!rest.empty())
        {
            rest = rest.substr(1);
        }
        StripComment(rest);
        return TomlValue(std::move(out));
    }

    static TomlValue ParseLiteralString(std::string_view& rest)
    {
        rest = rest.substr(1);
        std::string out;
        while (!rest.empty() && rest.front() != '\'')
        {
            out += rest.front();
            rest = rest.substr(1);
        }
        if (!rest.empty())
        {
            rest = rest.substr(1);
        }
        StripComment(rest);
        return TomlValue(std::move(out));
    }

    static TomlValue ParseNumber(std::string_view& rest)
    {
        size_t end = 0;
        bool isFloat = false;
        while (end < rest.size() && rest[end] != '#' && rest[end] != ',' && rest[end] != ']' && rest[end] != '\n')
        {
            if (rest[end] == '.' || rest[end] == 'e' || rest[end] == 'E')
            {
                isFloat = true;
            }
            ++end;
        }
        std::string token(rest.substr(0, end));
        rest = rest.substr(end);
        StripComment(rest);

        std::string compact;
        for (char c : token)
        {
            if (c != '_')
            {
                compact += c;
            }
        }

        if (isFloat)
        {
            double value = 0.0;
            auto [_, ec] = std::from_chars(compact.data(), compact.data() + compact.size(), value);
            if (ec != std::errc())
            {
                throw std::runtime_error("Toml: invalid number: " + compact);
            }
            return TomlValue(value);
        }
        int64_t value = 0;
        auto [_, ec] = std::from_chars(compact.data(), compact.data() + compact.size(), value);
        if (ec != std::errc())
        {
            double f = 0.0;
            auto [__, ec2] = std::from_chars(compact.data(), compact.data() + compact.size(), f);
            if (ec2 != std::errc())
            {
                throw std::runtime_error("Toml: invalid number: " + compact);
            }
            return TomlValue(f);
        }
        return TomlValue(value);
    }

    static TomlValue ParseArray(std::string_view& rest)
    {
        rest = rest.substr(1);
        std::vector<TomlValue> items;
        while (true)
        {
            rest = Strip(rest);
            while (!rest.empty() && rest.front() == '\n')
            {
                rest = rest.substr(1);
                rest = Strip(rest);
            }
            if (rest.empty())
            {
                throw std::runtime_error("Toml: unterminated array");
            }
            if (rest.front() == ']')
            {
                rest = rest.substr(1);
                break;
            }
            items.push_back(ParseValue(rest));
            rest = Strip(rest);
            if (rest.empty())
            {
                throw std::runtime_error("Toml: unterminated array");
            }
            if (rest.front() == ',')
            {
                rest = rest.substr(1);
            }
            else if (rest.front() == ']')
            {
                rest = rest.substr(1);
                break;
            }
            else
            {
                throw std::runtime_error("Toml: expected ',' or ']' in array");
            }
        }
        StripComment(rest);
        return TomlValue(std::move(items));
    }

    std::unordered_map<std::string, TomlValue> values_;
    std::unordered_map<std::string, TomlTable> sections_;
};

} // namespace parse
