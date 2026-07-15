#pragma once

#include <string>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace ini
{

class INIParser
{
public:
    using Section = std::unordered_map<std::string, std::string>;
    using Container = std::unordered_map<std::string, Section>;

    INIParser() = default;

    explicit INIParser(const std::string& filename)
    {
        Load(filename);
    }

    void Load(const std::string& filename)
    {
        std::ifstream file(filename);
        if (!file)
        {
            throw std::runtime_error("Could not open file: " + filename);
        }
        Parse(file);
    }

    void Load(std::istream& input)
    {
        Parse(input);
    }

    const Section& operator[](const std::string& section) const
    {
        auto it = data_.find(section);
        if (it == data_.end())
        {
            static const Section empty;
            return empty;
        }
        return it->second;
    }

    Section& operator[](const std::string& section)
    {
        return data_[section];
    }

    bool HasSection(const std::string& section) const
    {
        return data_.find(section) != data_.end();
    }

    bool HasKey(const std::string& section, const std::string& key) const
    {
        auto sec = data_.find(section);
        if (sec == data_.end())
        {
            return false;
        }
        return sec->second.find(key) != sec->second.end();
    }

    // Get value with default
    template<typename T>
    T Get(const std::string& section, const std::string& key, const T& defaultValue) const
    {
        auto sec = data_.find(section);
        if (sec == data_.end())
        {
            return defaultValue;
        }
        auto it = sec->second.find(key);
        if (it == sec->second.end())
        {
            return defaultValue;
        }
        return Convert<T>(it->second);
    }

    template<typename T>
    T Get(const std::string& section, const std::string& key) const
    {
        auto sec = data_.find(section);
        if (sec == data_.end())
        {
            throw std::out_of_range("Section not found: " + section);
        }
        auto it = sec->second.find(key);
        if (it == sec->second.end())
        {
            throw std::out_of_range("Key not found in section [" + section + "]: " + key);
        }
        return Convert<T>(it->second);
    }

    void Set(const std::string& section, const std::string& key, const std::string& value)
    {
        data_[section][key] = value;
    }

    void Remove(const std::string& section, const std::string& key)
    {
        auto sec = data_.find(section);
        if (sec != data_.end())
        {
            sec->second.erase(key);
        }
    }

    void RemoveSection(const std::string& section)
    {
        data_.erase(section);
    }

    void Clear()
    {
        data_.clear();
    }

    void Save(const std::string& filename) const
    {
        std::ofstream file(filename);
        if (!file)
        {
            throw std::runtime_error("Could not open file for writing: " + filename);
        }
        Save(file);
    }

    void Save(std::ostream& output) const
    {
        for (const auto& [sectionName, section] : data_)
        {
            output << "[" << sectionName << "]\n";
            for (const auto& [key, value] : section)
            {
                output << key << " = " << value << "\n";
            }
            output << "\n";
        }
    }

private:
    Container data_;

    static void Trim(std::string& str)
    {
        // Trim left
        size_t start = str.find_first_not_of(" \t\r\n");
        if (start == std::string::npos)
        {
            str.clear();
            return;
        }
        // Trim right
        size_t end = str.find_last_not_of(" \t\r\n");
        str = str.substr(start, end - start + 1);
    }

    void Parse(std::istream& input)
    {
        std::string line;
        std::string currentSection = "";
        while (std::getline(input, line))
        {
            // Remove comments
            size_t commentPos = line.find_first_of(";");
            if (commentPos == std::string::npos)
            {
                commentPos = line.find_first_of("#");
            }
            if (commentPos != std::string::npos)
            {
                line = line.substr(0, commentPos);
            }

            Trim(line);
            if (line.empty())
            {
                continue;
            }

            if (line.front() == '[' && line.back() == ']')
            {
                currentSection = line.substr(1, line.size() - 2);
                Trim(currentSection);
                continue;
            }

            size_t delimiterPos = line.find('=');
            if (delimiterPos == std::string::npos)
            {
                continue;
            }
            std::string key = line.substr(0, delimiterPos);
            std::string value = line.substr(delimiterPos + 1);
            Trim(key);
            Trim(value);
            if (!key.empty())
            {
                data_[currentSection][key] = value;
            }
        }
    }

    template<typename T>
    T Convert(const std::string& str) const
    {
        if constexpr (std::is_same_v<T, bool>)
        {
            std::string lower = str;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            if (lower == "true" || lower == "yes" || lower == "1")
            {
                return true;
            }
            else if (lower == "false" || lower == "no" || lower == "0")
            {
                return false;
            }
            else
            {
                throw std::invalid_argument("Invalid boolean value: " + str);
            }
        }
        else if constexpr (std::is_same_v<T, std::string>)
        {
            return str;
        }
        else
        {
            std::istringstream iss(str);
            T value;
            if (!(iss >> value))
            {
                throw std::invalid_argument("Cannot convert '" + str + "' to type");
            }
            return value;
        }
    }
};

} // namespace ini