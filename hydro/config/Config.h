#pragma once

#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace config
{

class Config
{
public:
    Config() = default;

    void Clear()
    {
        sections_.clear();
    }

    void Load(const std::filesystem::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            throw std::runtime_error("Could not open config file: " + path.string());
        }
        std::stringstream ss;
        ss << file.rdbuf();
        Load(ss.str());
    }

    void Load(std::string_view text)
    {
        std::string currentSection = "";
        std::vector<std::string> lines = SplitLines(text);
        for (const std::string& raw : lines)
        {
            std::string line = Strip(raw);
            if (line.empty() || line[0] == '#' || line[0] == ';')
            {
                continue;
            }
            if (line.front() == '[' && line.back() == ']')
            {
                currentSection = line.substr(1, line.size() - 2);
                continue;
            }
            size_t eq = line.find('=');
            if (eq == std::string::npos)
            {
                throw std::runtime_error("Config: line without '=': " + line);
            }
            std::string key = Strip(line.substr(0, eq));
            std::string value = Strip(line.substr(eq + 1));
            sections_[currentSection][key] = value;
        }
    }

    void Save(const std::filesystem::path& path) const
    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file)
        {
            throw std::runtime_error("Could not open config file for writing: " + path.string());
        }
        file << Serialize();
    }

    void Save(std::ostream& out) const
    {
        out << Serialize();
    }

    std::string Serialize() const
    {
        std::ostringstream out;
        for (const auto& [section, keys] : sections_)
        {
            out << '[' << section << "]\n";
            for (const auto& [key, value] : keys)
            {
                out << key << '=' << value << '\n';
            }
            out << '\n';
        }
        return out.str();
    }

    bool HasSection(const std::string& section) const
    {
        return sections_.find(section) != sections_.end();
    }

    bool HasKey(const std::string& section, const std::string& key) const
    {
        auto sit = sections_.find(section);
        if (sit == sections_.end())
        {
            return false;
        }
        return sit->second.find(key) != sit->second.end();
    }

    void Set(const std::string& section, const std::string& key, const std::string& value)
    {
        sections_[section][key] = value;
    }

    const std::string& Get(const std::string& section, const std::string& key) const
    {
        if (!HasKey(section, key))
        {
            throw std::out_of_range("Config key not found: [" + section + "] " + key);
        }
        return sections_.at(section).at(key);
    }

    template<typename T>
    T Get(const std::string& section, const std::string& key) const
    {
        return Convert<T>(Get(section, key));
    }

    template<typename T>
    T GetOr(const std::string& section, const std::string& key, const T& fallback) const
    {
        if (!HasKey(section, key))
        {
            return fallback;
        }
        try
        {
            return Convert<T>(sections_.at(section).at(key));
        }
        catch (...)
        {
            return fallback;
        }
    }

    void Merge(const Config& other, bool onlyMissing)
    {
        for (const auto& [section, keys] : other.sections_)
        {
            auto& target = sections_[section];
            for (const auto& [key, value] : keys)
            {
                if (onlyMissing && target.find(key) != target.end())
                {
                    continue;
                }
                target[key] = value;
            }
        }
    }

    const std::map<std::string, std::map<std::string, std::string>>& Sections() const
    {
        return sections_;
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

    static std::string Strip(std::string_view in)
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
        return std::string(in.substr(start, end - start));
    }

    template<typename T>
    static T Convert(const std::string& value)
    {
        if constexpr (std::is_same_v<T, std::string>)
        {
            return value;
        }
        else if constexpr (std::is_same_v<T, bool>)
        {
            std::string lower = value;
            for (char& c : lower)
            {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            if (lower == "true" || lower == "yes" || lower == "1")
            {
                return true;
            }
            if (lower == "false" || lower == "no" || lower == "0")
            {
                return false;
            }
            throw std::invalid_argument("Invalid boolean: " + value);
        }
        else
        {
            std::istringstream iss(value);
            T result;
            if (!(iss >> result))
            {
                throw std::invalid_argument("Cannot convert config value: " + value);
            }
            return result;
        }
    }

    std::map<std::string, std::map<std::string, std::string>> sections_;
};

} // namespace config
