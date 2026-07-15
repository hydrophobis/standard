#pragma once

#include <iostream>
#include <fstream>
#include <vector>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <functional>

namespace logger
{

enum class LogLevel
{
    Info,
    Warning,
    Error
};

class Logger
{
public:
    static Logger& Instance()
    {
        static Logger logger;
        return logger;
    }

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void SetLevel(LogLevel level)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        level_ = level;
    }

    void AddConsoleSink()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        sinks_.push_back([](const std::string& msg)
        {
            std::cout << msg;
        });
    }

    void AddFileSink(const std::string& filename)
    {
        auto file = std::make_shared<std::ofstream>(filename, std::ios::app);
        if (!file->is_open())
        {
            throw std::runtime_error("Could not open log file: " + filename);
        }
        std::lock_guard<std::mutex> lock(mutex_);
        sinks_.push_back([file](const std::string& msg)
        {
            if (file->is_open())
            {
                *file << msg;
                file->flush();
            }
        });
    }

    template<typename... Args>
    void Log(LogLevel level, const Args&... args)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (level < level_)
        {
            return;
        }
        std::ostringstream oss;
        (oss << ... << args);
        oss << std::endl;
        std::string message = oss.str();
        for (const auto& sink : sinks_)
        {
            sink(message);
        }
    }

private:
    Logger() : level_(LogLevel::Info)
    {
        AddConsoleSink();
    }

    LogLevel level_;
    std::vector<std::function<void(const std::string&)>> sinks_;
    std::mutex mutex_;
};

} // namespace logger