#pragma once

#include <string>
#include <vector>
#include <map>
#include <stdexcept>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace cli {

class CommandLineParser {
public:
    struct Option {
        std::string long_name;
        char short_name = 0;
        bool has_arg;
        std::string description;
        std::string value;
        bool set = false;
    };

    void add_option(const std::string& long_name, char short_name, bool has_arg, const std::string& desc = "") {
        options_.push_back({long_name, short_name, has_arg, desc});
        long_to_idx_[long_name] = options_.size() - 1;
        if (short_name != 0) {
            short_to_idx_[short_name] = options_.size() - 1;
        }
    }

    void parse(int argc, char* argv[]) {
        positional_args_.clear();
        for (auto& opt : options_) {
            opt.set = false;
            opt.value.clear();
        }

        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg.empty()) {
                continue;
            }

            if (arg[0] == '-') {
                if (arg.size() > 1 && arg[1] == '-') {
                    if (arg.size() == 2) {
                        ++i;
                        while (i < argc) {
                            positional_args_.push_back(argv[i]);
                            ++i;
                        }
                        return;
                    }
                    std::string long_opt = arg.substr(2);
                    size_t eq_pos = long_opt.find('=');
                    std::string opt_name;
                    std::string opt_arg;
                    if (eq_pos != std::string::npos) {
                        opt_name = long_opt.substr(0, eq_pos);
                        opt_arg = long_opt.substr(eq_pos + 1);
                    } else {
                        opt_name = long_opt;
                    }

                    auto it = long_to_idx_.find(opt_name);
                    if (it == long_to_idx_.end()) {
                        throw std::invalid_argument("Unknown option: --" + opt_name);
                    }
                    Option& opt = options_[it->second];
                    if (opt.has_arg) {
                        if (eq_pos != std::string::npos) {
                            opt.value = opt_arg;
                        } else {
                            if (i + 1 >= argc) {
                                throw std::invalid_argument("Option requires an argument: --" + opt_name);
                            }
                            opt.value = argv[++i];
                        }
                    } else {
                        if (eq_pos != std::string::npos) {
                            throw std::invalid_argument("Option does not take an argument: --" + opt_name);
                        }
                        // flag
                    }
                    opt.set = true;
                } else {
                    for (size_t j = 1; j < arg.size(); ++j) {
                        char ch = arg[j];
                        auto it = short_to_idx_.find(ch);
                        if (it == short_to_idx_.end()) {
                            throw std::invalid_argument("Unknown option: -" + std::string(1, ch));
                        }
                        Option& opt = options_[it->second];
                        if (opt.has_arg) {
                            if (j + 1 == arg.size()) {
                                if (i + 1 >= argc) {
                                    throw std::invalid_argument("Option requires an argument: -" + std::string(1, ch));
                                }
                                opt.value = argv[++i];
                                j = arg.size();
                            } else {
                                opt.value = arg.substr(j + 1);
                                j = arg.size();
                            }
                        } else {
                            // flag
                        }
                        opt.set = true;
                    }
                }
            } else {
                positional_args_.push_back(arg);
            }
        }
    }

    bool has_option(const std::string& long_name) const {
        auto it = long_to_idx_.find(long_name);
        if (it == long_to_idx_.end()) {
            return false;
        }
        return options_.at(it->second).set;
    }

    bool has_option(char short_name) const {
        auto it = short_to_idx_.find(short_name);
        if (it == short_to_idx_.end()) {
            return false;
        }
        return options_.at(it->second).set;
    }

    template<typename T>
    T get(const std::string& long_name, const T& defaultValue) const {
        auto it = long_to_idx_.find(long_name);
        if (it == long_to_idx_.end()) {
            throw std::invalid_argument("Option not defined: --" + long_name);
        }
        const Option& opt = options_.at(it->second);
        if (!opt.set) {
            return defaultValue;
        }
        return convert<T>(opt.value);
    }

    template<typename T>
    T get(char short_name, const T& defaultValue) const {
        auto it = short_to_idx_.find(short_name);
        if (it == short_to_idx_.end()) {
            throw std::invalid_argument("Option not defined: -" + std::string(1, short_name));
        }
        const Option& opt = options_.at(it->second);
        if (!opt.set) {
            return defaultValue;
        }
        return convert<T>(opt.value);
    }

    std::vector<std::string> positionals() const {
        return positional_args_;
    }

private:
    std::vector<Option> options_;
    std::map<std::string, size_t> long_to_idx_;
    std::map<char, size_t> short_to_idx_;
    std::vector<std::string> positional_args_;

    template<typename T>
    T convert(const std::string& str) const {
        if constexpr (std::is_same_v<T, bool>) {
            std::string lower = str;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            if (lower == "true" || lower == "yes" || lower == "1") {
                return true;
            } else if (lower == "false" || lower == "no" || lower == "0") {
                return false;
            } else {
                throw std::invalid_argument("Invalid boolean value: " + str);
            }
        } else if constexpr (std::is_same_v<T, std::string>) {
            return str;
        } else {
            std::istringstream iss(str);
            T value;
            if (!(iss >> value)) {
                throw std::invalid_argument("Cannot convert '" + str + "' to type");
            }

            if (iss >> std::ws && !iss.eof()) {
                throw std::invalid_argument("Extra characters after value: " + str);
            }
            return value;
        }
    }
};

}