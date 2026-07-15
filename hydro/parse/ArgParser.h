#pragma once

#include <algorithm>
#include <cctype>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace parse
{

class ArgParser
{
public:
    struct Option
    {
        std::string LongName;
        char ShortName = 0;
        bool HasArg = false;
        bool IsFlag = false;
        std::string Description;
        std::string Value;
        bool Set = false;
    };

    void AddOption(const std::string& longName, char shortName, bool hasArg, const std::string& description = "")
    {
        Option opt;
        opt.LongName = longName;
        opt.ShortName = shortName;
        opt.HasArg = hasArg;
        opt.Description = description;
        options_.push_back(opt);
        longToIdx_[longName] = options_.size() - 1;
        if (shortName != 0)
        {
            shortToIdx_[shortName] = options_.size() - 1;
        }
    }

    void AddFlag(const std::string& longName, char shortName, const std::string& description = "")
    {
        Option opt;
        opt.LongName = longName;
        opt.ShortName = shortName;
        opt.HasArg = false;
        opt.IsFlag = true;
        opt.Description = description;
        options_.push_back(opt);
        longToIdx_[longName] = options_.size() - 1;
        if (shortName != 0)
        {
            shortToIdx_[shortName] = options_.size() - 1;
        }
    }

    void Parse(int argc, char* argv[])
    {
        programName_ = argc > 0 ? argv[0] : "";
        positional_.clear();
        for (auto& opt : options_)
        {
            opt.Set = false;
            opt.Value.clear();
        }

        for (int i = 1; i < argc; ++i)
        {
            std::string arg = argv[i];

            if (arg.rfind("--", 0) == 0)
            {
                if (arg.size() == 2)
                {
                    ++i;
                    while (i < argc)
                    {
                        positional_.push_back(argv[i++]);
                    }
                    return;
                }

                std::string body = arg.substr(2);
                size_t eqPos = body.find('=');
                std::string name = eqPos == std::string::npos ? body : body.substr(0, eqPos);
                std::string inlineValue = eqPos == std::string::npos ? std::string() : body.substr(eqPos + 1);

                if (!Consume(name, eqPos != std::string::npos, inlineValue, i, argc, argv))
                {
                    throw std::invalid_argument("Unknown option: --" + name);
                }
            }
            else if (arg.size() > 1 && arg[0] == '-')
            {
                for (size_t j = 1; j < arg.size(); ++j)
                {
                    char ch = arg[j];
                    auto it = shortToIdx_.find(ch);
                    if (it == shortToIdx_.end())
                    {
                        throw std::invalid_argument("Unknown option: -" + std::string(1, ch));
                    }

                    Option& opt = options_[it->second];
                    if (opt.HasArg)
                    {
                        if (j + 1 < arg.size())
                        {
                            opt.Value = arg.substr(j + 1);
                            opt.Set = true;
                            break;
                        }
                        if (i + 1 >= argc)
                        {
                            throw std::invalid_argument("Option requires an argument: -" + std::string(1, ch));
                        }
                        opt.Value = argv[++i];
                        opt.Set = true;
                        break;
                    }
                    opt.Set = true;
                }
            }
            else
            {
                positional_.push_back(arg);
            }
        }
    }

    bool HasOption(const std::string& longName) const
    {
        auto it = longToIdx_.find(longName);
        return it != longToIdx_.end() && options_[it->second].Set;
    }

    bool HasOption(char shortName) const
    {
        auto it = shortToIdx_.find(shortName);
        return it != shortToIdx_.end() && options_[it->second].Set;
    }

    template<typename T>
    T Get(const std::string& longName, const T& defaultValue) const
    {
        auto it = longToIdx_.find(longName);
        if (it == longToIdx_.end())
        {
            throw std::invalid_argument("Option not defined: --" + longName);
        }
        const Option& opt = options_[it->second];
        if (!opt.Set)
        {
            return defaultValue;
        }
        return Convert<T>(opt.Value);
    }

    template<typename T>
    T Get(char shortName, const T& defaultValue) const
    {
        auto it = shortToIdx_.find(shortName);
        if (it == shortToIdx_.end())
        {
            throw std::invalid_argument("Option not defined: -" + std::string(1, shortName));
        }
        const Option& opt = options_[it->second];
        if (!opt.Set)
        {
            return defaultValue;
        }
        return Convert<T>(opt.Value);
    }

    const std::string& GetValue(const std::string& longName) const
    {
        auto it = longToIdx_.find(longName);
        if (it == longToIdx_.end() || !options_[it->second].Set)
        {
            throw std::out_of_range("Option not set: --" + longName);
        }
        return options_[it->second].Value;
    }

    const std::vector<std::string>& Positionals() const
    {
        return positional_;
    }

    std::string Help() const
    {
        std::ostringstream out;
        out << "Usage: " << programName_ << " [options]\n\nOptions:\n";
        for (const Option& opt : options_)
        {
            out << "  ";
            if (opt.ShortName != 0)
            {
                out << "-" << opt.ShortName << ", ";
            }
            out << "--" << opt.LongName;
            if (opt.HasArg)
            {
                out << " <arg>";
            }
            if (!opt.Description.empty())
            {
                out << "    " << opt.Description;
            }
            out << "\n";
        }
        return out.str();
    }

private:
    bool Consume(const std::string& name, bool hasInline, const std::string& inlineValue, int& i, int argc, char* argv[])
    {
        auto it = longToIdx_.find(name);
        if (it == longToIdx_.end())
        {
            return false;
        }
        Option& opt = options_[it->second];
        if (opt.HasArg)
        {
            if (hasInline)
            {
                opt.Value = inlineValue;
            }
            else
            {
                if (i + 1 >= argc)
                {
                    throw std::invalid_argument("Option requires an argument: --" + name);
                }
                opt.Value = argv[++i];
            }
        }
        else if (hasInline)
        {
            throw std::invalid_argument("Option does not take an argument: --" + name);
        }
        opt.Set = true;
        return true;
    }

    template<typename T>
    static T Convert(const std::string& str)
    {
        if constexpr (std::is_same_v<T, bool>)
        {
            std::string lower = str;
            std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c)
            {
                return static_cast<char>(std::tolower(c));
            });
            if (lower == "true" || lower == "yes" || lower == "1")
            {
                return true;
            }
            if (lower == "false" || lower == "no" || lower == "0")
            {
                return false;
            }
            throw std::invalid_argument("Invalid boolean value: " + str);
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
                throw std::invalid_argument("Cannot convert '" + str + "'");
            }
            return value;
        }
    }

    std::vector<Option> options_;
    std::map<std::string, size_t> longToIdx_;
    std::map<char, size_t> shortToIdx_;
    std::vector<std::string> positional_;
    std::string programName_;
};

} // namespace parse
